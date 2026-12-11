#include "ImageViewer.h"

#include "ImageLayout.h"
#include "MediaPlaceholderPainter.h"
#include "Theme.h"
#include "UiLayout.h"

#include <wx/wx.h>
#include <wx/dcmemory.h>
#include <wx/settings.h>
#include "logging/Logging.h"

namespace {

const double kImageViewMinZoom = 1.0;
const double kImageViewMaxZoom = 12.0;
const double kImageViewZoomStep = 1.15;
const int kImageViewPanMarginPx = 32;
const int kImageViewPanDragThresholdPx = 3;

} /* anonymous namespace */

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
	  m_bSelected(false),
	  m_bInteractiveView(false),
	  m_bPanning(false),
	  m_bDidPanDrag(false),
	  m_dZoomFactor(kImageViewMinZoom),
	  m_nPanX(0),
	  m_nPanY(0),
	  m_ptPanLast(0, 0)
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
	m_sourceBmp = wxBitmap();
	ResetViewTransform();
	InvalidateScaledBitmap();
}

void ImageViewer::SetThumbnail(const CThumbnail& rThumbnail)
{
	m_image = rThumbnail.Image;
	m_eMediaKind = rThumbnail.eKind;
	m_sourceBmp = wxBitmap();
	ResetViewTransform();
	InvalidateScaledBitmap();
	Refresh();
}

void ImageViewer::ClearImage()
{
	m_image.Destroy();
	m_bitmapImg = wxBitmap();
	m_sourceBmp = wxBitmap();
	ResetViewTransform();
	InvalidateScaledBitmap();
}

void ImageViewer::InvalidateScaledBitmap()
{
	m_bScaledBitmapValid = false;
}

void ImageViewer::EnsureSourceBitmap()
{
	if (m_sourceBmp.IsOk() || !m_image.IsOk())
	{
		return;
	}
	m_sourceBmp = wxBitmap(m_image);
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

void ImageViewer::SetInteractiveView(bool bEnabled)
{
	if (m_bInteractiveView == bEnabled)
	{
		return;
	}

	if (m_bInteractiveView)
	{
		Unbind(wxEVT_MOUSEWHEEL, &ImageViewer::OnMouseWheel, this);
		Unbind(wxEVT_LEFT_DOWN, &ImageViewer::OnInteractiveLeftDown, this);
		Unbind(wxEVT_LEFT_UP, &ImageViewer::OnInteractiveLeftUp, this);
		Unbind(wxEVT_MOTION, &ImageViewer::OnInteractiveMotion, this);
		Unbind(wxEVT_LEFT_DCLICK, &ImageViewer::OnInteractiveLeftDClick, this);
		Unbind(wxEVT_MOUSE_CAPTURE_LOST, &ImageViewer::OnInteractiveCaptureLost, this);
		ReleaseInteractiveCapture();
		ResetViewTransform();
		SetCursor(wxCursor(wxCURSOR_ARROW));
	}

	m_bInteractiveView = bEnabled;

	if (m_bInteractiveView)
	{
		Bind(wxEVT_MOUSEWHEEL, &ImageViewer::OnMouseWheel, this);
		Bind(wxEVT_LEFT_DOWN, &ImageViewer::OnInteractiveLeftDown, this);
		Bind(wxEVT_LEFT_UP, &ImageViewer::OnInteractiveLeftUp, this);
		Bind(wxEVT_MOTION, &ImageViewer::OnInteractiveMotion, this);
		Bind(wxEVT_LEFT_DCLICK, &ImageViewer::OnInteractiveLeftDClick, this);
		Bind(wxEVT_MOUSE_CAPTURE_LOST, &ImageViewer::OnInteractiveCaptureLost, this);
	}
	Refresh();
}

void ImageViewer::ResetViewTransform()
{
	m_dZoomFactor = kImageViewMinZoom;
	m_nPanX = 0;
	m_nPanY = 0;
	m_bDidPanDrag = false;
	InvalidateScaledBitmap();
}

bool ImageViewer::IsViewTransformed() const
{
	return (m_dZoomFactor > kImageViewMinZoom)
		|| (0 != m_nPanX)
		|| (0 != m_nPanY);
}

void ImageViewer::ClampCurrentPan(int nWidth, int nHeight)
{
	if (!m_image.IsOk() || nWidth < 1 || nHeight < 1)
	{
		return;
	}

	const ImageLayout::ScaledImageLayout Layout = ImageLayout::ComputeZoomedImageLayout(
		nWidth,
		nHeight,
		m_image.GetWidth(),
		m_image.GetHeight(),
		m_dZoomFactor,
		m_nPanX,
		m_nPanY);
	const ImageLayout::Point Clamped = ImageLayout::ClampPanOffset(
		nWidth,
		nHeight,
		Layout.nDrawW,
		Layout.nDrawH,
		m_nPanX,
		m_nPanY,
		kImageViewPanMarginPx);
	m_nPanX = Clamped.nX;
	m_nPanY = Clamped.nY;
}

void ImageViewer::ApplyZoomAtPoint(double dNewZoom, int nFocusX, int nFocusY)
{
	const wxSize ClientSize = GetClientSize();
	if (!m_image.IsOk() || ClientSize.x < 1 || ClientSize.y < 1)
	{
		return;
	}

	const double dOldZoom = m_dZoomFactor;
	const double dClamped = ImageLayout::ClampZoomFactor(
		dNewZoom,
		kImageViewMinZoom,
		kImageViewMaxZoom);
	if (dClamped == dOldZoom)
	{
		return;
	}

	const ImageLayout::Point NewPan = ImageLayout::AdjustPanForZoomAtPoint(
		ClientSize.x,
		ClientSize.y,
		m_image.GetWidth(),
		m_image.GetHeight(),
		dOldZoom,
		dClamped,
		m_nPanX,
		m_nPanY,
		nFocusX,
		nFocusY);
	m_dZoomFactor = dClamped;
	m_nPanX = NewPan.nX;
	m_nPanY = NewPan.nY;
	if (m_dZoomFactor <= kImageViewMinZoom)
	{
		m_nPanX = 0;
		m_nPanY = 0;
		m_dZoomFactor = kImageViewMinZoom;
	}
	else
	{
		ClampCurrentPan(ClientSize.x, ClientSize.y);
	}
	InvalidateScaledBitmap();
	Refresh(false);
}

void ImageViewer::RenderInteractiveImage(wxDC& dc, int nWidth, int nHeight)
{
	EnsureSourceBitmap();
	if (!m_sourceBmp.IsOk())
	{
		return;
	}

	ClampCurrentPan(nWidth, nHeight);
	const ImageLayout::ScaledImageLayout Layout = ImageLayout::ComputeZoomedImageLayout(
		nWidth,
		nHeight,
		m_image.GetWidth(),
		m_image.GetHeight(),
		m_dZoomFactor,
		m_nPanX,
		m_nPanY);

	m_nImageDrawX = Layout.nDrawX;
	m_nImageDrawY = Layout.nDrawY;
	m_nCachedDrawW = Layout.nDrawW;
	m_nCachedDrawH = Layout.nDrawH;
	m_nCachedClientW = nWidth;
	m_nCachedClientH = nHeight;

	wxMemoryDC SrcDc;
	SrcDc.SelectObject(m_sourceBmp);
	dc.StretchBlit(
		Layout.nDrawX,
		Layout.nDrawY,
		Layout.nDrawW,
		Layout.nDrawH,
		&SrcDc,
		0,
		0,
		m_sourceBmp.GetWidth(),
		m_sourceBmp.GetHeight(),
		wxCOPY,
		true);
	SrcDc.SelectObject(wxNullBitmap);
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
	else if (m_bInteractiveView)
	{
		RenderInteractiveImage(dc, nWidth, nHeight);
	}
	else
	{
		EnsureScaledBitmap(nWidth, nHeight);
		if (m_bitmapImg.IsOk())
		{
			dc.DrawBitmap(m_bitmapImg, m_nImageDrawX, m_nImageDrawY, true);
		}
		RenderKindBadge(dc, nWidth, nHeight);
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

void ImageViewer::RenderKindBadge(wxDC& dc, int nWidth, int nHeight)
{
	if (m_bInteractiveView)
	{
		return;
	}

	const Theme& theme = Theme::instance();
	MediaPlaceholderPainter::PaintKindBadge(
		dc,
		wxRect(0, 0, nWidth, nHeight),
		m_eMediaKind,
		theme.Get(ColorRole::Text),
		theme.Get(ColorRole::PanelBg));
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
	if (m_bInteractiveView)
	{
		const wxSize ClientSize = GetClientSize();
		ClampCurrentPan(ClientSize.x, ClientSize.y);
	}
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

void ImageViewer::ReleaseInteractiveCapture()
{
	m_bPanning = false;
	if (HasCapture())
	{
		ReleaseMouse();
	}
}

void ImageViewer::OnMouseWheel(wxMouseEvent& rEvent)
{
	if (!m_bInteractiveView || !m_image.IsOk())
	{
		rEvent.Skip();
		return;
	}

	const int nRotation = rEvent.GetWheelRotation();
	if (0 == nRotation)
	{
		rEvent.Skip();
		return;
	}

	double dNewZoom = m_dZoomFactor;
	if (nRotation > 0)
	{
		dNewZoom *= kImageViewZoomStep;
	}
	else
	{
		dNewZoom /= kImageViewZoomStep;
	}
	ApplyZoomAtPoint(dNewZoom, rEvent.GetX(), rEvent.GetY());
	rEvent.Skip(false);
}

void ImageViewer::OnInteractiveLeftDown(wxMouseEvent& rEvent)
{
	if (!m_bInteractiveView || !m_image.IsOk())
	{
		rEvent.Skip();
		return;
	}

	m_bDidPanDrag = false;
	m_bPanning = true;
	m_ptPanLast = rEvent.GetPosition();
	if (!HasCapture())
	{
		CaptureMouse();
	}
	SetCursor(wxCursor(wxCURSOR_HAND));
	rEvent.Skip();
}

void ImageViewer::OnInteractiveLeftUp(wxMouseEvent& rEvent)
{
	if (!m_bInteractiveView)
	{
		rEvent.Skip();
		return;
	}

	ReleaseInteractiveCapture();
	SetCursor(wxCursor(wxCURSOR_ARROW));
	rEvent.Skip();
}

void ImageViewer::OnInteractiveMotion(wxMouseEvent& rEvent)
{
	if (!m_bInteractiveView || !m_bPanning || !rEvent.LeftIsDown())
	{
		rEvent.Skip();
		return;
	}

	const wxPoint ptNow = rEvent.GetPosition();
	const int nDx = ptNow.x - m_ptPanLast.x;
	const int nDy = ptNow.y - m_ptPanLast.y;
	m_ptPanLast = ptNow;

	if ((nDx * nDx + nDy * nDy) >= (kImageViewPanDragThresholdPx * kImageViewPanDragThresholdPx))
	{
		m_bDidPanDrag = true;
	}

	m_nPanX += nDx;
	m_nPanY += nDy;
	const wxSize ClientSize = GetClientSize();
	ClampCurrentPan(ClientSize.x, ClientSize.y);
	Refresh(false);
	rEvent.Skip(false);
}

void ImageViewer::OnInteractiveLeftDClick(wxMouseEvent& rEvent)
{
	if (!m_bInteractiveView)
	{
		rEvent.Skip();
		return;
	}

	ResetViewTransform();
	Refresh(false);
	rEvent.Skip(false);
}

void ImageViewer::OnInteractiveCaptureLost(wxMouseCaptureLostEvent& /*rEvent*/)
{
	m_bPanning = false;
	SetCursor(wxCursor(wxCURSOR_ARROW));
}
