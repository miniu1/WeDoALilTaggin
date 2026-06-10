#include "FileInfoPanelController.h"

#include <wx/wx.h>

#include "FileInfoPanel.h"
#include "File.h"
#include "Tag.h"

FileInfoPanelController::FileInfoPanelController(FileInfoPanel* pPanel)
	: Base(pPanel)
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

	const wxString sTagValue = wxGetTextFromUser("Enter tag");
	if (sTagValue.IsEmpty())
	{
		return;
	}

	pFile->addTag(new Tag(sTagValue.ToStdString()));
	pPanel->DisplayTagsInfoBasedOnFile(pFile);
}
