#ifndef CATALOG_VIEW_CONTROLLER_H
#define CATALOG_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "CatalogView.h" /* complete type required for covariant GetView() */

class wxKeyEvent;

class FilesPanel;
class FileInfoPanel;
class ImageViewer;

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
class CatalogViewController : public ViewController
{
public:
	explicit CatalogViewController(CatalogView* pCatalogView);

	/* Resolve the sub-panels and install the selection mediation callback,
	   then sync the info panel to the current selection. */
	void Init() override;

	/* Catalog-specific keyboard handling (Delete + arrow navigation).
	   Invoked from CatalogView::HandleCharHook (frame wxEVT_CHAR_HOOK).
	   Returns true when the key was consumed (caller should not Skip()).
	   No-op unless focus is within the files column and not in a text field. */
	bool HandleCharHook(wxKeyEvent& rEvent);

	/* Covariant override of ViewController::GetView(): returns the concrete
	   view (down-cast of the base's m_pView), so we need no duplicate member.
	   (The sub-panel pointers below are cached children resolved in Init(),
	   not duplicates of the view.) */
	CatalogView* GetView() const override
	{
		return static_cast<CatalogView*>(ViewController::GetView());
	}

private:
	/* Routes a FilesPanel selection change to the FileInfoPanel. pSelected
	   is NULL when the selection was cleared. */
	void OnFileSelectionChanged(ImageViewer* pSelected);

	FilesPanel*    m_pFilesPanel;
	FileInfoPanel* m_pFileInfoPanel;
};

#endif
