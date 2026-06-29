#include "FileInfoPanelController.h"

#include <wx/wx.h>

#include "FileInfoPanel.h"
#include "File.h"
#include "Tag.h"
#include "UiHelpers.h"

FileInfoPanelController::FileInfoPanelController(FileInfoPanel* pPanel, IModelProvider* pModels)
	: Base(pPanel, pModels)
{
}

void FileInfoPanelController::HandleAddTagRequest()
{
	FileInfoPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}

	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		return;
	}

	const wxString sTagValue = wxGetTextFromUser(
		Tr(STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT));
	if (sTagValue.IsEmpty())
	{
		return;
	}

	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		if (NULL != rFiles[i])
		{
			Tag* const pTag = CreateTag(sTagValue.ToStdString());
			if (NULL != pTag)
			{
				Models()->Files().AddTagToFile(rFiles[i], pTag);
			}
		}
	}
	pPanel->DisplayTagsInfoBasedOnFiles(rFiles);
}
