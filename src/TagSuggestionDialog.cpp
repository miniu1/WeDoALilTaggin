#include "TagSuggestionDialog.h"

#include "BufferSizes.h"
#include "ImagePreviewDialog.h"
#include "ImagePreviewPanel.h"
#include "Localization.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checklst.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/wx.h>

#include <cstdio>

namespace {

const int TAG_SUGGEST_DIALOG_WIDTH_PX  = 720;
const int TAG_SUGGEST_DIALOG_HEIGHT_PX = 520;
const int TAG_SUGGEST_PREVIEW_PANE_MIN_WIDTH_PX = 280;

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
	m_pImagePreview->SetOnMaximize([this, pFile]() {
		if (NULL != pFile)
		{
			ImagePreviewDialog dlg(this, pFile);
			dlg.ShowModal();
		}
	});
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
			m_pNewList->Check(i, true);
		}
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
