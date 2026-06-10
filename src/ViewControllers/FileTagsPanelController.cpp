#include "FileTagsPanelController.h"

#include <wx/wx.h>

#include <fstream>
#include <string>
#include <vector>

#include "DeepDanbooru.h"
#include "FileTagsPanel.h"
#include "File.h"
#include "HistoryManager.h"
#include "Localization.h"
#include "Tag.h"
#include "TagCreationForm.h"
#include "TagManager.h"
#include "UiHelpers.h"

#define NEW_TAGS_FILEPATH "new_tags.txt"

FileTagsPanelController::FileTagsPanelController(FileTagsPanel* pPanel)
	: Base(pPanel)
{
}

Tag* FileTagsPanelController::AddTagValueToFile(const wxString& sTagValue)
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return NULL;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		return NULL;
	}

	Tag* pTag = CreateTag(sTagValue.ToStdString());
	if (NULL == pTag)
	{
		wxLogError("%s: Failed to create tag for value %s", __FUNCTION__, sTagValue);
		return NULL;
	}

	pFile->addTag(pTag);

	/* Register newly-seen tags with the catalog-side bookkeeping. */
	if (NULL == GetTag(pTag))
	{
		RecordNewTag(pTag);
	}
	if (!CDeepDanbooruManager::instance().DoesTagExist(pTag))
	{
		CDeepDanbooruManager::instance().AddNewTag(pTag);
	}

	return pTag;
}

void FileTagsPanelController::HandleAddTagViaForm()
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogError("There is no selected file - Cannot add tag to non-existent file!");
		return;
	}

	TagCreationForm* pTagCreateDiag = new TagCreationForm(pPanel, pFile);
	if (wxID_OK == pTagCreateDiag->ShowModal())
	{
		for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
		{
			const wxString sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
			if (sTagValue != wxEmptyString)
			{
				Tag* const pAdded = AddTagValueToFile(sTagValue);
				if (NULL != pAdded)
				{
					HistoryManager::instance().RecordTagAddedToFile(pFile, pAdded);
				}
			}
		}
		TagManager::instance().SaveFileTagsToDatabase(pFile);
		pPanel->PopulateTags(pFile);
	}

	pTagCreateDiag->Destroy();
}

void FileTagsPanelController::HandleQuickInputSubmit(const wxString& sTagValue)
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}

	wxString sTrimmed = sTagValue;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogError("There is no selected file - Cannot add tag to non-existent file!");
		return;
	}

	/* Reject a tag the file already carries. */
	const std::string sNew = sTrimmed.ToStdString();
	const std::vector<PTag>& rFileTags = pFile->getTags();
	for (size_t i = 0; i < rFileTags.size(); ++i)
	{
		const PTag pExisting = rFileTags[i];
		if (NULL != pExisting && pExisting->getName() == sNew)
		{
			wxLogWarning("%s", Localization::instance().GetString(STRING_ID::STR_TAG_ALREADY_ON_FILE));
			pPanel->ClearQuickInput();
			return;
		}
	}

	Tag* const pAdded = AddTagValueToFile(sTrimmed);
	if (NULL != pAdded)
	{
		TagManager::instance().SaveFileTagsToDatabase(pFile);
		HistoryManager::instance().RecordTagAddedToFile(pFile, pAdded);
		pPanel->PopulateTags(pFile);
	}
}

void FileTagsPanelController::HandleRemoveTag(int nSelection)
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogError("There is no selected file - cannot remove a tag.");
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		wxLogWarning("%s", Localization::instance().GetString(STRING_ID::STR_SELECT_TAG_TO_REMOVE));
		return;
	}

	const std::vector<PTag>& tags = pFile->getTags();
	if (nSelection < 0 || nSelection >= (int)tags.size())
	{
		wxLogError("Tag selection is out of range.");
		return;
	}

	PTag pTag = tags.at(nSelection);
	if (NULL == pTag)
	{
		wxLogError("Tag is NULL at selected index.");
		return;
	}

	pFile->removeTag(pTag);
	if (!TagManager::instance().RemoveFileTagFromDatabase(pFile, pTag))
	{
		wxLogError(
			"Tag was removed from the file in memory, but removing it from the database failed."
		);
	}
	HistoryManager::instance().RecordTagRemovedFromFile(pFile, pTag);
	pPanel->PopulateTags(pFile);
}

wxArrayString FileTagsPanelController::BuildTagAutocompleteOptions() const
{
	wxArrayString options;
	const std::vector<PTag>& rTags = TagManager::instance().tags();
	for (size_t i = 0; i < rTags.size(); i++)
	{
		if (NULL != rTags.at(i))
		{
			options.Add(rTags.at(i)->getName());
		}
	}
	return options;
}

/* Declared in UiHelpers.h; lives here now that the tag-creation flow that uses
   it is owned by the controller rather than the panel view. */
   // TODO: this should be defined somewhere else...
void RecordNewTag(PTag pTag)
{
	std::ofstream newTagsFile(NEW_TAGS_FILEPATH);
	newTagsFile << pTag << "\n";
}
