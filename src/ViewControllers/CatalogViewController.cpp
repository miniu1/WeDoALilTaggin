#include "CatalogViewController.h"

#include <wx/wx.h>

#include "FileInterrogationHelper.h"
#include "CatalogView.h"
#include "IModelProvider.h"
#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "FileDetailsView.h"
#include "ImageViewer.h"
#include "File.h"
#include "SearchEngine.h"
#include "SearchFilter.h"
#include "ViewManager.h"

CatalogViewController::CatalogViewController(CatalogView* pCatalogView, IModelProvider* pModels)
	: Base(pCatalogView, pModels),
	  m_pFilesPanel(NULL),
	  m_pFileInfoPanel(NULL)
{
}

void CatalogViewController::Init()
{
	ViewController::Init();

	CatalogView* const pCatalog = GetView();
	if (NULL == pCatalog)
	{
		return;
	}

	m_pFilesPanel    = pCatalog->GetFilesPanel();
	m_pFileInfoPanel = pCatalog->GetFileInfoPanel();

	Models()->Catalog().SetOnChanged(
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
			[this](const std::vector<PFile>& rSelected) {
				OnFileSelectionChanged(rSelected);
			}
		);

		m_pFilesPanel->SetOnFileActivated(
			[this](PFile pFile) {
				OnFileActivated(pFile);
			}
		);

		/* The panel forwards committed filter queries here; the controller
		   owns the SearchEngine parsing/matching and installs a predicate. */
		m_pFilesPanel->SetOnFilterQueryChanged(
			[this](const wxString& sQuery) {
				OnFilterQueryChanged(sQuery);
			}
		);

		m_pFilesPanel->SetOnInterrogateRequested(
			[this](PFile pFile) {
				OnInterrogateRequested(pFile);
			}
		);
	}

	RefreshFromModel();

	if (NULL != m_pFilesPanel)
	{
		/* Sync the info panel to whatever is selected after the initial
		   population (RefreshFromModel clears selection). */
		OnFileSelectionChanged(m_pFilesPanel->GetSelectedFiles());
	}
}

void CatalogViewController::RefreshFromModel()
{
	if (NULL != m_pFilesPanel)
	{
		m_pFilesPanel->RefreshFromFiles(Models()->Catalog().Files());
	}
}

void CatalogViewController::RefreshSelectedFileInfo()
{
	if (NULL != m_pFilesPanel)
	{
		OnFileSelectionChanged(m_pFilesPanel->GetSelectedFiles());
	}
}

// TODO:this function seems superfluous, as RefreshSelectedFileInfo already does the same thing
void CatalogViewController::RefreshInfoPanelForCurrentSelection()
{
	RefreshSelectedFileInfo();
}

PFile CatalogViewController::AddFile(const wxString& sPath)
{
	PFile pFile = Models()->Catalog().AddFromPath(sPath);
	if (NULL != pFile && NULL != m_pFilesPanel)
	{
		m_pFilesPanel->SelectFile(pFile);
	}
	return pFile;
}

void CatalogViewController::OnFileSelectionChanged(const std::vector<PFile>& rFiles)
{
	if (NULL != m_pFileInfoPanel)
	{
		m_pFileInfoPanel->DisplayTagsInfoBasedOnFiles(rFiles);
	}

	CatalogView* const pCatalog = GetView();
	if (NULL != pCatalog)
	{
		pCatalog->NotifyFileSelected(rFiles);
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

void CatalogViewController::OnInterrogateRequested(PFile pFile)
{
	if (NULL == pFile)
	{
		return;
	}

	CatalogView* const pCatalog = GetView();
	wxWindow* const pParent = (NULL != pCatalog) ? static_cast<wxWindow*>(pCatalog) : NULL;
	if (NULL == pParent)
	{
		return;
	}

	InterrogateFileAsync(
		pParent,
		Models(),
		pFile,
		[this]() {
			RefreshSelectedFileInfo();
		});
}

void CatalogViewController::OnFilterQueryChanged(const wxString& sQuery)
{
	if (NULL == m_pFilesPanel)
	{
		return;
	}

	const SearchFilter filter = SearchEngine::ParseQuery(sQuery);
	if (filter.IsEmpty())
	{
		/* Empty/unparseable query: clear the filter so all files show. */
		m_pFilesPanel->SetFileFilter(FilesPanel::FileFilterPredicate());
		return;
	}

	/* Capture the parsed filter by value so the predicate remains valid for
	   the panel's lifetime; matching policy stays here in the controller. */
	m_pFilesPanel->SetFileFilter(
		[filter](PFile pFile)
		{
			return SearchEngine::MatchesFile(pFile, filter);
		});
}

bool CatalogViewController::RequestDeleteSelectedFile(wxWindow* dialogParent)
{
	if (NULL == m_pFilesPanel)
	{
		return false;
	}

	const std::vector<PFile> selected = m_pFilesPanel->GetSelectedFiles();
	if (selected.empty())
	{
		wxLogWarning("%s", Tr(STRING_ID::STR_CATALOG_NO_FILE_SELECTED));
		return false;
	}

	wxString msg;
	if (selected.size() == 1u)
	{
		const wxString pathMsg = wxString::FromUTF8(selected[0]->GetFilePath());
		msg = wxString::Format(
			Tr(STRING_ID::STR_CATALOG_REMOVE_FILE_CONFIRM_FMT),
			pathMsg);
	}
	else
	{
		msg = wxString::Format(
			Tr(STRING_ID::STR_CATALOG_REMOVE_FILES_CONFIRM_FMT),
			static_cast<unsigned long>(selected.size()));
	}
	wxMessageDialog dlg(
		dialogParent,
		msg,
		Tr(STRING_ID::STR_CATALOG_REMOVE_FILE_TITLE),
		wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION
	);

	if (dlg.ShowModal() != wxID_YES)
	{
		return false;
	}

	bool bAllRemoved = true;
	for (size_t i = 0; i < selected.size(); ++i)
	{
		if (!Models()->Catalog().Remove(selected[i]))
		{
			bAllRemoved = false;
		}
	}
	return bAllRemoved;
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
