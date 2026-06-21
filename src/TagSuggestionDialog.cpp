#include "TagSuggestionDialog.h"

#include "Localization.h"
#include "UiIds.h"

#include <wx/button.h>
#include <wx/checklst.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <cstdio>

BEGIN_EVENT_TABLE(TagSuggestionDialog, wxDialog)
	EVT_BUTTON(GUI_ID_TAG_SUGGEST_SELECT_ALL, TagSuggestionDialog::OnSelectAll)
	EVT_BUTTON(GUI_ID_TAG_SUGGEST_SELECT_NONE, TagSuggestionDialog::OnSelectNone)
END_EVENT_TABLE()

TagSuggestionDialog::TagSuggestionDialog(
	wxWindow* pParent,
	const std::vector<DeepDanbooruTagSuggestion>& rSuggestions)
	: wxDialog(
		pParent,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_TITLE),
		wxDefaultPosition,
		wxSize(420, 480),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_pList(NULL),
	  m_Suggestions(rSuggestions)
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	pRoot->Add(new wxStaticText(
		this,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_SUGGESTION_PROMPT)),
		0,
		wxALL,
		8);

	m_pList = new wxCheckListBox(this, wxID_ANY);
	for (size_t i = 0; i < m_Suggestions.size(); ++i)
	{
		char szLine[256];
		snprintf(
			szLine,
			sizeof(szLine),
			"%.3f  %s",
			m_Suggestions[i].fScore,
			m_Suggestions[i].sTag.c_str());
		m_pList->Append(wxString(szLine, wxConvUTF8));
		m_pList->Check(i, true);
	}
	pRoot->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT, 8);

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
	pRoot->Add(pSelectRow, 0, wxALL, 8);

	pRoot->Add(CreateButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 8);

	SetSizer(pRoot);
	Layout();
	Centre();
}

std::vector<DeepDanbooruTagSuggestion> TagSuggestionDialog::SelectedSuggestions() const
{
	std::vector<DeepDanbooruTagSuggestion> selected;
	if (NULL == m_pList)
	{
		return selected;
	}

	for (unsigned int i = 0; i < m_pList->GetCount(); ++i)
	{
		if (m_pList->IsChecked(i) && i < m_Suggestions.size())
		{
			selected.push_back(m_Suggestions[i]);
		}
	}
	return selected;
}

void TagSuggestionDialog::OnSelectAll(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pList)
	{
		return;
	}
	for (unsigned int i = 0; i < m_pList->GetCount(); ++i)
	{
		m_pList->Check(i, true);
	}
}

void TagSuggestionDialog::OnSelectNone(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pList)
	{
		return;
	}
	for (unsigned int i = 0; i < m_pList->GetCount(); ++i)
	{
		m_pList->Check(i, false);
	}
}
