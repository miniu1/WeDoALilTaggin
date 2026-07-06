#ifndef CATALOG_VIEW_H
#define CATALOG_VIEW_H

#include <wx/wx.h>

#include <functional>
#include <vector>

#include "BaseView.h"
#include "File.h"
#include "ViewManager.h"

class CatalogViewController; /* owned controller; GetController() defined in .cpp */
class FilesPanel;     /* defined in Ui.cpp; used only by pointer here */
class FileInfoPanel;  /* defined in Ui.cpp; used only by pointer here */
class ImageViewer;    /* defined in Ui.cpp; used only by pointer here */
class IModelProvider;

/* ========================================================================= */
/* =============================== CatalogView ============================= */
/* ========================================================================= */
/* The default content area: a row of [FilesPanel | rainbow divider |
   FileInfoPanel]. Extracted from TagginFrame so the frame only owns
   frame-level chrome (menus, status bar, top search bar, view switching).
   Builds its sub-panels and hands them to a CatalogViewController, which
   mediates selection notifications between the FilesPanel and the
   FileInfoPanel (see ViewController). */
class CatalogView : public TypedView<CatalogViewController>
{
public:
	using Base = TypedView<CatalogViewController>;

	// TODO: ideally views don't signal or notify other views or the frame directly, the view controller should be involved in this.
	/** Fired by the controller whenever the selected file set changes. Empty
	    when the selection is cleared. The embedder (e.g. TagginFrame) uses
	    this for chrome that lives outside the view, like the status bar. */
	using OnFileSelectedCb = std::function<void(const std::vector<PFile>&)>;

	explicit CatalogView(wxWindow* pParent);

	FilesPanel*    GetFilesPanel()    const { return m_pFilesPanel; }
	FileInfoPanel* GetFileInfoPanel() const { return m_pFileInfoPanel; }

	/** Same as a successful File -> Add File for one path: creates the File,
	    registers it with TagManager, and adds a thumbnail. */
	void AddFileFromPath(const wxString& sPath);

	/** Rebuild the thumbnail grid from the catalog (after Undo / Redo). */
	void RefreshThumbnails();

	/** Refresh tags/attributes/entities for the current file selection. */
	void RefreshSelectedFileInfo();

	/** Select the thumbnail backing pFile when it is on the visible page. */
	bool SelectFile(PFile pFile);

	/** Highlight a thumbnail (e.g. from the application-wide click handler). */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	/** Multi-select click routing (Ctrl toggles, Shift ranges). */
	void HandleThumbnailClick(ImageViewer* pViewer, bool bCtrl, bool bShift);

	/** Push a file's tag/attribute/entity info into the side info panel. */
	void SetTagInfoBasedOnFile(File* pFile);

	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/** Thin forward to CatalogViewController::HandleCharHook. The frame's
	    wxEVT_CHAR_HOOK calls this; the controller owns the actual input logic. */
	bool HandleCharHook(wxKeyEvent& rEvent);

	/** Register the embedder's selection-changed handler (see OnFileSelectedCb). */
	void SetOnFileSelected(OnFileSelectedCb fn) { m_fnOnFileSelected = std::move(fn); }

	/** Invoke the registered selection-changed handler (no-op if none set).
	    Called by CatalogViewController when the catalog selection changes. */
	void NotifyFileSelected(const std::vector<PFile>& rFiles);

	void UpdateLabels() override;

protected:
	/* Lays out ctor-created sub-panels; FinishInit threads provider into
	   children then defers to BaseView::FinishInit for theme + controller. */
	void BuildWidgets() override;
	void FinishInit(IModelProvider* pModels) override;

	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	FilesPanel*      m_pFilesPanel;
	FileInfoPanel*   m_pFileInfoPanel;
	OnFileSelectedCb m_fnOnFileSelected;
};

#endif
