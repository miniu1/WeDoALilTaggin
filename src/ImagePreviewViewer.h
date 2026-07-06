#ifndef IMAGE_PREVIEW_VIEWER_H
#define IMAGE_PREVIEW_VIEWER_H

#include "ImageViewer.h"

#include <functional>

/* ========================================================================= */
/* ========================== ImagePreviewViewer =========================== */
/* ========================================================================= */
/* ImageViewer with a maximize affordance in the top-right corner. Used only
   inside ImagePreviewPanel so catalog thumbnails stay on plain ImageViewer. */
class ImagePreviewViewer : public ImageViewer
{
	DECLARE_DYNAMIC_CLASS(ImagePreviewViewer);

public:
	using MaximizeCallback = std::function<void()>;

	ImagePreviewViewer(wxWindow* pParent);
	ImagePreviewViewer();

	void SetOnMaximize(MaximizeCallback fn);
	bool HitTestMaximize(const wxPoint& ptClient) const;

	void ApplyTheme() override;

private:
	void PaintEvent(wxPaintEvent& event);
	void OnMouseMotion(wxMouseEvent& rEvent);
	void OnMouseLeave(wxMouseEvent& rEvent);
	void OnMouseLeftDown(wxMouseEvent& rEvent);
	void OnMouseLeftUp(wxMouseEvent& rEvent);

	void RefreshMaximizeOverlay();
	void PaintMaximizeOverlayOnly(wxDC& dc, const wxRect& rButtonRect);
	void RenderMaximizeOverlay(wxDC& dc, int nWidth, int nHeight);
	wxRect GetMaximizeButtonRect(int nWidth, int nHeight) const;
	void ReleaseMouseCaptureIfHeld();

	bool              m_bRepaintOverlayOnly;
	bool              m_bMaximizeHovered;
	bool              m_bMaximizePressed;
	MaximizeCallback  m_fnOnMaximize;

	DECLARE_EVENT_TABLE();
};

#endif
