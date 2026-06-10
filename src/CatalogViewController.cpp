#include "CatalogViewController.h"

#include <wx/wx.h>

#include "CatalogModel.h"
#include "CatalogView.h"
#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "FileDetailsView.h"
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

	m_model.SetOnChanged(
		[this]() {
			RefreshFromModel();
		}
	);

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
	}

	RefreshFromModel();

	if (NULL != m_pFilesPanel)
	{
		/* Sync the info panel to whatever is selected after the initial
		   population (RefreshFromModel clears selection). */
		OnFileSelectionChanged(m_pFilesPanel->GetSelectedImageViewer());
	}
}

void CatalogViewController::RefreshFromModel()
{
	if (NULL != m_pFilesPanel)
	{
		m_pFilesPanel->RefreshFromFiles(m_model.Files());
	}
}

PFile CatalogViewController::AddFile(const wxString& sPath)
{
	PFile pFile = m_model.AddFromPath(sPath);
	if (NULL != pFile && NULL != m_pFilesPanel)
	{
		m_pFilesPanel->SelectFile(pFile);
	}
	return pFile;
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
	FileDetailsArgs args;
	args.pFile = pFile;
	ViewManager::instance().RequestView(AppView::FileDetails, &args);
}

bool CatalogViewController::RequestDeleteSelectedFile(wxWindow* dialogParent)
{
	if (NULL == m_pFilesPanel)
	{
		return false;
	}

	PFile pFile = m_pFilesPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogWarning("No file selected for deletion.");
		return false;
	}

	const wxString pathMsg = wxString::FromUTF8(pFile->GetFilePath());
	const wxString msg =
		"Remove this file from the catalog?\n\n" + pathMsg +
		"\n\nThe file row and all tag, attribute, and entity links for this file will be "
		"removed from the database. Existing tags, attributes, and entities are not deleted.";
	wxMessageDialog dlg(
		dialogParent,
		msg,
		"Confirm remove file",
		wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION
	);

	if (dlg.ShowModal() != wxID_YES)
	{
		return false;
	}

	return m_model.Remove(pFile);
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
		return RequestDeleteSelectedFile(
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
