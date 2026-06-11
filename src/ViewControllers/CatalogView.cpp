#include "CatalogView.h"

#include <wx/wx.h>
#include <wx/dnd.h>
#include <wx/settings.h>
#include <wx/sizer.h>

#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "CatalogViewController.h"
#include "SearchWidgets.h" /* RainbowDivider */
#include "Theme.h"
#include "File.h"

namespace {

/* Drops anywhere on the catalog's panels add the file(s) to the catalog.
   File-local so CatalogView owns its own drop wiring without leaking a type. */
class CatalogDropTarget : public wxFileDropTarget
{
public:
	explicit CatalogDropTarget(CatalogView* pCatalog) : m_pCatalog(pCatalog) {}

	bool OnDropFiles(wxCoord, wxCoord, const wxArrayString& filenames) wxOVERRIDE
	{
		if (NULL == m_pCatalog)
		{
			return false;
		}
		for (size_t i = 0; i < filenames.GetCount(); ++i)
		{
			m_pCatalog->AddFileFromPath(filenames[i]);
		}
		return true;
	}

private:
	CatalogView* m_pCatalog;
};

} /* anonymous namespace */

CatalogView::CatalogView(wxWindow* pParent, IModelProvider* pModels)
	: Base(pParent, AppView::Catalog),
	  m_pFilesPanel(NULL),
	  m_pFileInfoPanel(NULL)
{
	/* Match the child panels' background so the padding around the divider
	   line does not show the default (gray) panel background as a band. */
	SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

	/* Build the sub-panels. They no longer know about one another; the
	   controller (installed below) mediates selection between them. */
	m_pFilesPanel    = new FilesPanel(this, pModels);
	m_pFileInfoPanel = new FileInfoPanel(this, pModels);

	/* Content row: files panel, rainbow divider, file info panel. */
	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
	pRow->Add(m_pFilesPanel, 3, wxGROW);
	pRow->Add(new RainbowDivider(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 8);
	pRow->Add(m_pFileInfoPanel, 1, wxGROW);
	SetSizer(pRow);

	/* Dropped files land in the catalog whether the cursor is over the
	   thumbnail grid or the info panel. */
	m_pFilesPanel->SetDropTarget(new CatalogDropTarget(this));
	m_pFileInfoPanel->SetDropTarget(new CatalogDropTarget(this));

	/* Controller mediates FilesPanel -> FileInfoPanel selection updates.
	   BaseView takes ownership; Init() runs now that the sub-panels exist. */
	CatalogViewController* const pController = new CatalogViewController(this, pModels);
	SetController(pController);
	pController->Init();
}

void CatalogView::AddFileFromPath(const wxString& sPath)
{
	CatalogViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->AddFile(sPath);
	}
}

void CatalogView::RefreshThumbnails()
{
	CatalogViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->NotifyCatalogChanged();
	}
}

bool CatalogView::SelectFile(PFile pFile)
{
	if (NULL == m_pFilesPanel)
	{
		return false;
	}
	return m_pFilesPanel->SelectFile(pFile);
}

void CatalogView::SetSelectedImageViewer(ImageViewer* pViewer)
{
	if (NULL != m_pFilesPanel)
	{
		m_pFilesPanel->SetSelectedImageViewer(pViewer);
	}
}

void CatalogView::SetTagInfoBasedOnFile(File* pFile)
{
	if (NULL != m_pFileInfoPanel)
	{
		m_pFileInfoPanel->SetSelectedFile(pFile);
		m_pFileInfoPanel->DisplayTagsInfoBasedOnFile(pFile);
	}
}

void CatalogView::NotifyFileSelected(PFile pFile)
{
	if (m_fnOnFileSelected)
	{
		m_fnOnFileSelected(pFile);
	}
}

bool CatalogView::HandleCharHook(wxKeyEvent& rEvent)
{
	CatalogViewController* const pController = GetController();
	if (NULL != pController)
	{
		return pController->HandleCharHook(rEvent);
	}
	return false;
}
