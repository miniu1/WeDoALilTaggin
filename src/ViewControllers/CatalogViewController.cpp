#include "CatalogViewController.h"

#include <wx/wx.h>

#include <cstdlib>

#include "FileInterrogationHelper.h"
#include "CatalogView.h"
#include "IModelProvider.h"
#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "FileDetailsView.h"
#include "ImageViewer.h"
#include "File.h"
#include "Media/MediaFileType.h"
#include "SearchEngine.h"
#include "SearchFilter.h"
#include "ViewManager.h"
#include "logging/Logging.h"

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

	PushMediaKindFilterOptions();

	Models()->Catalog().SetOnChanged(
		[this]() {
			RefreshFromModel();
		}
	);

	RefreshFromModel();

	if (NULL != m_pFilesPanel)
	{
		/* Sync the info panel to whatever is selected after the initial
		   population (RefreshFromModel clears selection). */
		HandleFileSelectionChanged(m_pFilesPanel->GetSelectedFiles());
	}

	/* Agent/demo capture: TAG_SPAN_POPUP_DEMO=1 opens the first video file's
	   File Details so the span hover popup can be shown without mouse ops. */
	const char* const pszDemo = std::getenv("TAG_SPAN_POPUP_DEMO");
	if ((NULL != pszDemo) && (pszDemo[0] != '\0') && (pszDemo[0] != '0'))
	{
		const std::vector<PFile>& rFiles = Models()->Catalog().Files();
		PFile pVideo = NULL;
		for (size_t i = 0; i < rFiles.size(); ++i)
		{
			if ((NULL != rFiles[i])
				&& (EMediaKind::Video == rFiles[i]->GetMediaKind()))
			{
				pVideo = rFiles[i];
				break;
			}
		}
		if (NULL != pVideo)
		{
			pCatalog->CallAfter([this, pVideo]() {
				HandleFileActivated(pVideo);
			});
		}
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
		HandleFileSelectionChanged(m_pFilesPanel->GetSelectedFiles());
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

void CatalogViewController::HandleFileSelectionChanged(const std::vector<PFile>& rFiles)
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

void CatalogViewController::HandleFileActivated(PFile pFile)
{
	if (NULL == pFile)
	{
		return;
	}
	FileDetailsArgs args;
	args.pFile = pFile;
	ViewManager::instance().RequestView(AppView::FileDetails, &args);
}

void CatalogViewController::HandleInterrogateRequested(PFile pFile)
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

bool CatalogViewController::CanInterrogate(PFile pFile) const
{
	return (NULL != Models()) && Models()->AiInterrogation().CanInterrogate(pFile);
}

CThumbnail CatalogViewController::LoadThumbnail(PFile pFile) const
{
	CThumbnail thumb;
	if (NULL != Models())
	{
		thumb = Models()->Catalog().LoadThumbnail(pFile);
	}
	return thumb;
}

void CatalogViewController::HandleFilterQueryChanged(const wxString& sQuery)
{
	if (NULL == m_pFilesPanel)
	{
		return;
	}

	const SearchFilter filter = SearchEngine::ParseQuery(sQuery);
	if (filter.IsEmpty())
	{
		/* Empty/unparseable query: no query constraint. */
		m_fnQueryFilter = std::function<bool(PFile)>();
	}
	else
	{
		/* Capture the parsed filter by value so the predicate remains valid
		   for the panel's lifetime; matching policy stays here. */
		m_fnQueryFilter = [filter](PFile pFile)
		{
			return SearchEngine::MatchesFile(pFile, filter);
		};
	}
	RebuildFileFilter();
}

void CatalogViewController::HandleMediaKindFilterToggled(EMediaKind eKind)
{
	if (m_activeMediaKinds.erase(eKind) == 0)
	{
		m_activeMediaKinds.insert(eKind);
	}
	PushMediaKindFilterOptions();
	RebuildFileFilter();
}

void CatalogViewController::OnLanguageChanged()
{
	Base::OnLanguageChanged();
	PushMediaKindFilterOptions();
}

void CatalogViewController::PushMediaKindFilterOptions()
{
	if (NULL == m_pFilesPanel)
	{
		return;
	}

	const wxString sTooltip = Tr(STRING_ID::STR_MEDIA_KIND_FILTER_TOOLTIP);
	std::vector<CMediaKindFilterOption> options;
	for (size_t k = 0; k < MediaFileType::MediaKindCount(); ++k)
	{
		const CMediaKindInfo& rInfo = MediaFileType::MediaKindInfoAt(k);
		CMediaKindFilterOption option;
		option.eKind    = rInfo.eKind;
		option.sLabel   = Loc().GetStringByKey(wxString::FromUTF8(rInfo.pszLabelKey));
		option.sTooltip = sTooltip;
		option.bActive  = (m_activeMediaKinds.count(rInfo.eKind) > 0);
		options.push_back(option);
	}

	CMediaKindFilterOption other;
	other.eKind    = EMediaKind::Unknown;
	other.sLabel   = Tr(STRING_ID::STR_MEDIA_KIND_OTHER);
	other.sTooltip = sTooltip;
	other.bActive  = (m_activeMediaKinds.count(EMediaKind::Unknown) > 0);
	options.push_back(other);

	m_pFilesPanel->SetMediaKindFilterOptions(options);
}

void CatalogViewController::RebuildFileFilter()
{
	if (NULL == m_pFilesPanel)
	{
		return;
	}

	if (!m_fnQueryFilter && m_activeMediaKinds.empty())
	{
		m_pFilesPanel->SetFileFilter(FilesPanel::FileFilterPredicate());
	}
	else
	{
		const std::function<bool(PFile)> fnQuery = m_fnQueryFilter;
		const std::set<EMediaKind>       kinds   = m_activeMediaKinds;
		m_pFilesPanel->SetFileFilter(
			[fnQuery, kinds](PFile pFile)
			{
				const bool bKindOk = (NULL != pFile)
					&& MediaFileType::KindPassesFilter(kinds, pFile->GetMediaKind());
				return bKindOk && (!fnQuery || fnQuery(pFile));
			});
	}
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
		LOGWARN("%s", Tr(STRING_ID::STR_CATALOG_NO_FILE_SELECTED).ToStdString().c_str());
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
