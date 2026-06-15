#include "FileInfoPanelController.h"

#include <wx/wx.h>

#include "FileInfoPanel.h"
#include "File.h"
#include "Localization.h"
#include "Tag.h"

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

	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		return;
	}

	const wxString sTagValue = wxGetTextFromUser(
		Localization::instance().GetString(STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT));
	if (sTagValue.IsEmpty())
	{
		return;
	}

	pFile->addTag(new Tag(sTagValue.ToStdString()));
	pPanel->DisplayTagsInfoBasedOnFile(pFile);
}
