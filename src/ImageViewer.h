#ifndef IMAGE_VIEWER_H
#define IMAGE_VIEWER_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"
#include "Models/Thumbnail.h"

/* ========================================================================= */
/* ============================== ImageViewer ============================== */
/* ========================================================================= */
/* A single thumbnail tile that renders one File's image and draws a highlight
   border when selected. Used by the catalog grid and other simple previews.
   Preview-only affordances (maximize overlay) live in ImagePreviewViewer.
   Interactive pan/zoom (wheel zoom, drag pan, double-click fit) is opt-in via
   SetInteractiveView — used by ImagePreviewDialog. */
class ImageViewer : public BaseView
{
	DECLARE_DYNAMIC_CLASS(ImageViewer);

public:
	ImageViewer(wxWindow* parent);
	ImageViewer();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);
	void OnKeyPressed(wxKeyEvent& event);
	void OnClick(wxMouseEvent& rEvent);

	void SetImage(wxString filename, wxBitmapType format);
	/* Show a model-provided thumbnail; when its Image is invalid the tile
	   draws the media kind's placeholder glyph and the file name. */
	void SetThumbnail(const CThumbnail& rThumbnail);
	void ClearImage();
	void SetFile(PFile newFile);
	PFile GetFile();

	void SetSelected(bool bSelected);
	bool IsSelected() const { return m_bSelected; }

	/* Enable mouse-wheel zoom, drag pan, and double-click fit/reset. */
	void SetInteractiveView(bool bEnabled);
	bool IsInteractiveView() const { return m_bInteractiveView; }
	void ResetViewTransform();
	/* True when the last completed left-button gesture moved enough to count
	   as a pan (so parents can avoid treating it as a dismiss click). */
	bool DidPanDrag() const { return m_bDidPanDrag; }
	bool IsViewTransformed() const;

protected:
	void InvalidateScaledBitmap();
	void EnsureScaledBitmap(int nWidth, int nHeight);
	void EnsureSourceBitmap();
	void RenderPlaceholder(wxDC& dc, int nWidth, int nHeight);
	void RenderKindBadge(wxDC& dc, int nWidth, int nHeight);
	void RenderSelection(wxDC& dc, int nWidth, int nHeight);
	void RenderInteractiveImage(wxDC& dc, int nWidth, int nHeight);
	void ClampCurrentPan(int nWidth, int nHeight);
	void ApplyZoomAtPoint(double dNewZoom, int nFocusX, int nFocusY);

	void OnMouseWheel(wxMouseEvent& rEvent);
	void OnInteractiveLeftDown(wxMouseEvent& rEvent);
	void OnInteractiveLeftUp(wxMouseEvent& rEvent);
	void OnInteractiveMotion(wxMouseEvent& rEvent);
	void OnInteractiveLeftDClick(wxMouseEvent& rEvent);
	void OnInteractiveCaptureLost(wxMouseCaptureLostEvent& rEvent);
	void ReleaseInteractiveCapture();

	PFile             m_pFile;
	EMediaKind        m_eMediaKind;
	wxImage           m_image;
	wxBitmap          m_bitmapImg;
	wxBitmap          m_sourceBmp;
	int               m_nCachedDrawW;
	int               m_nCachedDrawH;
	int               m_nCachedClientW;
	int               m_nCachedClientH;
	int               m_nImageDrawX;
	int               m_nImageDrawY;
	bool              m_bScaledBitmapValid;
	bool              m_bSelected;
	bool              m_bInteractiveView;
	bool              m_bPanning;
	bool              m_bDidPanDrag;
	double            m_dZoomFactor;
	int               m_nPanX;
	int               m_nPanY;
	wxPoint           m_ptPanLast;

	DECLARE_EVENT_TABLE();
};

#endif
