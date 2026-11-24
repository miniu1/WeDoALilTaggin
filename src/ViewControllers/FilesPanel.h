#ifndef FILES_PANEL_H
#define FILES_PANEL_H

#include <wx/wx.h>

#include <functional>
#include <vector>

#include "BaseView.h"
#include "File.h"

/* Method bodies live in Ui.cpp; only the declaration is exposed here so other
   translation units (e.g. CatalogView.cpp) can compose this panel. */
class ImageViewer;          /* defined in Ui.cpp; used only by pointer */
class FilterIconButton;     /* defined in Ui.cpp; used only by pointer */
class ThumbnailSizeButton;  /* defined in ThumbnailSizeButton.h; used only by pointer */
class SearchBarPanel;       /* defined in SearchWidgets.h; used only by pointer */
class ToggleChipButton;     /* defined in ToggleChipButton.h; used only by pointer */
class CatalogViewController;

/* One media-kind filter chip as the controller wants it shown. Icon is
   optional (wxNullBitmap = label only). */
struct CMediaKindFilterOption
{
	EMediaKind eKind;
	wxString   sLabel;
	wxString   sTooltip;
	wxBitmap   Icon;
	bool       bActive;

	CMediaKindFilterOption()
		: eKind(EMediaKind::Unknown),
		  bActive(false)
	{
	}
};

/* ========================================================================= */
/* ================================ FilesPanel ============================= */
/* ========================================================================= */
/* The model provider is supplied through FinishInit (see BaseView), not the
   constructor; FilesPanel itself needs no model access and simply relies on
   the base controller. */
class FilesPanel : public BaseView
{
public:
	explicit FilesPanel(wxWindow* parent);
	FilesPanel();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);

	void OnMouse(wxMouseEvent& rEvent);
	void OnClick(wxMouseEvent& rEvent);
	void OnEnter(wxMouseEvent& rEvent);
	void OnFilesPanelPagePrev(wxCommandEvent& rEvent);
	void OnFilesPanelPageNext(wxCommandEvent& rEvent);
	void OnFilterIconClicked(wxCommandEvent& rEvent);
	/** Click on one of the three thumbnail-size icons; resizes every tile to
	    the chosen size, updates which icon reads as active, and re-flows the
	    grid (keeping at least the first thumbnail of the page in view). */
	void OnThumbnailSizeSmall(wxCommandEvent& rEvent);
	void OnThumbnailSizeMedium(wxCommandEvent& rEvent);
	void OnThumbnailSizeLarge(wxCommandEvent& rEvent);
	/** Click on FilesPanel/thumb-area background (i.e. anywhere in the
	    files area that is NOT an ImageViewer) clears the selection and
	    notifies observers so the file info panel reflects "no selection". */
	void OnDeselectClick(wxMouseEvent& rEvent);
	/** Arrow-key navigation across the visible (filtered) image grid.
	    Auto-paginates when the target lands on another page.
	    @return true when the key was an arrow key (caller should swallow the
	            event so default focus traversal does not run). */
	bool HandleThumbnailNavKey(wxKeyEvent& rEvent);

	/** @return true if the file was added as a new thumbnail. */
	bool AddFile(PFile pFile);
	bool DoesFileExist(const File* pFile);

	/** Rebuilds the thumbnail grid from the supplied file list. Used when the
	    catalog changes (model refresh, Undo / Redo). Selection is dropped
	    (the previously-selected File may have been deleted), and observers
	    are notified so the file info panel reflects "no selection". */
	void RefreshFromFiles(const std::vector<PFile>& rFiles);

	/** Replace the selection with a single thumbnail (or clear when NULL). */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	/** Click on a thumbnail with modifier keys (Ctrl toggles, Shift ranges). */
	void HandleThumbnailClick(ImageViewer* pViewer, bool bCtrl, bool bShift);

	/** Primary/focus thumbnail, or NULL when nothing is selected. */
	ImageViewer* GetSelectedImageViewer() const;

	/** All currently selected files (empty when nothing is selected). */
	std::vector<PFile> GetSelectedFiles() const;

	/** First selected file, or NULL when nothing is selected. */
	PFile GetSelectedFile() const;

	/** Select the thumbnail backing pFile, if it is currently on the
	    visible (filtered + paginated) page. No-op when pFile is NULL or
	    not in m_Images. Returns true when a selection was made. */
	bool SelectFile(PFile pFile);

	/** Replace the predicate that decides which files are visible. An empty
	    predicate (default-constructed) clears filtering so every file shows.
	    The panel only applies this predicate while laying out its grid; it
	    never decides what "matches" means - the controller builds the
	    predicate (parsing a query, consulting SearchEngine, ...). Triggers a
	    re-layout so the grid reflects the new visible subset. */
	typedef std::function<bool(PFile)> FileFilterPredicate;
	void SetFileFilter(const FileFilterPredicate& pred);

	/** Show one toggle chip per option (in order) in the size-selector row.
	    Chips are rebuilt when the set of kinds changes, otherwise their
	    label / tooltip / icon / active state are updated in place. Clicks are
	    forwarded to CatalogViewController::HandleMediaKindFilterToggled. */
	void SetMediaKindFilterOptions(const std::vector<CMediaKindFilterOption>& rOptions);

	void UpdateLabels() override;

	void BuildWidgets() override;

private:
	/** Builds an ImageViewer for pFile, registers it with m_Images, and
	    binds key navigation. Does NOT select, page-flip, layout, save to
	    DB, or touch history - callers handle whichever of those they need. */
	ImageViewer* CreateThumbnailFor(PFile pFile);
	void RemoveImageViewer(ImageViewer* pView);
	void LayoutThumbnailGrid();
	void NotifySelectionChanged();
	void ClearSelection();
	void SetSelection(const std::vector<ImageViewer*>& rViewers);
	void ToggleViewerInSelection(ImageViewer* pViewer);
	void SyncSelectionVisuals();
	void ApplyThumbnailPageChange();
	void UpdateFilesPanelPageNavControls();
	/* Lazy-builds m_pInlineSearchBar inside the toolbar. Defined out-of-line
	   below SearchBarPanel so the constructor here can stay header-clean. */
	void BuildInlineSearchBar();
	/** Builds the size-selector row (three icons) that sits between the
	    filter toolbar and the thumbnail grid. */
	void BuildThumbnailSizeBar();
	/** Applies a new tile stride: stores it, updates the active icon, and
	    re-lays-out the grid so the change is visible immediately. */
	void ApplyThumbnailStride(int nStridePx);
	/* Interim: FilesPanel is not a TypedView; resolve the parent Catalog
	   controller for decision-making until FilesPanel owns its own. */
	CatalogViewController* GetCatalogController() const;

	/** wxEVT_KEY_DOWN entry point; delegates to HandleThumbnailNavKey. */
	void OnNavKey(wxKeyEvent& rEvent);
	/** wxEVT_LEFT_DCLICK on a thumbnail; selects it and asks Catalog to open details. */
	void OnThumbnailDoubleClick(wxMouseEvent& rEvent);
	/** wxEVT_CONTEXT_MENU on a thumbnail; selects it and offers Interrogate. */
	void OnThumbnailContextMenu(wxContextMenuEvent& rEvent);
	/** wxEVT_RIGHT_UP on a thumbnail; same as context menu (MSW fallback). */
	void OnThumbnailRightClick(wxMouseEvent& rEvent);
	void ShowThumbnailContextMenu(ImageViewer* pViewer, const wxPoint& ptViewerClient);
	/** Thumbnail count that fits in the thumb area at its current size (at least 1). */
	unsigned GetThumbnailGridPageCapacity() const;
	/** @return true if pViewer is one of our thumbnails and falls on the current grid page. */
	bool IsImageViewerSelectable(ImageViewer* pViewer) const;
	/** Subset of m_Images that pass m_fileFilter (in their original order). */
	std::vector<ImageViewer*> GetVisibleImageViewers() const;

	wxStaticText*     m_pText;
	wxPanel*          m_pToolbar;
	FilterIconButton* m_pFilterIcon;
	SearchBarPanel*   m_pInlineSearchBar;
	bool              m_bInlineSearchVisible;
	wxPanel*             m_pThumbSizeBar;
	ThumbnailSizeButton* m_pThumbSizeSmall;
	ThumbnailSizeButton* m_pThumbSizeMedium;
	ThumbnailSizeButton* m_pThumbSizeLarge;
	wxBoxSizer*                     m_pKindChipSizer;
	std::vector<ToggleChipButton*>  m_kindChips;
	std::vector<EMediaKind>         m_kindChipKinds;
	/** Current outer cell size (image box + margins) used to lay out tiles. */
	int               m_nThumbStridePx;
	wxButton*         m_pPrevPageBtn;
	wxStaticText*     m_pPageCounter;
	wxButton*         m_pNextPageBtn;
	wxPanel*          m_pThumbArea;
	std::vector<ImageViewer*> m_Images;
	wxBoxSizer*   m_pRootSizer;
	std::vector<ImageViewer*> m_selectedViewers;
	ImageViewer*              m_pAnchorViewer;
	FileFilterPredicate       m_fileFilter;

	unsigned int m_nCurrentPage;

	DECLARE_EVENT_TABLE();
};

#endif
