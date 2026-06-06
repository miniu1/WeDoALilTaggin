#include "FileTagsPanel.h"

#include <wx/wx.h>
#include <wx/statline.h>

#include <fstream>
#include <string>

#include "DeepDanbooru.h"
#include "TagCreationForm.h"
#include "TagManager.h"
#include "UiHelpers.h"
#include "UiIds.h"

#define NEW_TAGS_FILEPATH "new_tags.txt"

IMPLEMENT_DYNAMIC_CLASS(FileTagsPanel, wxPanel);

BEGIN_EVENT_TABLE(FileTagsPanel, wxPanel)
	EVT_SIZE(FileTagsPanel::OnSize)
	EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileTagsPanel::OnAddTagBtnClick)
	EVT_BUTTON(GUI_REMOVE_TAG_BUTTON_ID, FileTagsPanel::OnRemoveTagBtnClick)
	EVT_TEXT_ENTER(GUI_ID_FILE_TAGS_QUICK_INPUT, FileTagsPanel::OnTagQuickInputEnter)
END_EVENT_TABLE()

FileTagsPanel::FileTagsPanel() : FileTagsPanel(NULL)
{
}

FileTagsPanel::FileTagsPanel(wxWindow* pParent) : BaseView(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, "Tags");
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
	RefreshTagInputAutocomplete();
	m_pAddTagBtn    = new wxButton(this, GUI_ADD_TAG_BUTTON_ID, "Add Tag");
	m_pRemoveTagBtn = new wxButton(this, GUI_REMOVE_TAG_BUTTON_ID, "Remove Tag");
	wxBoxSizer* pTagButtonsSizer = new wxBoxSizer(wxHORIZONTAL);
	pTagButtonsSizer->Add(m_pAddTagBtn, 0, wxRIGHT, 4);
	pTagButtonsSizer->Add(m_pRemoveTagBtn, 0);
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pTagInput, 0, wxGROW | wxLEFT | wxRIGHT | wxBOTTOM);
	m_pSizer->Add(pTagButtonsSizer, 0, wxALIGN_LEFT);
	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
}

void FileTagsPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileTagsPanel::RefreshTagInputAutocomplete()
{
	if (NULL == m_pTagInput)
	{
		return;
	}
	wxArrayString options;
	for (int i = 0; i < (int)TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pTagInput->AutoComplete(options);
}

void FileTagsPanel::OnAddTagBtnClick(wxCommandEvent& rEvent)
{
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file - Cannot add tag to non-existent file!");
	}
	else
	{
		TagCreationForm* pTagCreateDiag = new TagCreationForm(this, m_pSelectedFile);
		const int nCommand = pTagCreateDiag->ShowModal();
		if (wxID_OK == nCommand)
		{
			bool bTagFound = false;
			wxString sTagValue;
			Tag* pTag = NULL;
			for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
			{
				sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
				if (sTagValue != wxEmptyString)
				{
					pTag = CreateTag(sTagValue.ToStdString());
					if (NULL == pTag)
					{
						wxLogError("%s: Failed to create tag for value %s", __FUNCTION__, sTagValue);
					}
					else
					{
						m_pSelectedFile->addTag(pTag);

						bTagFound = (GetTag(pTag) != NULL);
						if (!bTagFound)
						{
							RecordNewTag(pTag);
						}

						bTagFound = CDeepDanbooruManager::instance().DoesTagExist(pTag);
						if (!bTagFound)
						{
							CDeepDanbooruManager::instance().AddNewTag(pTag);
						}
					}
				}
			}
			TagManager::instance().SaveFileTagsToDatabase(m_pSelectedFile);

			PopulateTags(m_pSelectedFile);
		}

		pTagCreateDiag->Destroy();
	}

	rEvent.Skip();
}

void FileTagsPanel::OnTagQuickInputEnter(wxCommandEvent& rEvent)
{
	(void)rEvent;
	wxString sTagValue = m_pTagInput->GetValue();
	sTagValue.Trim(true);
	sTagValue.Trim(false);
	if (sTagValue.IsEmpty())
	{
		return;
	}
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file - Cannot add tag to non-existent file!");
		return;
	}
	const std::string sNew = sTagValue.ToStdString();
	const std::vector<PTag>& rFileTags = m_pSelectedFile->getTags();
	for (size_t i = 0; i < rFileTags.size(); ++i)
	{
		const PTag pExisting = rFileTags[i];
		if (NULL != pExisting && pExisting->getName() == sNew)
		{
			wxLogWarning("That tag is already on this file.");
			m_pTagInput->Clear();
			return;
		}
	}

	Tag* pTag = CreateTag(sNew);
	if (NULL == pTag)
	{
		wxLogError("%s: Failed to create tag for value %s", __FUNCTION__, sTagValue);
	}
	else
	{
		m_pSelectedFile->addTag(pTag);

		bool bTagFound = (GetTag(pTag) != NULL);
		if (!bTagFound)
		{
			RecordNewTag(pTag);
		}

		bTagFound = CDeepDanbooruManager::instance().DoesTagExist(pTag);
		if (!bTagFound)
		{
			CDeepDanbooruManager::instance().AddNewTag(pTag);
		}

		TagManager::instance().SaveFileTagsToDatabase(m_pSelectedFile);
		PopulateTags(m_pSelectedFile);
	}
}

void FileTagsPanel::OnRemoveTagBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file - cannot remove a tag.");
	}
	else
	{
		const int nSel = m_pTagsList->GetSelection();
		if (nSel == wxNOT_FOUND)
		{
			wxLogWarning("Select a tag in the list to remove it.");
		}
		else
		{
			const std::vector<PTag>& tags = m_pSelectedFile->getTags();
			if (nSel < 0 || nSel >= (int)tags.size())
			{
				wxLogError("Tag selection is out of range.");
			}
			else
			{
				PTag pTag = tags.at(nSel);
				if (NULL == pTag)
				{
					wxLogError("Tag is NULL at selected index.");
				}
				else
				{
					m_pSelectedFile->removeTag(pTag);
					if (!TagManager::instance().RemoveFileTagFromDatabase(m_pSelectedFile, pTag))
					{
						wxLogError(
							"Tag was removed from the file in memory, but removing it from the database failed."
						);
					}
					PopulateTags(m_pSelectedFile);
				}
			}
		}
	}
}

void RecordNewTag(PTag pTag)
{
	std::ofstream newTagsFile(NEW_TAGS_FILEPATH);
	newTagsFile << pTag << "\n";
}

void FileTagsPanel::PopulateTags(PFile file)
{
	m_pTagsList->Clear();
	if (NULL == file)
	{
		if (NULL != m_pTagInput)
		{
			m_pTagInput->Clear();
		}
		RefreshTagInputAutocomplete();
		return;
	}

	wxArrayString tagsArray;
	const std::vector<PTag> tags = file->getTags();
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
