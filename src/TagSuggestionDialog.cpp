#include "TagSuggestionDialog.h"

#include "ImagePreviewDialog.h"
#include "ImagePreviewPanel.h"
#include "Localization.h"
#include "UiIds.h"

#include <wx/button.h>
#include <wx/checklst.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/wx.h>

#include <cstdio>

namespace {

const int kPreviewPaneMinWidthPx = 280;
const int kPreviewPaddingPx = 8;
const int kDialogDefaultWidthPx = 720;
const int kDialogDefaultHeightPx = 520;

} /* anonymous namespace */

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
	const std::vector<DeepDanbooruTagSuggestion>& rSuggestions,
	const std::vector<DeepDanbooruTagSuggestion>& rClipBelowThreshold,
	float fClipThreshold)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_TITLE),
		wxDefaultPosition,
		wxSize(kDialogDefaultWidthPx, kDialogDefaultHeightPx),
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
		kPreviewPaddingPx);
	m_pImagePreview->SetMinSize(wxSize(kPreviewPaneMinWidthPx, -1));

	wxBoxSizer* const pTagsColumn = new wxBoxSizer(wxVERTICAL);

	pTagsColumn->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_PROMPT)),
		0,
		wxALL,
		8);

	pTagsColumn->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_NEW_SECTION)),
		0,
		wxLEFT | wxRIGHT | wxTOP,
		8);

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
			char szLine[320];
			const char* pszSource = m_NewSuggestions[i].sSource.empty()
				? "danbooru"
				: m_NewSuggestions[i].sSource.c_str();
			snprintf(
				szLine,
				sizeof(szLine),
				"%.3f  %-8s  %s",
				m_NewSuggestions[i].fScore,
				pszSource,
				m_NewSuggestions[i].sTag.c_str());
			m_pNewList->Append(wxString(szLine, wxConvUTF8));
			m_pNewList->Check(i, true);
		}
	}
	pTagsColumn->Add(m_pNewList, 1, wxEXPAND | wxLEFT | wxRIGHT, 8);

	pTagsColumn->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_ON_FILE_SECTION)),
		0,
		wxLEFT | wxRIGHT | wxTOP,
		8);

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
			char szLine[320];
			const char* pszSource = m_OnFileSuggestions[i].sSource.empty()
				? "danbooru"
				: m_OnFileSuggestions[i].sSource.c_str();
			snprintf(
				szLine,
				sizeof(szLine),
				"%.3f  %-8s  %s",
				m_OnFileSuggestions[i].fScore,
				pszSource,
				m_OnFileSuggestions[i].sTag.c_str());
			m_pOnFileList->Append(wxString(szLine, wxConvUTF8));
		}
	}
	pTagsColumn->Add(m_pOnFileList, 1, wxEXPAND | wxLEFT | wxRIGHT, 8);

	if (!rClipBelowThreshold.empty())
	{
		wxString sDebugHeader = Localization::instance().GetString(
			STRING_ID::STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER);
		if (fClipThreshold > 0.0f)
		{
			sDebugHeader = wxString::Format(
				Localization::instance().GetString(
					STRING_ID::STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER_FMT),
				fClipThreshold);
		}
		pTagsColumn->Add(new wxStaticText(this, wxID_ANY, sDebugHeader), 0, wxLEFT | wxRIGHT | wxTOP, 8);

		m_pDebugList = new wxListBox(this, wxID_ANY);
		for (size_t i = 0; i < rClipBelowThreshold.size(); ++i)
		{
			char szLine[320];
			snprintf(
				szLine,
				sizeof(szLine),
				"%.3f  clip      %s",
				rClipBelowThreshold[i].fScore,
				rClipBelowThreshold[i].sTag.c_str());
			m_pDebugList->Append(wxString(szLine, wxConvUTF8));
		}
		pTagsColumn->Add(m_pDebugList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	}

	wxBoxSizer* const pSelectRow = new wxBoxSizer(wxHORIZONTAL);
	pSelectRow->Add(new wxButton(
		this,
		GUI_ID_TAG_SUGGEST_SELECT_ALL,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_SELECT_ALL)),
		0,
		wxRIGHT,
		4);
	pSelectRow->Add(new wxButton(
		this,
		GUI_ID_TAG_SUGGEST_SELECT_NONE,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_SELECT_NONE)));
	pTagsColumn->Add(pSelectRow, 0, wxALL, 8);

	pTagsColumn->Add(CreateButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 8);

	pRoot->Add(pTagsColumn, 1, wxEXPAND);
	SetSizer(pRoot);
	Layout();
	m_pImagePreview->SetFile(pFile);
	Centre();
}

std::vector<DeepDanbooruTagSuggestion> TagSuggestionDialog::SelectedSuggestions() const
{
	std::vector<DeepDanbooruTagSuggestion> selected;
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
