#include "FileTagsPanelController.h"

#include <wx/wx.h>
#include <string>
#include <vector>

#include "FileInterrogationHelper.h"
#include "FileTagsPanel.h"
#include "File.h"
#include "Localization.h"
#include "TagCreationForm.h"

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
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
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
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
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
		if (!Models()->Tags().FileHasTag(pFile, sTarget))
		{
			continue;
		}
		if (!Models()->Tags().RemoveTagByNameFromFile(pFile, sTarget))
		{
			wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_TAG_REMOVE_DB_FAILED));
		}
	}
	pPanel->PopulateTags(rFiles);
}

wxArrayString FileTagsPanelController::BuildTagAutocompleteOptions() const
{
	wxArrayString options;
	const std::vector<std::string> names = Models()->Tags().TagNamesForAutocomplete();
	for (size_t i = 0; i < names.size(); ++i)
	{
		options.Add(names[i]);
	}
	return options;
}
