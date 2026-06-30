#ifndef CATALOG_VIEW_CONTROLLER_H
#define CATALOG_VIEW_CONTROLLER_H

#include "ViewController.h"

#include "File.h"

class wxKeyEvent;
class wxString;
class wxWindow;

class CatalogView;
class FilesPanel;
class FileInfoPanel;
class ImageViewer;
class IModelProvider;

/* ========================================================================= */
/* ========================= CatalogViewController ========================= */
/* ========================================================================= */
/* Controller for CatalogView. Owns catalog behaviour: mediating selection
   between FilesPanel and FileInfoPanel, and handling catalog-specific keyboard
   input (Delete, arrow navigation) that arrives via the frame's
   wxEVT_CHAR_HOOK. The view stays a passive widget tree; external callers
   (TagginFrame) reach input handling through CatalogView::HandleCharHook,
   which forwards here. */
/* ========================================================================= */
class CatalogViewController : public TypedController<CatalogView>
{
public:
	using Base = TypedController<CatalogView>;

	explicit CatalogViewController(CatalogView* pCatalogView, IModelProvider* pModels);

	/* Resolve the sub-panels and install the selection mediation callback,
	   then sync the info panel to the current selection. */
	void Init() override;

	/* Rebuild the files panel from the model's current file list. */
	void RefreshFromModel();

	/* Re-read the selected file into the info panel (e.g. after returning
	   from a detail view that edited file metadata). */
	void RefreshInfoPanelForCurrentSelection();

	/* Add a file from disk path via the model, then select it in the panel. */
	PFile AddFile(const wxString& sPath);

	/* Notify the model that the catalog changed externally (e.g. Undo/Redo). */
	void NotifyCatalogChanged() { Models()->Catalog().NotifyChanged(); }

	/* Re-read tags/attributes/entities for the current FilesPanel selection. */
	void RefreshSelectedFileInfo();

	/* Catalog-specific keyboard handling (Delete + arrow navigation).
	   Invoked from CatalogView::HandleCharHook (frame wxEVT_CHAR_HOOK).
	   Returns true when the key was consumed (caller should not Skip()).
	   No-op unless focus is within the files column and not in a text field. */
	bool HandleCharHook(wxKeyEvent& rEvent);

private:
	/* Routes a FilesPanel selection change to the FileInfoPanel. */
	void OnFileSelectionChanged(const std::vector<PFile>& rFiles);

	/* Routes a FilesPanel double-click to FileDetailsView via ViewManager. */
	void OnFileActivated(PFile pFile);

	void OnInterrogateRequested(PFile pFile);

	/* Parses a raw inline-filter query committed in the FilesPanel and
	   installs a matching predicate on it (keeping SearchEngine / SearchFilter
	   parsing and matching out of the view). An empty query clears the
	   filter so every file shows again. */
	void OnFilterQueryChanged(const wxString& sQuery);

	/* Confirmation dialog + model removal for the selected file. */
	bool RequestDeleteSelectedFile(wxWindow* dialogParent);

	FilesPanel*      m_pFilesPanel;
	FileInfoPanel* m_pFileInfoPanel;
};

#endif
