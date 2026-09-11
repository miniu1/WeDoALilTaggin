#include "FileTagsPanelController.h"

#include <wx/wx.h>
#include <string>
#include <vector>

#include "FileInterrogationHelper.h"
#include "FileTagsPanel.h"
#include "File.h"
#include "Localization.h"
#include "TagAutocompleteCompleter.h"
#include "TagCreationForm.h"
#include "logging/Logging.h"

FileTagsPanelController::FileTagsPanelController(
	FileTagsPanel*  pPanel,
	IModelProvider* pModels)
	: Base(pPanel, pModels)
{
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
		LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD).ToStdString().c_str());
		return;
	}

	PFile pFormFile = rFiles.front();
	TagCreationForm* pTagCreateDiag = new TagCreationForm(pPanel, pFormFile, Models());
	if (wxID_OK == pTagCreateDiag->ShowModal())
	{
		bool bAnyAdded = false;
		for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
		{
			const wxString sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
			if (sTagValue != wxEmptyString)
			{
				const std::string sName = sTagValue.ToStdString();
				for (size_t f = 0; f < rFiles.size(); ++f)
				{
					if (Models()->Tags().AddTagByNameToFile(rFiles[f], sName))
					{
						bAnyAdded = true;
					}
				}
			}
		}
		if (bAnyAdded)
		{
			pPanel->PopulateTags(rFiles);
		}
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
		LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE).ToStdString().c_str());
		return;
	}
	if (rFiles.size() != 1u)
	{
		LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_MULTI_FILE_INTERROGATE).ToStdString().c_str());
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

	Models()->Tags().ReconcileTags();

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
		LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD).ToStdString().c_str());
		return;
	}

	const std::string sNew = sTrimmed.ToStdString();
	bool bAnyAdded = false;
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PFile pFile = rFiles[f];
		if (Models()->Tags().FileHasTag(pFile, sNew))
		{
			continue;
		}

		if (Models()->Tags().AddTagByNameToFile(pFile, sNew))
		{
			bAnyAdded = true;
		}
	}

	if (!bAnyAdded && rFiles.size() == 1u)
	{
		LOGWARN("%s", Localization::instance().GetString(STRING_ID::STR_TAG_ALREADY_ON_FILE).ToStdString().c_str());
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
		LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_REMOVE).ToStdString().c_str());
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		LOGWARN("%s", Localization::instance().GetString(STRING_ID::STR_SELECT_TAG_TO_REMOVE).ToStdString().c_str());
		return;
	}

	const wxString sTagName = pPanel->GetTagsListString(nSelection);
	if (sTagName.IsEmpty())
	{
		LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_SELECTION_OUT_OF_RANGE).ToStdString().c_str());
		return;
	}

	const std::string sTarget = sTagName.ToStdString();
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PFile pFile = rFiles[f];
		if (!Models()->Tags().FileHasTag(pFile, sTarget))
		{
			continue;
		}
		if (!Models()->Tags().RemoveTagByNameFromFile(pFile, sTarget))
		{
			LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_TAG_REMOVE_DB_FAILED).ToStdString().c_str());
		}
	}
	pPanel->PopulateTags(rFiles);
}

void FileTagsPanelController::BindTagInputAutocomplete(wxTextCtrl* pTagInput)
{
	if (NULL == pTagInput || NULL == Models())
	{
	}
	else
	{
		BindTagAutocomplete(pTagInput, &Models()->Tags());
	}
}

