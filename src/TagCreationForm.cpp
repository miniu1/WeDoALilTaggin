#include "TagCreationForm.h"

#include <wx/button.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>

#include "DeepDanbooru.h"
#include "Localization.h"
#include "TagManager.h"
#include "UiHelpers.h"
#include "UiIds.h"

BEGIN_EVENT_TABLE(TagCreationForm, wxDialog)
	EVT_TEXT_ENTER(GUI_ID_TAG_ENTER, TagCreationForm::OnTagEnter)
	EVT_BUTTON(GUI_ID_INTERROGATE_BTN_PRESS, TagCreationForm::OnInterrogateBtnPress)
	EVT_BUTTON(GUI_ID_TAG_CREATION_FORM_ADD_SUGGESTED_TAG, TagCreationForm::OnAddSuggestedTagBtnPress)
	EVT_BUTTON(GUI_ID_TAG_CREATION_FORM_REMOVE_TAG, TagCreationForm::OnRemoveTagBtnPress)
	EVT_BUTTON(GUI_ID_TAG_CREATION_FORM_ADD_ALL_SUGGESTED_TAGS, TagCreationForm::OnAddAllSuggestedTagsBtnPress)
END_EVENT_TABLE()

TagCreationForm::TagCreationForm() : TagCreationForm(NULL, NULL)
{
}

TagCreationForm::TagCreationForm(wxWindow* pParent, PFile pSelectedFile)
	: wxDialog(pParent, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_TITLE))
{
	m_pSelectedFile = pSelectedFile;
	m_bInterrogationInProgress = false;

	/* ==================== Tag Input ====================*/
	m_pTagInputSizer = new wxBoxSizer(wxHORIZONTAL);
	m_pTagInputLabel = new wxStaticText(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_ENTER_NEW_TAG));
	m_pTagInput = new wxTextCtrl(
		this,
		GUI_ID_TAG_ENTER,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);

	wxArrayString options;
	// TODO: ideally the ui views don't need to know about the TagManager directly
	for (int i = 0; i < (int)TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pTagInput->AutoComplete(options);

	m_pTagInputSizer->Add(m_pTagInputLabel, 0, wxALL, 5);
	m_pTagInputSizer->Add(m_pTagInput, 1, wxEXPAND | wxALL, 5);

	/* ==================== Suggested Tags ====================*/
	m_pSuggestedTagsListSizer = new wxBoxSizer(wxVERTICAL);
	m_pSuggestedTagsListLabel = new wxStaticText(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_SUGGESTED_TAGS));
	m_pSuggestedTagsList = new wxListBox(this, wxID_ANY);
	m_pInterrogateBtn = new wxButton(this, GUI_ID_INTERROGATE_BTN_PRESS,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_INTERROGATE));

	m_pSuggestedTagsListSizer->Add(m_pSuggestedTagsListLabel, 0, wxBOTTOM | wxALIGN_CENTER, 2);
	m_pSuggestedTagsListSizer->Add(m_pSuggestedTagsList, 1, wxGROW);
	m_pSuggestedTagsListSizer->Add(m_pInterrogateBtn, 0, wxGROW);

	/* ==================== Tag Manipulators ====================*/
	m_pTagsManipulatorBtnSizer = new wxBoxSizer(wxVERTICAL);
	m_pAddSuggestedTagBtn = new wxButton(
		this,
		GUI_ID_TAG_CREATION_FORM_ADD_SUGGESTED_TAG,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_ADD_TAG));
	m_pRemoveTagBtn = new wxButton(
		this,
		GUI_ID_TAG_CREATION_FORM_REMOVE_TAG,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_REMOVE_TAG));
	m_pEditTagBtn = new wxButton(this, GUI_ID_TAG_CREATION_FORM_EDIT_TAG,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_EDIT_TAG));
	m_pAddAllSuggestedTagsBtn = new wxButton(
		this,
		GUI_ID_TAG_CREATION_FORM_ADD_ALL_SUGGESTED_TAGS,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_ADD_ALL));

	m_pTagsManipulatorBtnSizer->Add(m_pAddSuggestedTagBtn, 0, wxGROW);
	m_pTagsManipulatorBtnSizer->Add(m_pRemoveTagBtn, 0, wxGROW);
	m_pTagsManipulatorBtnSizer->Add(m_pEditTagBtn, 0, wxGROW);
	m_pTagsManipulatorBtnSizer->Add(m_pAddAllSuggestedTagsBtn, 0, wxGROW);

	/* ==================== File Tags ====================*/
	m_pFileTagsListSizer = new wxBoxSizer(wxVERTICAL);
	m_pFileTagsListLabel = new wxStaticText(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_TAG_CREATION_FILE_TAGS));
	m_pFileTagsList = new wxListBox(this, wxID_ANY);

	m_pFileTagsListSizer->Add(m_pFileTagsListLabel, 0, wxBOTTOM | wxALIGN_CENTER, 2);
	m_pFileTagsListSizer->Add(m_pFileTagsList, 1, wxGROW);

	/* ==================== Tags List ====================*/
	m_pTagsListSizer = new wxBoxSizer(wxHORIZONTAL);
	m_pTagsListSizer->Add(m_pSuggestedTagsListSizer, 1, wxGROW | wxALL, 5);
	m_pTagsListSizer->Add(m_pTagsManipulatorBtnSizer, 1, wxGROW | wxALL, 5);
	m_pTagsListSizer->Add(m_pFileTagsListSizer, 1, wxGROW | wxALL, 5);

	/* ==================== Buttons ====================*/
	m_pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);

	/* ==================== Dialog ====================*/
	m_pDiagSizer = new wxBoxSizer(wxVERTICAL);
	m_pDiagSizer->Add(m_pTagInputSizer, 0, wxALIGN_CENTER);
	m_pDiagSizer->Add(m_pTagsListSizer, 1, wxALIGN_CENTER);
	m_pDiagSizer->Add(m_pButtonsSizer, 0, wxALIGN_RIGHT);

	SetSizer(m_pDiagSizer);
	Fit();
}

void TagCreationForm::AddSuggestedTagByIdx(int nIdx)
{
	if (NULL == m_pSuggestedTagsList)
	{
		wxLogError("Suggested tags list is NULL!");
	}
	else if (NULL == m_pFileTagsList)
	{
		wxLogError("Tags list is NULL!");
	}
	else if (nIdx < 0 || nIdx >= m_pSuggestedTagsList->GetCount())
	{
		wxLogError("Invalid index passed in");
	}
	else
	{
		const wxString selectedTagValue = m_pSuggestedTagsList->GetString(nIdx);
		if (m_pFileTagsList->FindString(selectedTagValue) == wxNOT_FOUND)
		{
			m_pFileTagsList->Append(selectedTagValue);
		}
	}
}

void TagCreationForm::OnTagEnter(wxCommandEvent& rEvent)
{
	if ((NULL != m_pTagInput) && (NULL != m_pFileTagsList))
	{
		m_pFileTagsList->Append(m_pTagInput->GetValue());
		m_pTagInput->Clear();
		m_pFileTagsList->Refresh();
		m_pTagInput->Refresh();
	}
	rEvent.Skip();
}

void TagCreationForm::OnInterrogateBtnPress(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL != m_pSelectedFile)
	{
		// TODO: run this in its own thread - it takes a while to process and freezes up the client
		wxArrayString suggestedTagsArray =
			DeepDanbooruInterrogateCLIPOnImage(m_pSelectedFile);
		if (suggestedTagsArray.size() > 0)
		{
			m_pSuggestedTagsList->InsertItems(suggestedTagsArray, 0);
		}
	}
}

void TagCreationForm::OnAddSuggestedTagBtnPress(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pSuggestedTagsList)
	{
		wxLogError("List of suggested tags is NULL");
	}
	else
	{
		const int nSelectedTagIdx = m_pSuggestedTagsList->GetSelection();
		if (nSelectedTagIdx < 0 || nSelectedTagIdx >= m_pSuggestedTagsList->GetCount())
		{
			wxLogError(
				"Index of selected suggested tag (%d) falls out of bounds [0, %d]",
				nSelectedTagIdx,
				m_pSuggestedTagsList->GetCount() - 1);
		}
		else
		{
			AddSuggestedTagByIdx(nSelectedTagIdx);
		}
	}
}

void TagCreationForm::OnRemoveTagBtnPress(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pFileTagsList)
	{
		wxLogError("List of file tags is NULL");
	}
	else
	{
		const int nSelectedTagIdx = m_pFileTagsList->GetSelection();
		if (nSelectedTagIdx < 0 || nSelectedTagIdx >= m_pFileTagsList->GetCount())
		{
			wxLogError(
				"Index of selected file tag (%d) falls out of bounds [0, %d]",
				nSelectedTagIdx,
				m_pFileTagsList->GetCount() - 1);
		}
		else
		{
			m_pFileTagsList->Delete(nSelectedTagIdx);
		}
	}
}

void TagCreationForm::OnEditTagBtnPress(wxCommandEvent& rEvent)
{
	(void)rEvent;
}

void TagCreationForm::OnAddAllSuggestedTagsBtnPress(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pSuggestedTagsList)
	{
		wxLogError("List of suggested tags box is NULL");
	}
	else
	{
		for (int i = 0; i < m_pSuggestedTagsList->GetCount(); i++)
		{
			AddSuggestedTagByIdx(i);
		}
	}
}

wxString TagCreationForm::GetInputTagValueAtIndex(int nIndex)
{
	wxString attrValRet;

	if ((NULL != m_pFileTagsList) && (nIndex >= 0) && (nIndex < m_pFileTagsList->GetCount()))
	{
		attrValRet = m_pFileTagsList->GetString(nIndex);
	}

	return attrValRet;
}

int TagCreationForm::GetNumInputTagValues(void)
{
	int nNumAttrsRet = -1;

	if (NULL != m_pFileTagsList)
	{
		nNumAttrsRet = m_pFileTagsList->GetCount();
	}

	return nNumAttrsRet;
}
