#ifndef IMAGE_PREVIEW_DIALOG_H
#define IMAGE_PREVIEW_DIALOG_H

#include "File.h"
#include "ThemedDialog.h"

#include <wx/wx.h>

class ImageViewer;

/* ========================================================================= */
/* ========================== ImagePreviewDialog =========================== */
/* ========================================================================= */
/* Modal overlay showing a single file image, sized within its parent view
   with padding and centered scaling (reuses ImageViewer). */
class ImagePreviewDialog : public ThemedDialog
{
public:
	ImagePreviewDialog(wxWindow* pParent, PFile pFile);

private:
	void OnCharHook(wxKeyEvent& rEvent);
	void OnDismiss(wxMouseEvent& rEvent);

	ImageViewer* m_pImageViewer;
};

#endif
