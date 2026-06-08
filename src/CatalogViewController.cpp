#include "CatalogViewController.h"

#include <wx/wx.h>

#include "CatalogView.h"
#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "FileViewerView.h"
#include "ImageViewer.h"
#include "File.h"
#include "ViewManager.h"

CatalogViewController::CatalogViewController(CatalogView* pCatalogView)
	: Base(pCatalogView),
	  m_pFilesPanel(NULL),
	  m_pFileInfoPanel(NULL)
{
}

void CatalogViewController::Init()
{
	CatalogView* const pCatalog = GetView();
	if (NULL == pCatalog)
	{
		return;
	}

	m_pFilesPanel    = pCatalog->GetFilesPanel();
	m_pFileInfoPanel = pCatalog->GetFileInfoPanel();

	if (NULL != m_pFilesPanel)
	{
		/* The FilesPanel fires this whenever its selection changes; the
		   controller is the single mediator that decides what to do with it
		   (here: refresh the sibling info panel). */
		m_pFilesPanel->SetOnSelectionChanged(
			[this](ImageViewer* pSelected) {
				OnFileSelectionChanged(pSelected);
			}
		);

		m_pFilesPanel->SetOnFileActivated(
			[this](PFile pFile) {
				OnFileActivated(pFile);
			}
		);

		/* Sync the info panel to whatever is selected right now, mirroring the
		   immediate notification the old observer registration performed. */
		OnFileSelectionChanged(m_pFilesPanel->GetSelectedImageViewer());
	}
}

void CatalogViewController::OnFileSelectionChanged(ImageViewer* pSelected)
{
	PFile pFile = (NULL != pSelected) ? pSelected->GetFile() : NULL;

	if (NULL != m_pFileInfoPanel)
	{
		m_pFileInfoPanel->DisplayTagsInfoBasedOnFile(pFile);
	}

	/* Surface the selection to the embedder (e.g. frame status bar). */
	CatalogView* const pCatalog = GetView();
	if (NULL != pCatalog)
	{
		pCatalog->NotifyFileSelected(pFile);
	}
}

void CatalogViewController::OnFileActivated(PFile pFile)
{
	if (NULL == pFile)
	{
		return;
	}
	FileViewerArgs args;
	args.pFile = pFile;
	ViewManager::instance().RequestView(AppView::FileViewer, &args);
}

bool CatalogViewController::HandleCharHook(wxKeyEvent& rEvent)
{
	CatalogView* const pCatalog = GetView();
	if (NULL == m_pFilesPanel || NULL == pCatalog)
	{
		return false;
	}

	const int key = rEvent.GetKeyCode();
	wxWindow* const focus = wxWindow::FindFocus();
	const bool bFocusInFilesColumn =
		(NULL != focus)
		&& (m_pFilesPanel->IsDescendant(focus) || (focus == m_pFilesPanel));
	/* Leave arrow keys to text controls (inline filter search bar, etc.). */
	const bool bFocusInTextEntry =
		(NULL != focus)
		&& (NULL != wxDynamicCast(focus, wxTextCtrl));

	if (!bFocusInFilesColumn || bFocusInTextEntry)
	{
		return false;
	}

	if (key == WXK_DELETE || key == WXK_NUMPAD_DELETE)
	{
		/* Top-level frame parents the confirmation dialog so it centers
		   on the window rather than on this panel. */
		return m_pFilesPanel->RequestDeleteSelectedFile(
			wxGetTopLevelParent(pCatalog)
		);
	}
	if (key == WXK_LEFT || key == WXK_RIGHT
	 || key == WXK_UP   || key == WXK_DOWN)
	{
		/* wxEVT_CHAR_HOOK on the frame runs before wxEVT_KEY_DOWN on child
		   thumbnails, so route arrow keys here explicitly. */
		return m_pFilesPanel->HandleThumbnailNavKey(rEvent);
	}
	return false;
}
