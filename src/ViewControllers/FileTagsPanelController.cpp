#include "FileTagsPanelController.h"

#include <wx/wx.h>
#include <string>
#include <vector>

#include "DeepDanbooru.h"
#include "FileInterrogationHelper.h"
#include "FileTagsPanel.h"
#include "File.h"
#include "Localization.h"
#include "Tag.h"
#include "TagCreationForm.h"
#include "TagManager.h"
#include "UiHelpers.h"

FileTagsPanelController::FileTagsPanelController(
	FileTagsPanel*  pPanel,
	IModelProvider* pModels)
	: Base(pPanel, pModels)
{
}

Tag* FileTagsPanelController::AddTagValueToFile(PFile pFile, const wxString& sTagValue)
{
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

void FileTagsPanelController::HandleAddTagViaForm()
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
		return;
	}

	PFile pFormFile = rFiles.front();
	TagCreationForm* pTagCreateDiag = new TagCreationForm(pPanel, pFormFile);
	if (wxID_OK == pTagCreateDiag->ShowModal())
	{
		for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
		{
			const wxString sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
			if (sTagValue != wxEmptyString)
			{
				for (size_t f = 0; f < rFiles.size(); ++f)
				{
					Tag* const pAdded = AddTagValueToFile(rFiles[f], sTagValue);
					if (NULL != pAdded)
					{
						Models()->Files().AddTagToFile(rFiles[f], pAdded);
					}
				}
			}
		}
		pPanel->PopulateTags(rFiles);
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
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE));
		return;
	}
	if (rFiles.size() != 1u)
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_MULTI_FILE_INTERROGATE));
		return;
	}
	PFile pFile = rFiles.front();

	InterrogateFileAsync(
		pPanel,
		Models(),
		pFile,
		[pPanel]() {
			if (NULL != pPanel)
			{
				pPanel->PopulateTags(pPanel->GetSelectedFiles());
			}
		});
}

void FileTagsPanelController::HandleQuickInputSubmit(const wxString& sTagValue)
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}

	TagManager::instance().ReconcileTagsFromDatabase();

	wxString sTrimmed = sTagValue;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
		return;
	}

	const std::string sNew = sTrimmed.ToStdString();
	bool bAnyAdded = false;
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PFile pFile = rFiles[f];
		bool bAlreadyOnFile = false;
		const std::vector<PTag>& rFileTags = pFile->getTags();
		for (size_t i = 0; i < rFileTags.size(); ++i)
		{
			const PTag pExisting = rFileTags[i];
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

		Tag* const pAdded = AddTagValueToFile(pFile, sTrimmed);
		if (NULL != pAdded && Models()->Files().AddTagToFile(pFile, pAdded))
		{
			bAnyAdded = true;
		}
	}

	if (!bAnyAdded && rFiles.size() == 1u)
	{
		wxLogWarning("%s", Localization::instance().GetString(STRING_ID::STR_TAG_ALREADY_ON_FILE));
	}
	if (bAnyAdded)
	{
		pPanel->PopulateTags(rFiles);
	}
	pPanel->ClearQuickInput();
}

void FileTagsPanelController::HandleRemoveTag(int nSelection)
{
	FileTagsPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_REMOVE));
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		wxLogWarning("%s", Localization::instance().GetString(STRING_ID::STR_SELECT_TAG_TO_REMOVE));
		return;
	}

	const wxString sTagName = pPanel->GetTagsListString(nSelection);
	if (sTagName.IsEmpty())
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_SELECTION_OUT_OF_RANGE));
		return;
	}

	const std::string sTarget = sTagName.ToStdString();
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PFile pFile = rFiles[f];
		const std::vector<PTag>& tags = pFile->getTags();
		for (size_t i = 0; i < tags.size(); ++i)
		{
			PTag pTag = tags[i];
			if (NULL != pTag && pTag->getName() == sTarget)
			{
				if (!Models()->Files().RemoveTagFromFile(pFile, pTag))
				{
					wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_REMOVE_DB_FAILED));
				}
				break;
			}
		}
	}
	pPanel->PopulateTags(rFiles);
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

void RecordNewTag(PTag /*pTag*/)
{
	/* Pending DeepDanbooru tags are persisted via CDeepDanbooruManager::AddNewTag. */
}
