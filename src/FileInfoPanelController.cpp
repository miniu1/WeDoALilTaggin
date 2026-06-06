#include "FileInfoPanelController.h"

#include <wx/wx.h>

#include "FileInfoPanel.h"
#include "File.h"
#include "Tag.h"

FileInfoPanelController::FileInfoPanelController(FileInfoPanel* pPanel)
	: ViewController(pPanel),
	  m_pPanel(pPanel)
{
}

void FileInfoPanelController::HandleAddTagRequest()
{
	if (NULL == m_pPanel)
	{
		return;
	}

	PFile pFile = m_pPanel->GetSelectedFile();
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
	m_pPanel->DisplayTagsInfoBasedOnFile(pFile);
}
