#ifndef IMAGE_VIEWER_H
#define IMAGE_VIEWER_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

#include <functional>

/* ========================================================================= */
/* ============================== ImageViewer ============================== */
/* ========================================================================= */
/* A single thumbnail tile that renders one File's image and draws a highlight
   border when selected. Method bodies live in Ui.cpp; only the declaration is
   exposed here so FilesPanel.cpp / FileInfoPanel.cpp can use the full type. */
class ImageViewer : public BaseView
{
	DECLARE_DYNAMIC_CLASS(ImageViewer);

public:
	using MaximizeCallback = std::function<void()>;

	ImageViewer(wxWindow* parent);
	ImageViewer();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);
	void OnKeyPressed(wxKeyEvent& event);
	void OnClick(wxMouseEvent& rEvent);

	void SetImage(wxString filename, wxBitmapType format);
	void SetFile(PFile newFile);
	PFile GetFile();

	void SetSelected(bool bSelected);
	bool IsSelected() const { return m_bSelected; }

	/* Draw a maximize affordance in the top-right corner and invoke fn on click.
	   Rendered inside the same paint pass as the image so there is no HWND
	   overlap or background mismatch. */
	void SetMaximizeOverlayEnabled(bool bEnabled);
	void SetOnMaximize(MaximizeCallback fn);

	bool IsMaximizeOverlayEnabled() const { return m_bShowMaximize; }
	bool HitTestMaximize(const wxPoint& ptClient) const;

private:
	void BindMaximizeMouseHandlers();
	void UnbindMaximizeMouseHandlers();
	void InvalidateScaledBitmap();
	void EnsureScaledBitmap(int nWidth, int nHeight);
	void RefreshMaximizeOverlay();
	void PaintMaximizeOverlayOnly(wxDC& dc, const wxRect& rButtonRect);

	void RenderMaximizeOverlay(wxDC& dc, int nWidth, int nHeight);
	wxRect GetMaximizeButtonRect(int nWidth, int nHeight) const;

	void OnMouseMotion(wxMouseEvent& rEvent);
	void OnMouseLeave(wxMouseEvent& rEvent);
	void OnMouseLeftDown(wxMouseEvent& rEvent);
	void OnMouseLeftUp(wxMouseEvent& rEvent);

	PFile             m_pFile;
	wxImage           m_image;
	wxBitmap          bitmapImg;
	int               m_nCachedDrawW;
	int               m_nCachedDrawH;
	int               m_nCachedClientW;
	int               m_nCachedClientH;
	int               m_nImageDrawX;
	int               m_nImageDrawY;
	bool              m_bScaledBitmapValid;
	bool              m_bMaximizeMouseHandlersBound;
	bool              m_bRepaintOverlayOnly;
	bool              m_bSelected;
	bool              m_bShowMaximize;
	bool              m_bMaximizeHovered;
	bool              m_bMaximizePressed;
	MaximizeCallback  m_fnOnMaximize;

	DECLARE_EVENT_TABLE();
};

#endif
