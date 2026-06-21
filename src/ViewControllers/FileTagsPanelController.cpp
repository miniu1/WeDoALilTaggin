#include "FileTagsPanelController.h"

#include <wx/wx.h>

#include <fstream>
#include <string>
#include <vector>

#include "DeepDanbooru.h"
#include "FileTagsPanel.h"
#include "File.h"
#include "Localization.h"
#include "Tag.h"
#include "TagCreationForm.h"
#include "TagManager.h"
#include "UiHelpers.h"

#define NEW_TAGS_FILEPATH "new_tags.txt"

FileTagsPanelController::FileTagsPanelController(
	FileTagsPanel*  pPanel,
	IModelProvider* pModels)
	: Base(pPanel, pModels)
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
		wxLogError(
			Localization::instance().GetString(STRING_ID::STR_TAG_CREATE_FAILED_FMT),
			sTagValue);
		return NULL;
	}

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
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
		return;
	}

	TagCreationForm* pTagCreateDiag = new TagCreationForm(pPanel, pFile, Models());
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
					Models()->Files().AddTagToFile(pFile, pAdded);
				}
			}
		}
		pPanel->PopulateTags(pFile);
	}

	pTagCreateDiag->Destroy();
}

void FileTagsPanelController::HandleInterrogate()
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE));
		return;
	}

	// TODO: run this on a worker thread - interrogation is slow and freezes the UI.
	const wxArrayString suggestedTags = DeepDanbooruInterrogateCLIPOnImage(pFile);

	bool bChanged = false;
	for (size_t i = 0; i < suggestedTags.GetCount(); ++i)
	{
		wxString sTagValue = suggestedTags.Item(i);
		sTagValue.Trim(true);
		sTagValue.Trim(false);
		if (sTagValue.IsEmpty())
		{
			continue;
		}

		/* Skip suggestions the file already carries. */
		const std::string sNew = sTagValue.ToStdString();
		bool bAlreadyOnFile = false;
		const std::vector<PTag>& rFileTags = pFile->getTags();
		for (size_t j = 0; j < rFileTags.size(); ++j)
		{
			const PTag pExisting = rFileTags[j];
			if (NULL != pExisting && pExisting->getName() == sNew)
			{
				bAlreadyOnFile = true;
				break;
			}
		}
		if (bAlreadyOnFile)
		{
			continue;
		}

		Tag* const pAdded = AddTagValueToFile(sTagValue);
		if (NULL != pAdded && Models()->Files().AddTagToFile(pFile, pAdded))
		{
			bChanged = true;
		}
	}

	if (bChanged)
	{
		pPanel->PopulateTags(pFile);
	}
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
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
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
	if (NULL != pAdded && Models()->Files().AddTagToFile(pFile, pAdded))
	{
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
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_REMOVE));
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
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_SELECTION_OUT_OF_RANGE));
		return;
	}

	PTag pTag = tags.at(nSelection);
	if (NULL == pTag)
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NULL_AT_INDEX));
		return;
	}

	if (!Models()->Files().RemoveTagFromFile(pFile, pTag))
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_REMOVE_DB_FAILED));
	}
	pPanel->PopulateTags(pFile);
}

wxArrayString FileTagsPanelController::BuildTagAutocompleteOptions() const
{
	wxArrayString options;
	const std::vector<PTag>& rTags = Models()->Files().AllTags();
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
