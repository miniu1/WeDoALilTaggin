#include "FileTagsPanel.h"

#include <wx/wx.h>
#include <wx/statline.h>

#include "FileTagsPanelController.h"
#include "Localization.h"
#include "UiIds.h"

IMPLEMENT_DYNAMIC_CLASS(FileTagsPanel, wxPanel);

BEGIN_EVENT_TABLE(FileTagsPanel, wxPanel)
	EVT_SIZE(FileTagsPanel::OnSize)
	EVT_TEXT_ENTER(GUI_ID_FILE_TAGS_QUICK_INPUT, FileTagsPanel::OnTagQuickInputEnter)
END_EVENT_TABLE()

FileTagsPanel::FileTagsPanel() : Base(NULL)
{
	/* wxWidgets dynamic-class default only; real instances use
	   FileTagsPanel(parent) + FinishInit(pModels). */
}

FileTagsPanel::FileTagsPanel(wxWindow* pParent) : Base(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_FILE_TAGS_PANEL_TITLE));
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pTagsList = new wxListBox(this, wxID_ANY);
	m_pTagInput = new wxTextCtrl(
		this,
		GUI_ID_FILE_TAGS_QUICK_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pTagInput, 0, wxGROW | wxLEFT | wxRIGHT | wxBOTTOM);
	SetSizer(m_pSizer);

	/* Delete key on the list removes the highlighted tag from the file. */
	m_pTagsList->Bind(wxEVT_KEY_DOWN, &FileTagsPanel::OnTagListKeyDown, this);
}

ViewController* FileTagsPanel::CreateViewController(IModelProvider* pModels)
{
	/* Controller owns this panel's behaviour; BaseView deletes it with the
	   panel. */
	return new FileTagsPanelController(this, pModels);
}

void FileTagsPanel::FinishInit(IModelProvider* pModels)
{
	/* Create + initialise the controller, then seed the autocomplete (whose
	   options are sourced from the controller). */
	BaseView::FinishInit(pModels);
	RefreshTagInputAutocomplete();

	Layout();
	Refresh();
	Update();
}

void FileTagsPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileTagsPanel::ClearQuickInput()
{
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
}

void FileTagsPanel::RefreshTagInputAutocomplete()
{
	if (NULL == m_pTagInput)
	{
		return;
	}
	FileTagsPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}
	m_pTagInput->AutoComplete(pController->BuildTagAutocompleteOptions());
}

void FileTagsPanel::OnTagQuickInputEnter(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileTagsPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleQuickInputSubmit(m_pTagInput->GetValue());
	}
}

void FileTagsPanel::OnTagListKeyDown(wxKeyEvent& rEvent)
{
	if (WXK_DELETE == rEvent.GetKeyCode())
	{
		FileTagsPanelController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleRemoveTag(m_pTagsList->GetSelection());
		}
		return;
	}
	rEvent.Skip();
}

void FileTagsPanel::PopulateTags(PFile pFile)
{
	m_pTagsList->Clear();
	if (NULL == pFile)
	{
		if (NULL != m_pTagInput)
		{
			m_pTagInput->Clear();
		}
		RefreshTagInputAutocomplete();
		return;
	}

	wxArrayString tagsArray;
	const std::vector<PTag> tags = pFile->getTags();
	for (int i = 0; i < (int)tags.size(); i++)
	{
		tagsArray.Add(tags.at(i)->getName());
	}

	if (tagsArray.size() > 0)
	{
		m_pTagsList->InsertItems(tagsArray, 0);
	}
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
	RefreshTagInputAutocomplete();
}

void FileTagsPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}
