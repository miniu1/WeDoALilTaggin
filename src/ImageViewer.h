#ifndef IMAGE_VIEWER_H
#define IMAGE_VIEWER_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

/* ========================================================================= */
/* ============================== ImageViewer ============================== */
/* ========================================================================= */
/* A single thumbnail tile that renders one File's image and draws a highlight
   border when selected. Used by the catalog grid and other simple previews.
   Preview-only affordances (maximize overlay) live in ImagePreviewViewer. */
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
	void ClearImage();
	void SetFile(PFile newFile);
	PFile GetFile();

	void SetSelected(bool bSelected);
	bool IsSelected() const { return m_bSelected; }

protected:
	void InvalidateScaledBitmap();
	void EnsureScaledBitmap(int nWidth, int nHeight);

	PFile             m_pFile;
	wxImage           m_image;
	wxBitmap          m_bitmapImg;
	int               m_nCachedDrawW;
	int               m_nCachedDrawH;
	int               m_nCachedClientW;
	int               m_nCachedClientH;
	int               m_nImageDrawX;
	int               m_nImageDrawY;
	bool              m_bScaledBitmapValid;
	bool              m_bSelected;

	DECLARE_EVENT_TABLE();
};

#endif
