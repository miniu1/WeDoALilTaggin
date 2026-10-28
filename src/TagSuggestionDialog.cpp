#include "TagSuggestionDialog.h"
#include "logging/Logging.h"

#include "BufferSizes.h"
#include "ImageHeatmapLayout.h"
#include "ImagePreviewDialog.h"
#include "ImagePreviewPanel.h"
#include "ImagePreviewViewer.h"
#include "Localization.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checklst.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/wx.h>

#include <algorithm>
#include <cstdio>
#include <vector>

namespace {

const int TAG_SUGGEST_DIALOG_WIDTH_PX  = 720;
const int TAG_SUGGEST_DIALOG_HEIGHT_PX = 520;
const int TAG_SUGGEST_PREVIEW_PANE_MIN_WIDTH_PX = 280;
const float kSuggestHeatmapHoverThreshold = 0.35f;

struct CHotSuggestionHit
{
	size_t nIndex;
	float  fValue;
	const CTagSuggestion* pSuggestion;
};

void ApplyImageHoverHeatmapAndTip(
	ImagePreviewViewer*                    pViewer,
	const std::vector<CHotSuggestionHit>&  rHits)
{
	if (NULL != pViewer)
	{
		std::vector<CTagHeatmapOverlay> Overlays;
		for (size_t i = 0; i < rHits.size(); ++i)
		{
			CTagHeatmapOverlay overlay;
			overlay.sTag = rHits[i].pSuggestion->sTag;
			overlay.Heatmap = rHits[i].pSuggestion->Heatmap;
			Overlays.push_back(overlay);
		}
		pViewer->ShowTagHeatmaps(Overlays);
	}
}

void CollectHotSuggestionHits(
	const std::vector<CTagSuggestion>&     rItems,
	const ImageLayout::ScaledImageLayout&  Layout,
	int                                    nClientX,
	int                                    nClientY,
	float                                  fThreshold,
	std::vector<CHotSuggestionHit>&        rOutHits)
{
	for (size_t i = 0; i < rItems.size(); ++i)
	{
		float fValue = 0.0f;
		if (ImageHeatmapLayout::SampleHeatmapAtDrawPoint(
				rItems[i].Heatmap,
				Layout,
				nClientX,
				nClientY,
				&fValue)
			&& fValue >= fThreshold)
		{
			CHotSuggestionHit hit;
			hit.nIndex = i;
			hit.fValue = fValue;
			hit.pSuggestion = &rItems[i];
			rOutHits.push_back(hit);
		}
	}
}

bool HotHitStronger(const CHotSuggestionHit& a, const CHotSuggestionHit& b)
{
	return a.fValue > b.fValue;
}

} // namespace

BEGIN_EVENT_TABLE(TagSuggestionDialog, ThemedDialog)
	EVT_BUTTON(GUI_ID_TAG_SUGGEST_SELECT_ALL, TagSuggestionDialog::OnSelectAll)
	EVT_BUTTON(GUI_ID_TAG_SUGGEST_SELECT_NONE, TagSuggestionDialog::OnSelectNone)
END_EVENT_TABLE()

bool TagSuggestionDialog::IsTagOnFile(PFile pFile, const std::string& sTag)
{
	if (NULL == pFile)
	{
		return false;
	}
	const std::vector<PTag>& rTags = pFile->getTags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags[i] && rTags[i]->getName() == sTag)
		{
			return true;
		}
	}
	return false;
}

TagSuggestionDialog::TagSuggestionDialog(
	wxWindow* pParent,
	PFile pFile,
	const std::vector<CTagSuggestion>& rSuggestions,
	const std::vector<CTagSuggestion>& rBelowThresholdDebug,
	float fDebugThreshold)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_TITLE),
		wxDefaultPosition,
		wxSize(TAG_SUGGEST_DIALOG_WIDTH_PX, TAG_SUGGEST_DIALOG_HEIGHT_PX),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_pImagePreview(NULL),
	  m_pPreviewViewer(NULL),
	  m_pNewList(NULL),
	  m_pOnFileList(NULL),
	  m_pDebugList(NULL)
{
	for (size_t i = 0; i < rSuggestions.size(); ++i)
	{
		if (IsTagOnFile(pFile, rSuggestions[i].sTag))
		{
			m_OnFileSuggestions.push_back(rSuggestions[i]);
		}
		else
		{
			m_NewSuggestions.push_back(rSuggestions[i]);
		}
	}

	wxBoxSizer* const pRoot = new wxBoxSizer(wxHORIZONTAL);

	m_pImagePreview = new ImagePreviewPanel(this);
	m_pImagePreview->FinishInit(NULL);
	m_pPreviewViewer = m_pImagePreview->GetPreviewViewer();
	m_pImagePreview->SetOnMaximize([this, pFile]() {
		if (NULL != pFile)
		{
			ImagePreviewDialog dlg(this, pFile);
			dlg.ShowModal();
		}
	});
	if (NULL != m_pPreviewViewer)
	{
		m_pPreviewViewer->SetOnHeatmapMotion(
			[this](int nX, int nY, bool bInside) {
				OnImageHeatmapMotion(nX, nY, bInside);
			});
	}
	pRoot->Add(
		m_pImagePreview,
		1,
		wxEXPAND | wxALL,
		UI_FORM_MARGIN_PX);
	m_pImagePreview->SetMinSize(wxSize(TAG_SUGGEST_PREVIEW_PANE_MIN_WIDTH_PX, -1));

	wxBoxSizer* const pTagsColumn = new wxBoxSizer(wxVERTICAL);

	pTagsColumn->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_PROMPT)),
		0,
		wxALL,
		UI_FORM_MARGIN_PX);

	pTagsColumn->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_NEW_SECTION)),
		0,
		wxLEFT | wxRIGHT | wxTOP,
		UI_FORM_MARGIN_PX);

	m_pNewList = new wxCheckListBox(this, wxID_ANY);
	if (m_NewSuggestions.empty())
	{
		m_pNewList->Append(Localization::instance().GetString(
			STRING_ID::STR_TAG_SUGGESTION_NO_NEW));
		m_pNewList->Enable(false);
	}
	else
	{
		for (size_t i = 0; i < m_NewSuggestions.size(); ++i)
		{
			char szLine[TAG_SUGGEST_LINE_BUF_SIZE];
			const std::string sSource =
				InterrogationSourceToString(m_NewSuggestions[i].eSource);
			snprintf(
				szLine,
				sizeof(szLine),
				"%.3f  %-8s  %s",
				m_NewSuggestions[i].fScore,
				sSource.c_str(),
				m_NewSuggestions[i].sTag.c_str());
			m_pNewList->Append(wxString(szLine, wxConvUTF8));
			m_pNewList->Check(static_cast<unsigned int>(i), true);
		}
		m_pNewList->Bind(wxEVT_MOTION, &TagSuggestionDialog::OnNewListMotion, this);
		m_pNewList->Bind(wxEVT_LEAVE_WINDOW, &TagSuggestionDialog::OnListLeave, this);
	}
	pTagsColumn->Add(m_pNewList, 1, wxEXPAND | wxLEFT | wxRIGHT, UI_FORM_MARGIN_PX);

	pTagsColumn->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_ON_FILE_SECTION)),
		0,
		wxLEFT | wxRIGHT | wxTOP,
		UI_FORM_MARGIN_PX);

	m_pOnFileList = new wxListBox(this, wxID_ANY);
	if (m_OnFileSuggestions.empty())
	{
		m_pOnFileList->Append(Localization::instance().GetString(
			STRING_ID::STR_TAG_SUGGESTION_NO_ON_FILE));
		m_pOnFileList->Enable(false);
	}
	else
	{
		for (size_t i = 0; i < m_OnFileSuggestions.size(); ++i)
		{
			char szLine[TAG_SUGGEST_LINE_BUF_SIZE];
			const std::string sSource =
				InterrogationSourceToString(m_OnFileSuggestions[i].eSource);
			snprintf(
				szLine,
				sizeof(szLine),
				"%.3f  %-8s  %s",
				m_OnFileSuggestions[i].fScore,
				sSource.c_str(),
				m_OnFileSuggestions[i].sTag.c_str());
			m_pOnFileList->Append(wxString(szLine, wxConvUTF8));
		}
		m_pOnFileList->Bind(wxEVT_MOTION, &TagSuggestionDialog::OnOnFileListMotion, this);
		m_pOnFileList->Bind(wxEVT_LEAVE_WINDOW, &TagSuggestionDialog::OnListLeave, this);
	}
	pTagsColumn->Add(m_pOnFileList, 1, wxEXPAND | wxLEFT | wxRIGHT, UI_FORM_MARGIN_PX);

	if (!rBelowThresholdDebug.empty())
	{
		wxString sDebugHeader = Localization::instance().GetString(
			STRING_ID::STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER);
		if (fDebugThreshold > 0.0f)
		{
			sDebugHeader = wxString::Format(
				Localization::instance().GetString(
					STRING_ID::STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER_FMT),
				fDebugThreshold);
		}
		pTagsColumn->Add(new wxStaticText(this, wxID_ANY, sDebugHeader), 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

		m_pDebugList = new wxListBox(this, wxID_ANY);
		for (size_t i = 0; i < rBelowThresholdDebug.size(); ++i)
		{
			char szLine[TAG_SUGGEST_LINE_BUF_SIZE];
			const std::string sSource =
				InterrogationSourceToString(rBelowThresholdDebug[i].eSource);
			snprintf(
				szLine,
				sizeof(szLine),
				"%.3f  %-8s  %s",
				rBelowThresholdDebug[i].fScore,
				sSource.c_str(),
				rBelowThresholdDebug[i].sTag.c_str());
			m_pDebugList->Append(wxString(szLine, wxConvUTF8));
		}
		pTagsColumn->Add(m_pDebugList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_FORM_MARGIN_PX);
	}

	wxBoxSizer* const pSelectRow = new wxBoxSizer(wxHORIZONTAL);
	pSelectRow->Add(new wxButton(
		this,
		GUI_ID_TAG_SUGGEST_SELECT_ALL,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_SELECT_ALL)),
		0,
		wxRIGHT,
		UI_FORM_INPUT_BUTTON_GAP_PX);
	pSelectRow->Add(new wxButton(
		this,
		GUI_ID_TAG_SUGGEST_SELECT_NONE,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_SELECT_NONE)));
	pTagsColumn->Add(pSelectRow, 0, wxALL, UI_FORM_MARGIN_PX);

	pTagsColumn->Add(CreateButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);

	pRoot->Add(pTagsColumn, 1, wxEXPAND);
	SetSizer(pRoot);
	Layout();
	m_pImagePreview->SetFile(pFile);
	Centre();
}

std::vector<CTagSuggestion> TagSuggestionDialog::SelectedSuggestions() const
{
	std::vector<CTagSuggestion> selected;
	if (NULL == m_pNewList || m_NewSuggestions.empty())
	{
		return selected;
	}

	for (unsigned int i = 0; i < m_pNewList->GetCount(); ++i)
	{
		if (m_pNewList->IsChecked(i) && i < m_NewSuggestions.size())
		{
			selected.push_back(m_NewSuggestions[i]);
		}
	}
	return selected;
}

void TagSuggestionDialog::OnSelectAll(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pNewList || m_NewSuggestions.empty())
	{
		return;
	}
	for (unsigned int i = 0; i < m_pNewList->GetCount(); ++i)
	{
		m_pNewList->Check(i, true);
	}
}

void TagSuggestionDialog::OnSelectNone(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pNewList || m_NewSuggestions.empty())
	{
		return;
	}
	for (unsigned int i = 0; i < m_pNewList->GetCount(); ++i)
	{
		m_pNewList->Check(i, false);
	}
}

const CTagSuggestion* TagSuggestionDialog::SuggestionAtListIndex(
	wxListBox* pList,
	const std::vector<CTagSuggestion>& rItems,
	int nIndex) const
{
	const CTagSuggestion* pRet = NULL;
	if (NULL != pList && nIndex >= 0 && static_cast<size_t>(nIndex) < rItems.size())
	{
		pRet = &rItems[static_cast<size_t>(nIndex)];
	}
	return pRet;
}

void TagSuggestionDialog::ShowSuggestionHeatmap(const CTagSuggestion* pSuggestion)
{
	if (NULL == m_pPreviewViewer)
	{
		LOGERR("m_pPreviewViewer is NULL");
	}
	else if (NULL != pSuggestion && pSuggestion->Heatmap.HasData())
	{
		m_pPreviewViewer->SetActiveHeatmap(pSuggestion->Heatmap);
		m_pPreviewViewer->SetToolTip(
			wxString(pSuggestion->sTag.c_str(), wxConvUTF8));
	}
	else
	{
		m_pPreviewViewer->ClearActiveHeatmap();
		m_pPreviewViewer->UnsetToolTip();
	}
}

void TagSuggestionDialog::ClearSuggestionHeatmap()
{
	if (NULL != m_pPreviewViewer)
	{
		m_pPreviewViewer->ClearActiveHeatmap();
		m_pPreviewViewer->UnsetToolTip();
	}
}

void TagSuggestionDialog::OnNewListMotion(wxMouseEvent& rEvent)
{
	int nIndex = wxNOT_FOUND;
	if (NULL != m_pNewList)
	{
		nIndex = m_pNewList->HitTest(rEvent.GetPosition());
	}
	ShowSuggestionHeatmap(
		SuggestionAtListIndex(m_pNewList, m_NewSuggestions, nIndex));
	rEvent.Skip();
}

void TagSuggestionDialog::OnOnFileListMotion(wxMouseEvent& rEvent)
{
	int nIndex = wxNOT_FOUND;
	if (NULL != m_pOnFileList)
	{
		nIndex = m_pOnFileList->HitTest(rEvent.GetPosition());
	}
	ShowSuggestionHeatmap(
		SuggestionAtListIndex(m_pOnFileList, m_OnFileSuggestions, nIndex));
	rEvent.Skip();
}

void TagSuggestionDialog::OnListLeave(wxMouseEvent& rEvent)
{
	ClearSuggestionHeatmap();
	rEvent.Skip();
}

void TagSuggestionDialog::OnImageHeatmapMotion(
	int nClientX,
	int nClientY,
	bool bInsideImage)
{
	if (NULL == m_pPreviewViewer || !bInsideImage)
	{
		if (NULL != m_pNewList)
		{
			m_pNewList->SetSelection(wxNOT_FOUND);
		}
		if (NULL != m_pOnFileList)
		{
			m_pOnFileList->SetSelection(wxNOT_FOUND);
		}
		ClearSuggestionHeatmap();
		if (NULL != m_pPreviewViewer)
		{
			m_pPreviewViewer->UnsetToolTip();
		}
		return;
	}

	const ImageLayout::ScaledImageLayout Layout =
		m_pPreviewViewer->GetImageDrawLayout();

	std::vector<CHotSuggestionHit> NewHits;
	std::vector<CHotSuggestionHit> OnFileHits;
	CollectHotSuggestionHits(
		m_NewSuggestions,
		Layout,
		nClientX,
		nClientY,
		kSuggestHeatmapHoverThreshold,
		NewHits);
	CollectHotSuggestionHits(
		m_OnFileSuggestions,
		Layout,
		nClientX,
		nClientY,
		kSuggestHeatmapHoverThreshold,
		OnFileHits);

	std::vector<CHotSuggestionHit> AllHits = NewHits;
	AllHits.insert(AllHits.end(), OnFileHits.begin(), OnFileHits.end());
	std::sort(AllHits.begin(), AllHits.end(), HotHitStronger);
	ApplyImageHoverHeatmapAndTip(m_pPreviewViewer, AllHits);

	std::sort(NewHits.begin(), NewHits.end(), HotHitStronger);
	std::sort(OnFileHits.begin(), OnFileHits.end(), HotHitStronger);

	// TODO: maybe highlight instead of selecting?
	if (NULL != m_pNewList)
	{
		m_pNewList->SetSelection(
			NewHits.empty() ? wxNOT_FOUND : static_cast<int>(NewHits[0].nIndex));
	}
	if (NULL != m_pOnFileList)
	{
		m_pOnFileList->SetSelection(
			OnFileHits.empty() ? wxNOT_FOUND : static_cast<int>(OnFileHits[0].nIndex));
	}
}
