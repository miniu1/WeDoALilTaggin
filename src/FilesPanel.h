#ifndef FILES_PANEL_H
#define FILES_PANEL_H

#include <wx/wx.h>

#include <functional>
#include <vector>

#include "BaseView.h"
#include "File.h"
#include "SearchFilter.h"

/* Method bodies live in Ui.cpp; only the declaration is exposed here so other
   translation units (e.g. CatalogView.cpp) can compose this panel. */
class ImageViewer;       /* defined in Ui.cpp; used only by pointer */
class FilterIconButton;  /* defined in Ui.cpp; used only by pointer */
class SearchBarPanel;    /* defined in SearchWidgets.h; used only by pointer */

/* ========================================================================= */
/* ================================ FilesPanel ============================= */
/* ========================================================================= */
class FilesPanel : public BaseView
{
public:
	FilesPanel(wxWindow* parent);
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

	/** Rebuilds the thumbnail grid from TagManager::files(). Used after
	    Undo / Redo and any other catalog mutation that bypasses AddFile.
	    Selection is dropped (the previously-selected File may have been
	    deleted), and observers are notified so the file info panel
	    reflects "no selection". */
	void RefreshThumbnailsFromCatalog();

	/** At most one image viewer in this panel is selected; used for the highlight border. */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	ImageViewer* GetSelectedImageViewer() const { return m_pSelectedImageViewer; }

	/** Select the thumbnail backing pFile, if it is currently on the
	    visible (filtered + paginated) page. No-op when pFile is NULL or
	    not in m_Images. Returns true when a selection was made. */
	bool SelectFile(PFile pFile);

	/** Replace the current search filter. Pass an empty filter (default-constructed)
	    to clear any active criteria. Triggers a re-layout so the grid reflects
	    the new visible subset. */
	void SetSearchFilter(const SearchFilter& rFilter);
	const SearchFilter& GetSearchFilter() const       { return m_SearchFilter; }

	/** Mediation hook fired whenever the selected thumbnail changes (the
	    argument is NULL when the selection is cleared). The owning view's
	    controller installs this to route selection to sibling panels (e.g.
	    FileInfoPanel); the FilesPanel itself stays unaware of them. */
	typedef std::function<void(ImageViewer*)> SelectionChangedCb;
	void SetOnSelectionChanged(const SelectionChangedCb& cb) { m_onSelectionChanged = cb; }

	/** Mediation hook fired when the user double-clicks a thumbnail to open
	    its detail view. The owning view's controller installs this to route
	    navigation (e.g. FileViewerView); the FilesPanel itself stays unaware
	    of ViewManager. */
	typedef std::function<void(PFile)> FileActivatedCb;
	void SetOnFileActivated(const FileActivatedCb& cb) { m_onFileActivated = cb; }

	/** Confirmation + DB unlink + TagManager/UI update. Uses dialogParent for the modal dialog. */
	bool RequestDeleteSelectedFile(wxWindow* dialogParent);

private:
	/** Builds an ImageViewer for pFile, registers it with m_Images, and
	    binds key navigation. Does NOT select, page-flip, layout, save to
	    DB, or touch history - callers handle whichever of those they need. */
	ImageViewer* CreateThumbnailFor(PFile pFile);
	void RemoveImageViewer(ImageViewer* pView);
	void LayoutThumbnailGrid();
	void NotifySelectionChanged();
	void ApplyThumbnailPageChange();
	void UpdateFilesPanelPageNavControls();
	/* Lazy-builds m_pInlineSearchBar inside the toolbar. Defined out-of-line
	   below SearchBarPanel so the constructor here can stay header-clean. */
	void BuildInlineSearchBar();
	/** wxEVT_KEY_DOWN entry point; delegates to HandleThumbnailNavKey. */
	void OnNavKey(wxKeyEvent& rEvent);
	/** wxEVT_LEFT_DCLICK on a thumbnail; selects it and fires m_onFileActivated. */
	void OnThumbnailDoubleClick(wxMouseEvent& rEvent);
	/** Thumbnail count that fits in the thumb area at its current size (at least 1). */
	unsigned GetThumbnailGridPageCapacity() const;
	/** @return true if pViewer is one of our thumbnails and falls on the current grid page. */
	bool IsImageViewerSelectable(ImageViewer* pViewer) const;
	/** Subset of m_Images that match m_SearchFilter (in their original order). */
	std::vector<ImageViewer*> GetVisibleImageViewers() const;

	wxStaticText*     m_pText;
	wxPanel*          m_pToolbar;
	FilterIconButton* m_pFilterIcon;
	SearchBarPanel*   m_pInlineSearchBar;
	bool              m_bInlineSearchVisible;
	wxButton*         m_pPrevPageBtn;
	wxStaticText*     m_pPageCounter;
	wxButton*         m_pNextPageBtn;
	wxPanel*          m_pThumbArea;
	std::vector<ImageViewer*> m_Images;
	SelectionChangedCb        m_onSelectionChanged;
	FileActivatedCb           m_onFileActivated;
	wxBoxSizer*   m_pRootSizer;
	ImageViewer*  m_pSelectedImageViewer;
	SearchFilter  m_SearchFilter;

	unsigned int m_nCurrentPage;

	DECLARE_EVENT_TABLE();
};

#endif
