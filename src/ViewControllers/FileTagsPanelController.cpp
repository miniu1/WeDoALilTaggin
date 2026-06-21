#include "FileTagsPanelController.h"

#include <wx/wx.h>

#include <fstream>
#include <string>
#include <vector>

#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"
#include "FileTagsPanel.h"
#include "File.h"
#include "Localization.h"
#include "Tag.h"
#include "TagCreationForm.h"
#include "TagManager.h"
#include "TagSuggestionDialog.h"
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

void FileTagsPanelController::ApplySuggestions(PFile pFile, const std::vector<DeepDanbooruTagSuggestion>& rSuggestions)
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel || NULL == pFile)
	{
		return;
	}

	bool bChanged = false;
	for (size_t i = 0; i < rSuggestions.size(); ++i)
	{
		const wxString sTagValue(rSuggestions[i].sTag.c_str(), wxConvUTF8);
		const std::string sNew = sTagValue.ToStdString();
		bool bAlreadyOnFile = false;
		const std::vector<PTag>& rFileTags = pFile->getTags();
		for (size_t j = 0; j < rFileTags.size(); ++j)
		{
			if (NULL != rFileTags[j] && rFileTags[j]->getName() == sNew)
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

	wxBusyInfo busy(
		Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_BUSY),
		pPanel);

	const std::vector<DeepDanbooruTagSuggestion> suggestions =
		DeepDanbooruInterrogateImage(pFile);

	if (suggestions.empty())
	{
		wxLogMessage("%s", Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_NONE));
		return;
	}

	if (DeepDanbooruConfig::instance().AutoAddInterrogation())
	{
		ApplySuggestions(pFile, suggestions);
		return;
	}

	TagSuggestionDialog dialog(pPanel, suggestions);
	if (wxID_OK == dialog.ShowModal())
	{
		ApplySuggestions(pFile, dialog.SelectedSuggestions());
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

void RecordNewTag(PTag pTag)
{
	std::ofstream newTagsFile(NEW_TAGS_FILEPATH, std::ios::app);
	if (newTagsFile)
	{
		newTagsFile << pTag->getName() << "\n";
	}
}
