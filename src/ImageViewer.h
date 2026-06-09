#ifndef IMAGE_VIEWER_H
#define IMAGE_VIEWER_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

/* ========================================================================= */
/* ============================== ImageViewer ============================== */
/* ========================================================================= */
/* A single thumbnail tile that renders one File's image and draws a highlight
   border when selected. Method bodies live in Ui.cpp; only the declaration is
   exposed here so FilesPanel.cpp / FileInfoPanel.cpp can use the full type. */
class ImageViewer : public BaseView
{
	DECLARE_DYNAMIC_CLASS(ImageViewer);

private:
	/* The File this thumbnail represents. Not used by ImageViewer's own
	   rendering (which draws m_image); it exists so external code can map a
	   thumbnail back to its File via GetFile() - e.g. FilesPanel (selection,
	   double-click activation, search-filter matching, deletion) and
	   CatalogViewController (driving the info panel). Non-owning. */
	PFile    m_pFile;
	wxImage  m_image;
	wxBitmap bitmapImg;
	bool     m_bSelected;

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
	void SetFile(PFile newFile);
	PFile GetFile();

	/** When true, a highlight border is drawn (only one panel viewer should be selected at a time). */
	void SetSelected(bool bSelected);
	bool IsSelected() const { return m_bSelected; }

	DECLARE_EVENT_TABLE();
};

#endif
