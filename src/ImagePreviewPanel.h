#ifndef IMAGE_PREVIEW_PANEL_H
#define IMAGE_PREVIEW_PANEL_H

#include "File.h"

#include <wx/wx.h>

#include <functional>

class ImageViewer;

/* ========================================================================= */
/* =========================== ImagePreviewPanel =========================== */
/* ========================================================================= */
/* ImageViewer with a maximize icon overlaid at the top-right corner. Used
   wherever an inline image preview can be expanded to ImagePreviewDialog
   (file details view, tag suggestion dialog, etc.). */
class ImagePreviewPanel : public wxPanel
{
public:
	using ActionCallback = std::function<void()>;

	ImagePreviewPanel(wxWindow* pParent);

	void SetFile(PFile pFile);
	PFile GetFile() const { return m_pFile; }

	ImageViewer* GetImageViewer() const { return m_pImageViewer; }

	void SetOnMaximize(ActionCallback fn);

private:
	void SyncViewerLayout();
	void OnShow(wxShowEvent& rEvent);

	ImageViewer*   m_pImageViewer;
	PFile          m_pFile;
	ActionCallback m_fnOnMaximize;

	DECLARE_EVENT_TABLE();
};

#endif
