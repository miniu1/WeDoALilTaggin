#ifndef CATALOG_VIEW_H
#define CATALOG_VIEW_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

class FilesPanel;     /* defined in Ui.cpp; used only by pointer here */
class FileInfoPanel;  /* defined in Ui.cpp; used only by pointer here */
class ImageViewer;    /* defined in Ui.cpp; used only by pointer here */

/* ========================================================================= */
/* =============================== CatalogView ============================= */
/* ========================================================================= */
/* The default content area: a row of [FilesPanel | rainbow divider |
   FileInfoPanel]. Extracted from TagginFrame so the frame only owns
   frame-level chrome (menus, status bar, top search bar, view switching).
   Builds its sub-panels and hands them to a CatalogViewController, which
   mediates selection notifications between the FilesPanel and the
   FileInfoPanel (see ViewController). */
class CatalogView : public BaseView
{
public:
	explicit CatalogView(wxWindow* pParent);

	FilesPanel*    GetFilesPanel()    const { return m_pFilesPanel; }
	FileInfoPanel* GetFileInfoPanel() const { return m_pFileInfoPanel; }

	/** Same as a successful File -> Add File for one path: creates the File,
	    registers it with TagManager, and adds a thumbnail. */
	void AddFileFromPath(const wxString& sPath);

	/** Rebuild the thumbnail grid from the catalog (after Undo / Redo). */
	void RefreshThumbnails();

	/** Select the thumbnail backing pFile when it is on the visible page. */
	bool SelectFile(PFile pFile);

	/** Highlight a thumbnail (e.g. from the application-wide click handler). */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	/** Push a file's tag/attribute/entity info into the side info panel. */
	void SetTagInfoBasedOnFile(File* pFile);

	/** Thin forward to CatalogViewController::HandleCharHook. The frame's
	    wxEVT_CHAR_HOOK calls this; the controller owns the actual input logic. */
	bool HandleCharHook(wxKeyEvent& rEvent);

private:
	FilesPanel*    m_pFilesPanel;
	FileInfoPanel* m_pFileInfoPanel;
};

#endif
