#include "ImageViewer.h"

#include "UiLayout.h"

#include <wx/wx.h>
#include <wx/settings.h>

/* ========================================================================= */
/* ============================== ImageViewer ============================== */
/* ========================================================================= */
/* Declaration in ImageViewer.h; method bodies follow. */

IMPLEMENT_DYNAMIC_CLASS(ImageViewer, wxPanel);

BEGIN_EVENT_TABLE(ImageViewer, wxPanel)

	EVT_PAINT(ImageViewer::PaintEvent)
	EVT_SIZE(ImageViewer::OnSize)

END_EVENT_TABLE()

ImageViewer::ImageViewer(wxWindow* parent) : BaseView(parent), m_bSelected(false)
{
	SetCanFocus(true);
}

ImageViewer::ImageViewer() : ImageViewer(NULL)
{

}

void ImageViewer::SetImage(wxString filename, wxBitmapType format)
{
	m_image.LoadFile(filename, format);
}

void ImageViewer::SetFile(PFile pNewFile)
{
	m_pFile = pNewFile;
}

PFile ImageViewer::GetFile()
{
	return m_pFile;
}

void ImageViewer::SetSelected(bool bSelected)
{
	if (m_bSelected == bSelected)
	{
		return;
	}
	m_bSelected = bSelected;
	Refresh();
}

void ImageViewer::Render(wxDC& dc)
{
	int nWidth  = 0;
	int nHeight = 0;
	dc.GetSize(&nWidth, &nHeight);
	if (nWidth < 1 || nHeight < 1)
	{
		return;
	}
	if (!m_image.IsOk())
	{
		dc.SetTextForeground(*wxRED);
		dc.DrawText("Could not load image (missing path or bad file).", UI_IMAGE_ERROR_TEXT_INSET_PX, UI_IMAGE_ERROR_TEXT_INSET_PX);
		return;
	}

	const int imgW = m_image.GetWidth();
	const int imgH = m_image.GetHeight();
	if (imgW < 1 || imgH < 1)
	{
		return;
	}

	const double scaleW = static_cast<double>(nWidth) / static_cast<double>(imgW);
	const double scaleH = static_cast<double>(nHeight) / static_cast<double>(imgH);
	const double scale = (scaleW < scaleH) ? scaleW : scaleH;
	int drawW = static_cast<int>(static_cast<double>(imgW) * scale + 0.5);
	int drawH = static_cast<int>(static_cast<double>(imgH) * scale + 0.5);
	if (drawW < 1)
	{
		drawW = 1;
	}
	if (drawH < 1)
	{
		drawH = 1;
	}
	if (drawW > nWidth)
	{
		drawW = nWidth;
	}
	if (drawH > nHeight)
	{
		drawH = nHeight;
	}

	dc.SetBrush(wxBrush(GetBackgroundColour()));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(0, 0, nWidth, nHeight);

	bitmapImg = wxBitmap(m_image.Scale(drawW, drawH));
	if (!bitmapImg.IsOk())
	{
		return;
	}
	const int x = (nWidth - drawW) / 2;
	const int y = (nHeight - drawH) / 2;
	dc.DrawBitmap(bitmapImg, x, y, true);

	if (m_bSelected)
	{
		const int nPad = 0;
		wxPen pen(wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT), 3, wxPENSTYLE_SOLID);
		dc.SetPen(pen);
		dc.SetBrush(*wxTRANSPARENT_BRUSH);
		dc.DrawRectangle(
			nPad,
			nPad,
			nWidth - 2 * nPad,
			nHeight - 2 * nPad
		);
	}
}

void ImageViewer::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void ImageViewer::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void ImageViewer::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

#define ASCII_ESC_KEY 27
void ImageViewer::OnKeyPressed(wxKeyEvent& event)
{
	if (event.GetKeyCode() == ASCII_ESC_KEY)
	{
		// Dismiss the viewer

	}
}

void ImageViewer::OnClick(wxMouseEvent& rEvent)
{
	wxLogMessage("Clicked!");
	wxObject* object = rEvent.GetEventObject();
	wxClassInfo* classInfo = object->GetClassInfo();
	wxClassInfo* thisClassInfo = GetClassInfo();
	if (object->IsKindOf(thisClassInfo))
	{
		wxLogMessage("Clicked on ImageViewer!");
	}
}
