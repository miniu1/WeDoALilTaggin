#include "FilesPanel.h"

#include <wx/wx.h>

#include <algorithm>
#include <vector>

#include "CatalogView.h"
#include "CatalogViewController.h"
#include "ImageViewer.h"
#include "FilterIconButton.h"
#include "ThumbnailSizeButton.h"
#include "ToggleChipButton.h"
#include "SearchWidgets.h"
#include "UiIds.h"
#include "UiLayout.h"
#include "logging/Logging.h"
/* ========================================================================= */
/* =============================== FilesPanel ============================== */
/* ========================================================================= */
/* Declaration in FilesPanel.h; method bodies follow. */

FilesPanel::FilesPanel(wxWindow* parent) : BaseView(parent),
	m_pText(NULL), m_pToolbar(NULL), m_pFilterIcon(NULL),
	m_pInlineSearchBar(NULL), m_bInlineSearchVisible(false),
	m_pThumbSizeBar(NULL), m_pThumbSizeSmall(NULL),
	m_pThumbSizeMedium(NULL), m_pThumbSizeLarge(NULL),
	m_pKindChipSizer(NULL),
	m_nThumbStridePx(FILES_PANEL_THUMB_STRIDE_FROM_LENGTH(FILES_PANEL_THUMB_LENGTH_MEDIUM_PX)),
	m_pPrevPageBtn(NULL), m_pPageCounter(NULL), m_pNextPageBtn(NULL),
	m_pThumbArea(NULL),
	m_pAnchorViewer(NULL), m_nCurrentPage(0)
{
}

void FilesPanel::BuildWidgets()
{
	m_pText = new wxStaticText(
		this,
		wxID_ANY,
		wxEmptyString);
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);

	/* Thin toolbar row that sits between the "Files" title and the
	   thumbnail grid. Currently it only hosts the filter icon, but it is
	   structured as a separate panel so future actions (sort, view mode,
	   etc.) can be dropped in without disturbing the rest of the layout. */
	m_pToolbar = new wxPanel(this, wxID_ANY);
	m_pFilterIcon = new FilterIconButton(m_pToolbar, GUI_ID_FILES_PANEL_FILTER);
	wxBoxSizer* const pToolbarSizer = new wxBoxSizer(wxHORIZONTAL);
	pToolbarSizer->Add(m_pFilterIcon, 0, wxALIGN_CENTER_VERTICAL | wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
	m_pToolbar->SetSizer(pToolbarSizer);

	m_pPrevPageBtn = new wxButton(
		this,
		GUI_ID_FILES_PANEL_PAGE_PREV,
		wxEmptyString);
	m_pPageCounter = new wxStaticText(
		this,
		wxID_ANY,
		wxEmptyString);
	m_pNextPageBtn = new wxButton(
		this,
		GUI_ID_FILES_PANEL_PAGE_NEXT,
		wxEmptyString);
	m_pThumbArea = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
		wxTAB_TRAVERSAL);
	/* Make the thumb area focusable so it can receive arrow-key events
	   after the user deselects with a click on its empty space. */
	m_pThumbArea->SetCanFocus(true);

	/* Click on either the FilesPanel itself (its own gutter regions) or on
	   the thumb area's empty space (between/around thumbnails) is treated
	   as a deselect. Clicks that land on an ImageViewer never reach these
	   handlers because the child window receives the event first. */
	this->Bind(wxEVT_LEFT_DOWN,        &FilesPanel::OnDeselectClick, this);
	m_pThumbArea->Bind(wxEVT_LEFT_DOWN, &FilesPanel::OnDeselectClick, this);
	/* Arrow-key handler is bound in three places so it fires regardless of
	   what currently has focus inside the files area: the thumb area
	   (after a deselect click) gets one binding here, and each ImageViewer
	   gets its own binding in AddFile(). */
	m_pThumbArea->Bind(wxEVT_KEY_DOWN,  &FilesPanel::OnNavKey,        this);

	BuildThumbnailSizeBar();

	m_pRootSizer = new wxBoxSizer(wxVERTICAL);
	m_pRootSizer->Add(m_pText, 0, wxGROW | wxALL, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	m_pRootSizer->Add(m_pToolbar, 0, wxEXPAND | wxLEFT | wxRIGHT, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	m_pRootSizer->Add(m_pThumbSizeBar, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	m_pRootSizer->Add(m_pThumbArea, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	wxBoxSizer* const pPageNavSizer = new wxBoxSizer(wxHORIZONTAL);
	pPageNavSizer->Add(m_pPrevPageBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	pPageNavSizer->Add(m_pPageCounter, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	pPageNavSizer->Add(m_pNextPageBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT | wxTOP | wxBOTTOM, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	m_pRootSizer->Add(pPageNavSizer, 0, wxALIGN_LEFT | wxLEFT | wxRIGHT | wxBOTTOM, FILES_PANEL_THUMB_CELL_MARGIN_PX);
	SetSizer(m_pRootSizer);

	BuildInlineSearchBar();
}

FilesPanel::FilesPanel() : FilesPanel(NULL)
{

}

void FilesPanel::Render(wxDC& dc)
{

}

void FilesPanel::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void FilesPanel::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void FilesPanel::OnSize(wxSizeEvent& event)
{
	Layout();
	LayoutThumbnailGrid();
	Refresh();
	event.Skip();
}

std::vector<ImageViewer*> FilesPanel::GetVisibleImageViewers() const
{
	std::vector<ImageViewer*> out;
	out.reserve(m_Images.size());
	if (!m_fileFilter)
	{
		out = m_Images;
		return out;
	}
	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		ImageViewer* const pV = m_Images[i];
		if (NULL == pV)
		{
			continue;
		}
		if (m_fileFilter(pV->GetFile()))
		{
			out.push_back(pV);
		}
	}
	return out;
}

void FilesPanel::SetFileFilter(const FileFilterPredicate& pred)
{
	m_fileFilter = pred;
	m_nCurrentPage = 0u;
	LayoutThumbnailGrid();
	Refresh();
	Update();
}

unsigned FilesPanel::GetThumbnailGridPageCapacity() const
{
	if (m_pThumbArea == NULL)
	{
		return 1u;
	}
	const int nStride = m_nThumbStridePx;
	wxSize ThumbnailAreaSize = m_pThumbArea->GetClientSize();
	int nAvailW = ThumbnailAreaSize.GetWidth();
	int nAvailH = ThumbnailAreaSize.GetHeight();
	if (nAvailW < 1)
	{
		nAvailW = nStride;
	}
	if (nAvailH < 1)
	{
		nAvailH = nStride;
	}
	const int nCols = std::max(1, nAvailW / nStride);
	const unsigned nRows = static_cast<unsigned>(std::max(1, nAvailH / nStride));
	return static_cast<unsigned>(nCols) * nRows;
}

void FilesPanel::LayoutThumbnailGrid()
{
	/* Hide everything first; the loop below shows only those on the current
	   page of the filtered subset. */
	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		if (NULL != m_Images[i])
		{
			m_Images[i]->Show(false);
		}
	}

	if (NULL == m_pThumbArea)
	{
		UpdateFilesPanelPageNavControls();
		return;
	}

	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	const unsigned nNumImages = (unsigned)rVisible.size();
	if (nNumImages == 0)
	{
		UpdateFilesPanelPageNavControls();
		return;
	}

	const int nStride = m_nThumbStridePx;
	const unsigned nNumImagesPerPage = GetThumbnailGridPageCapacity();
	wxSize ThumbnailAreaSize = m_pThumbArea->GetClientSize();
	int nAvailW = ThumbnailAreaSize.GetWidth();
	if (nAvailW < 1)
	{
		nAvailW = nStride;
	}
	const int nCols = std::max(1, nAvailW / nStride);
	const unsigned ucols = (unsigned)nCols;
	const unsigned nTotalPages = (nNumImages + nNumImagesPerPage - 1) / nNumImagesPerPage;

	if (m_nCurrentPage >= nTotalPages)
	{
		m_nCurrentPage = 0;
	}
	const unsigned pageStart = m_nCurrentPage * nNumImagesPerPage;
	const unsigned nOnThisPage = (pageStart >= nNumImages) ? 0u : std::min(nNumImagesPerPage, nNumImages - pageStart);
	for (unsigned i = 0; i < nOnThisPage; ++i)
	{
		const unsigned row = i / ucols;
		const unsigned col = i % ucols;
		const int x = static_cast<int>(col * (unsigned)nStride);
		const int y = static_cast<int>(row * (unsigned)nStride);
		ImageViewer* const p = rVisible[pageStart + i];
		p->SetSize(x, y, nStride, nStride);
		p->Show(true);
	}
	UpdateFilesPanelPageNavControls();
}

void FilesPanel::UpdateFilesPanelPageNavControls()
{
	if (m_pPrevPageBtn == NULL || m_pNextPageBtn == NULL)
	{
		return;
	}
	const unsigned nNumImages = (unsigned)GetVisibleImageViewers().size();
	bool bEnablePrev = false;
	bool bEnableNext = false;
	unsigned nPages = 0u;
	if (nNumImages > 0u)
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		if (nCap > 0u)
		{
			nPages = (nNumImages + nCap - 1u) / nCap;
			if (nPages > 1u)
			{
				bEnablePrev = (m_nCurrentPage > 0u);
				bEnableNext = (m_nCurrentPage + 1u < nPages);
			}
		}
	}
	if (m_pPageCounter != NULL)
	{
		wxString pageLabel;
		if (nNumImages == 0u || nPages == 0u)
		{
			pageLabel = GetString(STRING_ID::STR_FILES_PANEL_PAGE_PLACEHOLDER);
		}
		else
		{
			const unsigned nDisplayPage = m_nCurrentPage + 1u;
			pageLabel = wxString::Format(wxT("%u / %u"), nDisplayPage, nPages);
		}
		m_pPageCounter->SetLabel(pageLabel);
	}
	m_pPrevPageBtn->Enable(bEnablePrev);
	m_pNextPageBtn->Enable(bEnableNext);
}

void FilesPanel::ApplyThumbnailPageChange()
{
	Layout();
	LayoutThumbnailGrid();
	Refresh();
	if (m_selectedViewers.empty())
	{
		return;
	}
	std::vector<ImageViewer*> stillSelectable;
	stillSelectable.reserve(m_selectedViewers.size());
	for (size_t i = 0; i < m_selectedViewers.size(); ++i)
	{
		ImageViewer* const pViewer = m_selectedViewers[i];
		if (NULL != pViewer && IsImageViewerSelectable(pViewer))
		{
			stillSelectable.push_back(pViewer);
		}
	}
	if (stillSelectable.size() != m_selectedViewers.size())
	{
		SetSelection(stillSelectable);
	}
	else if (stillSelectable.empty())
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
		const unsigned nNumImages = static_cast<unsigned>(rVisible.size());
		const unsigned pageStart = m_nCurrentPage * nCap;
		if (pageStart < nNumImages)
		{
			SetSelectedImageViewer(rVisible[pageStart]);
		}
		else
		{
			SetSelectedImageViewer(NULL);
		}
	}
}

void FilesPanel::OnFilesPanelPagePrev(wxCommandEvent& rEvent)
{
	(void)rEvent;
	const unsigned nNumImages = (unsigned)m_Images.size();
	if (nNumImages > 0u && m_nCurrentPage > 0u)
	{
		--m_nCurrentPage;
		ApplyThumbnailPageChange();
	}
}

void FilesPanel::OnFilesPanelPageNext(wxCommandEvent& rEvent)
{
	(void)rEvent;
	const unsigned nNumImages = (unsigned)m_Images.size();
	if (nNumImages > 0u)
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		if (nCap > 0u)
		{
			const unsigned nPages = (nNumImages + nCap - 1u) / nCap;
			if (m_nCurrentPage + 1u < nPages)
			{
				++m_nCurrentPage;
				ApplyThumbnailPageChange();
			}
		}
	}
}

void FilesPanel::OnMouse(wxMouseEvent& rEvent)
{
	LOGINFO("Mouse event!");
}

void FilesPanel::OnClick(wxMouseEvent& rEvent)
{
	// TODO: remove
	LOGINFO("Clicked!");
	wxObject* object = rEvent.GetEventObject();
	wxClassInfo* classInfo = object->GetClassInfo();
	if (object->IsKindOf(GetClassInfo()))
	{
		LOGINFO("Clicked on FilesPanel!");
	}
}

void FilesPanel::OnEnter(wxMouseEvent& rEvent)
{
	LOGINFO("Entered!");
}

bool FilesPanel::DoesFileExist(const File* pFile)
{
	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL");
		return false;
	}

	for (size_t i = 0; i < m_Images.size(); i++)
	{
		ImageViewer* pView = m_Images[i];
		if (NULL == pView)
		{
			continue;
		}
		const PFile pShown = pView->GetFile();
		if (NULL == pShown)
		{
			continue;
		}
		if (pShown == pFile || *pShown == *pFile)
		{
			return true;
		}
	}

	return false;
}

void FilesPanel::ClearSelection()
{
	for (size_t i = 0; i < m_selectedViewers.size(); ++i)
	{
		if (NULL != m_selectedViewers[i])
		{
			m_selectedViewers[i]->SetSelected(false);
		}
	}
	m_selectedViewers.clear();
}

void FilesPanel::SyncSelectionVisuals()
{
	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		ImageViewer* const pViewer = m_Images[i];
		if (NULL == pViewer)
		{
			continue;
		}
		const bool bSelected =
			std::find(m_selectedViewers.begin(), m_selectedViewers.end(), pViewer)
			!= m_selectedViewers.end();
		pViewer->SetSelected(bSelected);
	}
}

void FilesPanel::SetSelection(const std::vector<ImageViewer*>& rViewers)
{
	ClearSelection();
	for (size_t i = 0; i < rViewers.size(); ++i)
	{
		ImageViewer* const pViewer = rViewers[i];
		if (NULL == pViewer || !IsImageViewerSelectable(pViewer))
		{
			continue;
		}
		if (std::find(m_selectedViewers.begin(), m_selectedViewers.end(), pViewer)
			== m_selectedViewers.end())
		{
			m_selectedViewers.push_back(pViewer);
		}
	}
	SyncSelectionVisuals();
	if (!m_selectedViewers.empty())
	{
		m_selectedViewers.back()->SetFocus();
	}
	NotifySelectionChanged();
}

void FilesPanel::ToggleViewerInSelection(ImageViewer* pViewer)
{
	if (NULL == pViewer || !IsImageViewerSelectable(pViewer))
	{
		return;
	}
	const std::vector<ImageViewer*>::iterator it =
		std::find(m_selectedViewers.begin(), m_selectedViewers.end(), pViewer);
	if (it != m_selectedViewers.end())
	{
		(*it)->SetSelected(false);
		m_selectedViewers.erase(it);
	}
	else
	{
		pViewer->SetSelected(true);
		m_selectedViewers.push_back(pViewer);
		pViewer->SetFocus();
	}
	NotifySelectionChanged();
}

void FilesPanel::HandleThumbnailClick(ImageViewer* pViewer, bool bCtrl, bool bShift)
{
	if (NULL == pViewer || !IsImageViewerSelectable(pViewer))
	{
		return;
	}

	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	if (bShift && NULL != m_pAnchorViewer)
	{
		const std::vector<ImageViewer*>::const_iterator itAnchor =
			std::find(rVisible.begin(), rVisible.end(), m_pAnchorViewer);
		const std::vector<ImageViewer*>::const_iterator itClick =
			std::find(rVisible.begin(), rVisible.end(), pViewer);
		if (itAnchor != rVisible.end() && itClick != rVisible.end())
		{
			const int nLo = static_cast<int>(
				std::min(itAnchor - rVisible.begin(), itClick - rVisible.begin()));
			const int nHi = static_cast<int>(
				std::max(itAnchor - rVisible.begin(), itClick - rVisible.begin()));
			std::vector<ImageViewer*> range;
			range.reserve(static_cast<size_t>(nHi - nLo + 1));
			for (int i = nLo; i <= nHi; ++i)
			{
				ImageViewer* const pCandidate = rVisible[static_cast<size_t>(i)];
				if (NULL != pCandidate && IsImageViewerSelectable(pCandidate))
				{
					range.push_back(pCandidate);
				}
			}
			SetSelection(range);
			m_pAnchorViewer = pViewer;
			return;
		}
	}

	if (bCtrl)
	{
		ToggleViewerInSelection(pViewer);
		m_pAnchorViewer = pViewer;
		return;
	}

	m_pAnchorViewer = pViewer;
	SetSelectedImageViewer(pViewer);
}

CatalogViewController* FilesPanel::GetCatalogController() const
{
	/* Interim ownership: parent CatalogView owns the decision-making
	   controller until FilesPanel becomes a TypedView with its own. */
	CatalogView* const pCatalog = dynamic_cast<CatalogView*>(GetParent());
	CatalogViewController* pController = NULL;
	if (NULL != pCatalog)
	{
		pController = pCatalog->GetController();
	}
	return pController;
}

void FilesPanel::NotifySelectionChanged()
{
	CatalogViewController* const pController = GetCatalogController();
	if (NULL != pController)
	{
		pController->HandleFileSelectionChanged(GetSelectedFiles());
	}
}

void FilesPanel::OnThumbnailDoubleClick(wxMouseEvent& rEvent)
{
	ImageViewer* const pViewer = wxDynamicCast(rEvent.GetEventObject(), ImageViewer);
	if (NULL == pViewer)
	{
		rEvent.Skip();
		return;
	}
	SetSelectedImageViewer(pViewer);
	PFile pFile = pViewer->GetFile();
	CatalogViewController* const pController = GetCatalogController();
	if (NULL != pFile && NULL != pController)
	{
		/* Defer navigation until after the double-click mouse sequence
		   finishes. Otherwise the file-details view can appear under the
		   cursor and the trailing LEFT_UP activates a tag chip at the same
		   screen position, skipping straight to tag details. */
		pViewer->CallAfter([pController, pFile]() {
			pController->HandleFileActivated(pFile);
		});
	}
	rEvent.StopPropagation();
}

void FilesPanel::OnThumbnailContextMenu(wxContextMenuEvent& rEvent)
{
	ImageViewer* const pViewer = wxDynamicCast(rEvent.GetEventObject(), ImageViewer);
	if (NULL == pViewer)
	{
		rEvent.Skip();
		return;
	}
	ShowThumbnailContextMenu(pViewer, pViewer->ScreenToClient(rEvent.GetPosition()));
}

void FilesPanel::OnThumbnailRightClick(wxMouseEvent& rEvent)
{
	ImageViewer* const pViewer = wxDynamicCast(rEvent.GetEventObject(), ImageViewer);
	if (NULL == pViewer)
	{
		rEvent.Skip();
		return;
	}
	ShowThumbnailContextMenu(pViewer, rEvent.GetPosition());
}

void FilesPanel::ShowThumbnailContextMenu(ImageViewer* pViewer, const wxPoint& ptViewerClient)
{
	if (NULL == pViewer)
	{
		return;
	}

	SetSelectedImageViewer(pViewer);
	PFile pFile = pViewer->GetFile();
	CatalogViewController* const pController = GetCatalogController();
	if (NULL == pFile || NULL == pController)
	{
		return;
	}

	wxMenu menu;
	menu.Append(GUI_ID_CONTEXT_INTERROGATE, GetString(STRING_ID::STR_CONTEXT_INTERROGATE));
	menu.Enable(GUI_ID_CONTEXT_INTERROGATE, pController->CanInterrogate(pFile));

	/* GetPopupMenuSelectionFromUser expects coords relative to the popup window. */
	const int nChoice = pViewer->GetPopupMenuSelectionFromUser(menu, ptViewerClient);
	if (GUI_ID_CONTEXT_INTERROGATE == nChoice)
	{
		pController->HandleInterrogateRequested(pFile);
	}
}

bool FilesPanel::IsImageViewerSelectable(ImageViewer* pViewer) const
{
	bool bSelectable = false;
	if (pViewer != NULL && m_pThumbArea != NULL)
	{
		/* Selection is restricted to the filtered, currently-visible page so
		   thumbnails hidden by the search filter cannot become selected. */
		const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
		const auto it = std::find(rVisible.begin(), rVisible.end(), pViewer);
		if (it != rVisible.end())
		{
			const unsigned nIdx = static_cast<unsigned>(it - rVisible.begin());
			const unsigned nNumImages = static_cast<unsigned>(rVisible.size());
			if (nNumImages > 0)
			{
				const unsigned nNumImagesPerPage = GetThumbnailGridPageCapacity();
				unsigned nPage = m_nCurrentPage;
				if (nPage > ((nNumImages + nNumImagesPerPage - 1) / nNumImagesPerPage))
				{
					nPage = 0;
				}
				const unsigned pageStart = nPage * nNumImagesPerPage;
				if (pageStart < nNumImages)
				{
					const unsigned nOnThisPage =
						std::min(nNumImagesPerPage, nNumImages - pageStart);
					bSelectable = (nIdx >= pageStart && nIdx < pageStart + nOnThisPage);
				}
			}
		}
	}
	return bSelectable;
}

void FilesPanel::SetSelectedImageViewer(ImageViewer* pViewer)
{
	if (NULL == pViewer)
	{
		if (!m_selectedViewers.empty())
		{
			ClearSelection();
			NotifySelectionChanged();
		}
		return;
	}
	if (!IsImageViewerSelectable(pViewer))
	{
		return;
	}
	if (m_selectedViewers.size() == 1u && m_selectedViewers[0] == pViewer)
	{
		return;
	}
	SetSelection(std::vector<ImageViewer*>(1, pViewer));
}

bool FilesPanel::SelectFile(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}
	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	for (size_t i = 0; i < rVisible.size(); ++i)
	{
		if (NULL != rVisible[i] && rVisible[i]->GetFile() == pFile)
		{
			SetSelectedImageViewer(rVisible[i]);
			return !m_selectedViewers.empty() && m_selectedViewers[0] == rVisible[i];
		}
	}
	return false;
}

void FilesPanel::OnDeselectClick(wxMouseEvent& rEvent)
{
	if (!m_selectedViewers.empty())
	{
		ClearSelection();
		NotifySelectionChanged();
	}
	/* Park focus on the thumb area so a subsequent arrow-key press still
	   reaches our nav handler (otherwise focus would stay on the now-
	   deselected ImageViewer or move to whatever child happened to be
	   under the click). */
	if (m_pThumbArea != NULL)
	{
		m_pThumbArea->SetFocus();
	}
	rEvent.Skip();
}

bool FilesPanel::HandleThumbnailNavKey(wxKeyEvent& rEvent)
{
	const int nCode = rEvent.GetKeyCode();
	if (nCode != WXK_LEFT  && nCode != WXK_RIGHT
	 && nCode != WXK_UP    && nCode != WXK_DOWN)
	{
		return false;
	}

	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	const int nTotal = static_cast<int>(rVisible.size());
	if (nTotal <= 0)
	{
		return true;
	}

	/* No selection yet - first arrow press picks the first visible image
	   (jumping to page 0 if needed). Useful right after a deselect click. */
	if (m_selectedViewers.empty())
	{
		if (m_nCurrentPage != 0u)
		{
			m_nCurrentPage = 0u;
			Layout();
			LayoutThumbnailGrid();
			Refresh();
		}
		SetSelectedImageViewer(rVisible[0]);
		return true;
	}

	ImageViewer* const pPrimary = GetSelectedImageViewer();
	const auto it = std::find(rVisible.begin(), rVisible.end(), pPrimary);
	if (it == rVisible.end())
	{
		/* Selected image is no longer in the visible set (e.g. filter
		   changed since selection); recover by selecting the first one. */
		SetSelectedImageViewer(rVisible[0]);
		return true;
	}
	const int nCurIdx = static_cast<int>(it - rVisible.begin());

	/* Column count must match LayoutThumbnailGrid so vertical moves land
	   on the thumbnail directly above/below the current one. */
	const int nStride = m_nThumbStridePx;
	int nAvailW = nStride;
	if (NULL != m_pThumbArea)
	{
		const int nW = m_pThumbArea->GetClientSize().GetWidth();
		if (nW >= 1)
		{
			nAvailW = nW;
		}
	}
	const int nCols = std::max(1, nAvailW / nStride);

	int nNewIdx = nCurIdx;
	switch (nCode)
	{
		case WXK_LEFT:  nNewIdx = nCurIdx - 1;     break;
		case WXK_RIGHT: nNewIdx = nCurIdx + 1;     break;
		case WXK_UP:    nNewIdx = nCurIdx - nCols; break;
		case WXK_DOWN:  nNewIdx = nCurIdx + nCols; break;
	}

	if (nNewIdx < 0 || nNewIdx >= nTotal)
	{
		/* Out of range - swallow the key so default focus navigation does
		   not move focus elsewhere. */
		return true;
	}

	/* Auto-paginate: if the target lands on a different page, switch
	   pages first so the new selection ends up visible. We deliberately
	   bypass ApplyThumbnailPageChange here because that helper resets
	   selection to the first thumbnail of the new page on its own. */
	const unsigned nCap = GetThumbnailGridPageCapacity();
	const unsigned nNewPage =
		(nCap > 0u) ? (static_cast<unsigned>(nNewIdx) / nCap) : 0u;
	if (nNewPage != m_nCurrentPage)
	{
		m_nCurrentPage = nNewPage;
		Layout();
		LayoutThumbnailGrid();
		Refresh();
	}

	SetSelectedImageViewer(rVisible[nNewIdx]);
	return true;
}

void FilesPanel::OnNavKey(wxKeyEvent& rEvent)
{
	if (!HandleThumbnailNavKey(rEvent))
	{
		rEvent.Skip();
	}
}

void FilesPanel::RemoveImageViewer(ImageViewer* pView)
{
	if (pView == NULL)
	{
		return;
	}
	const auto it = std::find(m_Images.begin(), m_Images.end(), pView);
	if (it == m_Images.end())
	{
		return;
	}
	if (m_selectedViewers.end() != std::find(m_selectedViewers.begin(), m_selectedViewers.end(), pView))
	{
		m_selectedViewers.erase(
			std::remove(m_selectedViewers.begin(), m_selectedViewers.end(), pView),
			m_selectedViewers.end());
	}
	if (m_pAnchorViewer == pView)
	{
		m_pAnchorViewer = NULL;
	}
	m_Images.erase(it);
	pView->Destroy();
	Layout();
	LayoutThumbnailGrid();
	Refresh();
}

ImageViewer* FilesPanel::CreateThumbnailFor(PFile pFile)
{
	if (NULL == pFile || NULL == m_pThumbArea)
	{
		return NULL;
	}
	ImageViewer* const imageView = new ImageViewer(m_pThumbArea);
	const wxSize cellSize(m_nThumbStridePx, m_nThumbStridePx);
	imageView->SetMinSize(cellSize);
	imageView->SetSize(cellSize);
	imageView->SetFile(pFile);
	CatalogViewController* const pController = GetCatalogController();
	if (NULL != pController)
	{
		imageView->SetThumbnail(pController->LoadThumbnail(pFile));
	}
	imageView->Show(false);
	/* Route arrow-key presses on this thumbnail through FilesPanel's
	   navigation logic. Bind here (instead of in ImageViewer's own ctor)
	   so the navigation code stays inside FilesPanel where it has full
	   access to grid layout, paging, and selection state. */
	imageView->Bind(wxEVT_KEY_DOWN, &FilesPanel::OnNavKey, this);
	imageView->Bind(wxEVT_LEFT_DCLICK, &FilesPanel::OnThumbnailDoubleClick, this);
	imageView->Bind(wxEVT_CONTEXT_MENU, &FilesPanel::OnThumbnailContextMenu, this);
	imageView->Bind(wxEVT_RIGHT_UP, &FilesPanel::OnThumbnailRightClick, this);
	imageView->ApplyTheme();
	m_Images.push_back(imageView);
	return imageView;
}

void FilesPanel::RefreshFromFiles(const std::vector<PFile>& rFiles)
{
	/* Selection is dropped first because the previously-selected File*
	   may have been deleted by the catalog mutation that triggered this
	   refresh (e.g. an Undo of a FileAdded). Reading from a dangling
	   pointer below would be undefined behaviour. */
	m_selectedViewers.clear();
	m_pAnchorViewer = NULL;

	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		if (NULL != m_Images[i])
		{
			m_Images[i]->Destroy();
		}
	}
	m_Images.clear();

	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		if (NULL != rFiles[i])
		{
			CreateThumbnailFor(rFiles[i]);
		}
	}

	m_nCurrentPage = 0u;
	if (NULL != m_pThumbArea)
	{
		m_pThumbArea->Layout();
	}
	Layout();
	LayoutThumbnailGrid();
	Refresh();
	NotifySelectionChanged();
}

bool FilesPanel::AddFile(PFile pFile)
{
	bool bAdded = false;

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL");
	}
	else if (DoesFileExist(pFile))
	{
		LOGDBG("File already on panel - not adding");
	}
	else
	{
		ImageViewer* const imageView = CreateThumbnailFor(pFile);
		if (NULL == imageView)
		{
			return false;
		}
		m_pThumbArea->Layout();
		Layout();
		{
			const unsigned cap = GetThumbnailGridPageCapacity();
			if (cap > 0u)
			{
				m_nCurrentPage = static_cast<unsigned>(m_Images.size() - 1u) / cap;
			}
		}
		LayoutThumbnailGrid();
		Refresh();
		Update();

		SetSelectedImageViewer(imageView);

		bAdded = true;
	}

	return bAdded;
}

ImageViewer* FilesPanel::GetSelectedImageViewer() const
{
	if (m_selectedViewers.empty())
	{
		return NULL;
	}
	return m_selectedViewers.back();
}

std::vector<PFile> FilesPanel::GetSelectedFiles() const
{
	std::vector<PFile> files;
	files.reserve(m_selectedViewers.size());
	for (size_t i = 0; i < m_selectedViewers.size(); ++i)
	{
		if (NULL == m_selectedViewers[i])
		{
			continue;
		}
		const PFile pFile = m_selectedViewers[i]->GetFile();
		if (NULL != pFile)
		{
			files.push_back(pFile);
		}
	}
	return files;
}

PFile FilesPanel::GetSelectedFile() const
{
	const std::vector<PFile> files = GetSelectedFiles();
	if (files.empty())
	{
		return NULL;
	}
	return files.front();
}

/* ------------------------------------------------------------------------- */
/* Inline filter search bar wiring for FilesPanel. SearchBarPanel lives in
   SearchWidgets.h, but FilesPanel methods that consume it are defined here
   to keep the header-only widget free of FilesPanel coupling. */
/* ------------------------------------------------------------------------- */
void FilesPanel::BuildInlineSearchBar()
{
	if (NULL != m_pInlineSearchBar || NULL == m_pToolbar)
	{
		return;
	}

	m_pInlineSearchBar = new SearchBarPanel(m_pToolbar);
	m_pInlineSearchBar->Hide();
	m_pToolbar->GetSizer()->Add(m_pInlineSearchBar, 1, wxEXPAND | wxLEFT, UI_PANEL_MARGIN_PX);

	/* Only react to chip-driven commits (Enter / chip-X / ClearAll), not to
	   raw keystrokes - per spec the filter is applied on Enter, not live.
	   The panel does not parse or match the query itself; it forwards the raw
	   committed string to the Catalog controller, which installs a file-filter
	   predicate via SetFileFilter. */
	m_pInlineSearchBar->SetOnQueryCommitted(
		[this](const wxString& sFullQuery)
		{
			CatalogViewController* const pController = GetCatalogController();
			if (NULL != pController)
			{
				pController->HandleFilterQueryChanged(sFullQuery);
			}
		}
	);
}

void FilesPanel::OnFilterIconClicked(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pInlineSearchBar)
	{
		return;
	}

	m_bInlineSearchVisible = !m_bInlineSearchVisible;
	m_pInlineSearchBar->Show(m_bInlineSearchVisible);
	/* Re-flow both the toolbar row and the FilesPanel root sizer because
	   showing the inline bar grows the toolbar's preferred height. */
	m_pToolbar->Layout();
	Layout();

	if (m_bInlineSearchVisible)
	{
		m_pInlineSearchBar->GetSearchCtrl()->SetFocus();
	}
}

/* ------------------------------------------------------------------------- */
/* Thumbnail size-selector row. Three owner-drawn icons (small / medium /
   large) sit between the filter toolbar and the thumbnail grid; clicking one
   rescales every tile. The chosen size is a pure view concern, so it is kept
   entirely within FilesPanel and never routed through the controller/model. */
/* ------------------------------------------------------------------------- */
void FilesPanel::BuildThumbnailSizeBar()
{
	if (NULL != m_pThumbSizeBar)
	{
		return;
	}

	m_pThumbSizeBar = new wxPanel(this, wxID_ANY);
	/* Grid count per icon (3 = densest = smallest tiles, 1 = single = largest). */
	m_pThumbSizeSmall = new ThumbnailSizeButton(
		m_pThumbSizeBar, GUI_ID_FILES_PANEL_THUMB_SIZE_SMALL, 3, wxEmptyString);
	m_pThumbSizeMedium = new ThumbnailSizeButton(
		m_pThumbSizeBar, GUI_ID_FILES_PANEL_THUMB_SIZE_MEDIUM, 2, wxEmptyString);
	m_pThumbSizeLarge = new ThumbnailSizeButton(
		m_pThumbSizeBar, GUI_ID_FILES_PANEL_THUMB_SIZE_LARGE, 1, wxEmptyString);

	wxBoxSizer* const pSizer = new wxBoxSizer(wxHORIZONTAL);
	pSizer->Add(m_pThumbSizeSmall,  0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_LABEL_TIGHT_BOTTOM_PX);
	pSizer->Add(m_pThumbSizeMedium, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_LABEL_TIGHT_BOTTOM_PX);
	pSizer->Add(m_pThumbSizeLarge,  0, wxALIGN_CENTER_VERTICAL, 0);

	/* Media-kind filter chips sit to the right of the size icons; the
	   controller supplies them via SetMediaKindFilterOptions. */
	m_pKindChipSizer = new wxBoxSizer(wxHORIZONTAL);
	pSizer->AddSpacer(UI_FORM_SECTION_GAP_PX);
	pSizer->Add(m_pKindChipSizer, 0, wxALIGN_CENTER_VERTICAL, 0);
	m_pThumbSizeBar->SetSizer(pSizer);

	/* Medium is the historical default, so it starts active. */
	m_pThumbSizeMedium->SetActive(true);
}

void FilesPanel::SetMediaKindFilterOptions(const std::vector<CMediaKindFilterOption>& rOptions)
{
	if (NULL == m_pKindChipSizer || NULL == m_pThumbSizeBar)
	{
		return;
	}

	bool bSameKinds = (rOptions.size() == m_kindChipKinds.size());
	for (size_t i = 0; bSameKinds && i < rOptions.size(); ++i)
	{
		bSameKinds = (rOptions[i].eKind == m_kindChipKinds[i]);
	}

	if (!bSameKinds)
	{
		m_pKindChipSizer->Clear(true);
		m_kindChips.clear();
		m_kindChipKinds.clear();
		for (size_t i = 0; i < rOptions.size(); ++i)
		{
			const EMediaKind eKind = rOptions[i].eKind;
			ToggleChipButton* const pChip = new ToggleChipButton(m_pThumbSizeBar, wxID_ANY);
			pChip->Bind(wxEVT_BUTTON, [this, eKind](wxCommandEvent& /*rEvent*/) {
				CatalogViewController* const pController = GetCatalogController();
				if (NULL != pController)
				{
					pController->HandleMediaKindFilterToggled(eKind);
				}
			});
			m_pKindChipSizer->Add(
				pChip,
				0,
				wxALIGN_CENTER_VERTICAL | wxRIGHT,
				UI_TOGGLE_CHIP_GAP_PX);
			m_kindChips.push_back(pChip);
			m_kindChipKinds.push_back(eKind);
		}
	}

	for (size_t i = 0; i < rOptions.size() && i < m_kindChips.size(); ++i)
	{
		ToggleChipButton* const pChip = m_kindChips[i];
		pChip->SetChipLabel(rOptions[i].sLabel);
		pChip->SetChipIcon(rOptions[i].Icon);
		pChip->SetToolTip(rOptions[i].sTooltip);
		pChip->SetActive(rOptions[i].bActive);
	}

	m_pThumbSizeBar->Layout();
	Layout();
}

void FilesPanel::UpdateLabels()
{
	if (NULL != m_pText)
	{
		m_pText->SetLabel(GetString(STRING_ID::STR_FILES_PANEL_TITLE));
	}
	if (NULL != m_pPrevPageBtn)
	{
		m_pPrevPageBtn->SetLabel(GetString(STRING_ID::STR_FILES_PANEL_PREV));
	}
	if (NULL != m_pNextPageBtn)
	{
		m_pNextPageBtn->SetLabel(GetString(STRING_ID::STR_FILES_PANEL_NEXT));
	}
	if (NULL != m_pFilterIcon)
	{
		m_pFilterIcon->SetToolTip(GetString(STRING_ID::STR_FILTER_ICON_TOOLTIP));
	}
	if (NULL != m_pThumbSizeSmall)
	{
		m_pThumbSizeSmall->SetToolTip(
			GetString(STRING_ID::STR_THUMB_SIZE_SMALL_TOOLTIP));
	}
	if (NULL != m_pThumbSizeMedium)
	{
		m_pThumbSizeMedium->SetToolTip(
			GetString(STRING_ID::STR_THUMB_SIZE_MEDIUM_TOOLTIP));
	}
	if (NULL != m_pThumbSizeLarge)
	{
		m_pThumbSizeLarge->SetToolTip(
			GetString(STRING_ID::STR_THUMB_SIZE_LARGE_TOOLTIP));
	}
	if (NULL != m_pInlineSearchBar)
	{
		m_pInlineSearchBar->UpdateLabels();
	}
	UpdateFilesPanelPageNavControls();
}

void FilesPanel::ApplyThumbnailStride(int nStridePx)
{
	if (nStridePx < 1 || nStridePx == m_nThumbStridePx)
	{
		return;
	}
	m_nThumbStridePx = nStridePx;

	/* Keep min sizes in sync so hidden tiles (and best-size queries) reflect
	   the new cell; visible tiles get their final size in LayoutThumbnailGrid. */
	const wxSize cellSize(m_nThumbStridePx, m_nThumbStridePx);
	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		if (NULL != m_Images[i])
		{
			m_Images[i]->SetMinSize(cellSize);
		}
	}

	/* Changing tile size changes how many fit per page, so keep the current
	   selection visible by snapping back to its page (or page 0). */
	ImageViewer* const pSelected = GetSelectedImageViewer();
	m_nCurrentPage = 0u;
	if (NULL != m_pThumbArea)
	{
		m_pThumbArea->Layout();
	}
	Layout();
	LayoutThumbnailGrid();
	if (NULL != pSelected)
	{
		const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
		const auto it = std::find(rVisible.begin(), rVisible.end(), pSelected);
		if (it != rVisible.end())
		{
			const unsigned nIdx = static_cast<unsigned>(it - rVisible.begin());
			const unsigned nCap = GetThumbnailGridPageCapacity();
			if (nCap > 0u)
			{
				m_nCurrentPage = nIdx / nCap;
				LayoutThumbnailGrid();
			}
		}
	}
	Refresh();
	Update();
}

void FilesPanel::OnThumbnailSizeSmall(wxCommandEvent& /*rEvent*/)
{
	ApplyThumbnailStride(
		FILES_PANEL_THUMB_STRIDE_FROM_LENGTH(FILES_PANEL_THUMB_LENGTH_SMALL_PX));
	if (NULL != m_pThumbSizeSmall)  { m_pThumbSizeSmall->SetActive(true); }
	if (NULL != m_pThumbSizeMedium) { m_pThumbSizeMedium->SetActive(false); }
	if (NULL != m_pThumbSizeLarge)  { m_pThumbSizeLarge->SetActive(false); }
}

void FilesPanel::OnThumbnailSizeMedium(wxCommandEvent& /*rEvent*/)
{
	ApplyThumbnailStride(
		FILES_PANEL_THUMB_STRIDE_FROM_LENGTH(FILES_PANEL_THUMB_LENGTH_MEDIUM_PX));
	if (NULL != m_pThumbSizeSmall)  { m_pThumbSizeSmall->SetActive(false); }
	if (NULL != m_pThumbSizeMedium) { m_pThumbSizeMedium->SetActive(true); }
	if (NULL != m_pThumbSizeLarge)  { m_pThumbSizeLarge->SetActive(false); }
}

void FilesPanel::OnThumbnailSizeLarge(wxCommandEvent& /*rEvent*/)
{
	ApplyThumbnailStride(
		FILES_PANEL_THUMB_STRIDE_FROM_LENGTH(FILES_PANEL_THUMB_LENGTH_LARGE_PX));
	if (NULL != m_pThumbSizeSmall)  { m_pThumbSizeSmall->SetActive(false); }
	if (NULL != m_pThumbSizeMedium) { m_pThumbSizeMedium->SetActive(false); }
	if (NULL != m_pThumbSizeLarge)  { m_pThumbSizeLarge->SetActive(true); }
}

BEGIN_EVENT_TABLE(FilesPanel, wxPanel)
	EVT_PAINT(FilesPanel::PaintEvent)
	EVT_SIZE(FilesPanel::OnSize)
	EVT_BUTTON(GUI_ID_FILES_PANEL_PAGE_PREV, FilesPanel::OnFilesPanelPagePrev)
	EVT_BUTTON(GUI_ID_FILES_PANEL_PAGE_NEXT, FilesPanel::OnFilesPanelPageNext)
	EVT_BUTTON(GUI_ID_FILES_PANEL_FILTER,    FilesPanel::OnFilterIconClicked)
	EVT_BUTTON(GUI_ID_FILES_PANEL_THUMB_SIZE_SMALL,  FilesPanel::OnThumbnailSizeSmall)
	EVT_BUTTON(GUI_ID_FILES_PANEL_THUMB_SIZE_MEDIUM, FilesPanel::OnThumbnailSizeMedium)
	EVT_BUTTON(GUI_ID_FILES_PANEL_THUMB_SIZE_LARGE,  FilesPanel::OnThumbnailSizeLarge)
END_EVENT_TABLE()
