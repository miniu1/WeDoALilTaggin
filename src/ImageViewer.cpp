#include "ImageViewer.h"

#include "ImageLayout.h"
#include "MediaPlaceholderPainter.h"
#include "Theme.h"
#include "UiLayout.h"

#include <wx/wx.h>
#include <wx/settings.h>
#include "logging/Logging.h"

IMPLEMENT_DYNAMIC_CLASS(ImageViewer, wxPanel);

BEGIN_EVENT_TABLE(ImageViewer, wxPanel)

	EVT_PAINT(ImageViewer::PaintEvent)
	EVT_SIZE(ImageViewer::OnSize)

END_EVENT_TABLE()

ImageViewer::ImageViewer(wxWindow* parent)
	: BaseView(parent),
	  m_pFile(NULL),
	  m_eMediaKind(EMediaKind::Unknown),
	  m_nCachedDrawW(0),
	  m_nCachedDrawH(0),
	  m_nCachedClientW(0),
	  m_nCachedClientH(0),
	  m_nImageDrawX(0),
	  m_nImageDrawY(0),
	  m_bScaledBitmapValid(false),
	  m_bSelected(false)
{
	SetCanFocus(true);
}

ImageViewer::ImageViewer() : ImageViewer(NULL)
{
}

void ImageViewer::SetImage(wxString filename, wxBitmapType format)
{
	m_image.LoadFile(filename, format);
	m_eMediaKind = MediaFileType::ClassifyMediaPath(filename.ToStdString(wxConvUTF8));
	InvalidateScaledBitmap();
}

void ImageViewer::SetThumbnail(const CThumbnail& rThumbnail)
{
	m_image      = rThumbnail.Image;
	m_eMediaKind = rThumbnail.eKind;
	InvalidateScaledBitmap();
	Refresh();
}

void ImageViewer::ClearImage()
{
	m_image.Destroy();
	m_bitmapImg = wxBitmap();
	InvalidateScaledBitmap();
}

void ImageViewer::InvalidateScaledBitmap()
{
	m_bScaledBitmapValid = false;
}

void ImageViewer::EnsureScaledBitmap(int nWidth, int nHeight)
{
	if (!m_image.IsOk())
	{
		return;
	}

	const int nImgW = m_image.GetWidth();
	const int nImgH = m_image.GetHeight();
	if (nImgW < 1 || nImgH < 1)
	{
		return;
	}

	const ImageLayout::ScaledImageLayout Layout =
		ImageLayout::ComputeScaledImageLayout(nWidth, nHeight, nImgW, nImgH);

	m_nImageDrawX = Layout.nDrawX;
	m_nImageDrawY = Layout.nDrawY;

	if (m_bScaledBitmapValid
		&& m_nCachedDrawW == Layout.nDrawW
		&& m_nCachedDrawH == Layout.nDrawH
		&& m_nCachedClientW == nWidth
		&& m_nCachedClientH == nHeight)
	{
		return;
	}

	m_bitmapImg = wxBitmap(m_image.Scale(Layout.nDrawW, Layout.nDrawH));
	m_nCachedDrawW = Layout.nDrawW;
	m_nCachedDrawH = Layout.nDrawH;
	m_nCachedClientW = nWidth;
	m_nCachedClientH = nHeight;
	m_bScaledBitmapValid = m_bitmapImg.IsOk();
}

void ImageViewer::SetFile(PFile pNewFile)
{
	m_pFile = pNewFile;
	if (NULL == pNewFile)
	{
		ClearImage();
		Refresh();
	}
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
	const wxSize ClientSize = GetClientSize();
	const int nWidth = ClientSize.x;
	const int nHeight = ClientSize.y;
	if (nWidth < 1 || nHeight < 1)
	{
		return;
	}

	dc.SetClippingRegion(0, 0, nWidth, nHeight);
	dc.SetBrush(wxBrush(GetBackgroundColour()));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(0, 0, nWidth, nHeight);

	if (!m_image.IsOk() || m_image.GetWidth() < 1 || m_image.GetHeight() < 1)
	{
		RenderPlaceholder(dc, nWidth, nHeight);
	}
	else
	{
		EnsureScaledBitmap(nWidth, nHeight);
		if (m_bitmapImg.IsOk())
		{
			dc.DrawBitmap(m_bitmapImg, m_nImageDrawX, m_nImageDrawY, true);
		}
	}

	RenderSelection(dc, nWidth, nHeight);
}

void ImageViewer::RenderPlaceholder(wxDC& dc, int nWidth, int nHeight)
{
	wxString sCaption;
	if (NULL != m_pFile)
	{
		sCaption = wxString::FromUTF8(m_pFile->GetBaseName().c_str());
		if (sCaption.empty())
		{
			sCaption = wxString(m_pFile->GetBaseName().c_str());
		}
	}

	MediaPlaceholderPainter::Paint(
		dc,
		wxRect(0, 0, nWidth, nHeight),
		m_eMediaKind,
		Theme::instance().Get(ColorRole::Text),
		sCaption);
}

void ImageViewer::RenderSelection(wxDC& dc, int nWidth, int nHeight)
{
	if (m_bSelected)
	{
		wxPen pen(
			wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT),
			UI_THUMB_SELECTION_PEN_WIDTH_PX,
			wxPENSTYLE_SOLID);
		dc.SetPen(pen);
		dc.SetBrush(*wxTRANSPARENT_BRUSH);
		dc.DrawRectangle(0, 0, nWidth, nHeight);
	}
}

void ImageViewer::PaintEvent(wxPaintEvent& /*event*/)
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
	InvalidateScaledBitmap();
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
	LOGINFO("Clicked!");
	wxObject* object = rEvent.GetEventObject();
	wxClassInfo* classInfo = object->GetClassInfo();
	wxClassInfo* thisClassInfo = GetClassInfo();
	if (object->IsKindOf(thisClassInfo))
	{
		LOGINFO("Clicked on ImageViewer!");
	}
}
