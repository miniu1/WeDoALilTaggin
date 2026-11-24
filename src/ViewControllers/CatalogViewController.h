#ifndef CATALOG_VIEW_CONTROLLER_H
#define CATALOG_VIEW_CONTROLLER_H

#include "ViewController.h"

#include "File.h"
#include "Models/Thumbnail.h"

#include <functional>
#include <set>
#include <vector>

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
   which forwards here.

   FilesPanel has no typed controller yet; it resolves this controller via its
   parent CatalogView at event time (interim until FilesPanel owns one). */
/* ========================================================================= */
class CatalogViewController : public TypedController<CatalogView>
{
public:
	using Base = TypedController<CatalogView>;

	explicit CatalogViewController(CatalogView* pCatalogView, IModelProvider* pModels);

	/* Resolve the sub-panels, subscribe to catalog model changes, then sync
	   the info panel to the current selection. */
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

	/* Called by FilesPanel event sites (parent CatalogView mediation). */
	void HandleFileSelectionChanged(const std::vector<PFile>& rFiles);
	void HandleFileActivated(PFile pFile);
	void HandleInterrogateRequested(PFile pFile);
	void HandleFilterQueryChanged(const wxString& sQuery);
	/* Toggle one media-kind chip. No active kinds means every kind shows;
	   otherwise only files of an active kind pass (combined with the query). */
	void HandleMediaKindFilterToggled(EMediaKind eKind);

	/* True when an AI model supports pFile (Interrogate menu state). */
	bool CanInterrogate(PFile pFile) const;

	/* Thumbnail (image / cover art / placeholder kind) for a catalog tile. */
	CThumbnail LoadThumbnail(PFile pFile) const;

protected:
	void OnLanguageChanged() override;

private:
	/* Confirmation dialog + model removal for the selected file. */
	bool RequestDeleteSelectedFile(wxWindow* dialogParent);

	/* Push chip labels / active state (one chip per media kind plus "Other"). */
	void PushMediaKindFilterOptions();
	/* Combine the query predicate and the active media kinds into the single
	   predicate FilesPanel applies. */
	void RebuildFileFilter();

	FilesPanel*      m_pFilesPanel;
	FileInfoPanel* m_pFileInfoPanel;

	std::function<bool(PFile)> m_fnQueryFilter;
	std::set<EMediaKind>       m_activeMediaKinds;
};

#endif
