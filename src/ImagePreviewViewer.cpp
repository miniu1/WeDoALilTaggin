#include "ImagePreviewViewer.h"

#include "ImageLayout.h"
#include "Theme.h"
#include "ThemeWidgets.h"

#include <wx/dcbuffer.h>
#include <wx/dcmemory.h>

namespace {

const wxString kMaximizeIconPath = wxT("icons/maximize.png");
const int kMaximizeIconSizePx = 20;
const int kMaximizeButtonSizePx = 28;
const int kMaximizeButtonMarginPx = 4;
const int kMaximizeHoverCornerRadiusPx = 4;

const wxBitmap& CachedMaximizeIconBitmap()
{
	static wxBitmap s_IconBmp;
	if (!s_IconBmp.IsOk())
	{
		wxImage IconImage(kMaximizeIconPath, wxBITMAP_TYPE_PNG);
		if (IconImage.IsOk())
		{
			IconImage.Rescale(
				kMaximizeIconSizePx,
				kMaximizeIconSizePx,
				wxIMAGE_QUALITY_HIGH);
			s_IconBmp = wxBitmap(IconImage);
		}
	}
	return s_IconBmp;
}

} /* anonymous namespace */

IMPLEMENT_DYNAMIC_CLASS(ImagePreviewViewer, ImageViewer);

BEGIN_EVENT_TABLE(ImagePreviewViewer, ImageViewer)

	EVT_PAINT(ImagePreviewViewer::PaintEvent)
	EVT_MOTION(ImagePreviewViewer::OnMouseMotion)
	EVT_LEAVE_WINDOW(ImagePreviewViewer::OnMouseLeave)
	EVT_LEFT_DOWN(ImagePreviewViewer::OnMouseLeftDown)
	EVT_LEFT_UP(ImagePreviewViewer::OnMouseLeftUp)

END_EVENT_TABLE()

ImagePreviewViewer::ImagePreviewViewer(wxWindow* pParent)
	: ImageViewer(pParent),
	  m_bRepaintOverlayOnly(false),
	  m_bMaximizeHovered(false),
	  m_bMaximizePressed(false)
{
	SetBackgroundStyle(wxBG_STYLE_PAINT);
}

ImagePreviewViewer::ImagePreviewViewer() : ImagePreviewViewer(NULL)
{
}

void ImagePreviewViewer::SetOnMaximize(MaximizeCallback fn)
{
	m_fnOnMaximize = std::move(fn);
}

void ImagePreviewViewer::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::WindowBg));
	SetForegroundColour(theme.Get(ColorRole::Text));
	ThemeWidgets::ApplyToDescendants(this, theme);
	m_bRepaintOverlayOnly = false;
	Refresh(false);
}

wxRect ImagePreviewViewer::GetMaximizeButtonRect(int nWidth, int nHeight) const
{
	const ImageLayout::Rect ButtonRect = ImageLayout::ComputeMaximizeButtonRect(
		nWidth,
		nHeight,
		kMaximizeButtonSizePx,
		kMaximizeButtonMarginPx);
	return wxRect(
		ButtonRect.nX,
		ButtonRect.nY,
		ButtonRect.nWidth,
		ButtonRect.nHeight);
}

bool ImagePreviewViewer::HitTestMaximize(const wxPoint& ptClient) const
{
	const wxSize ClientSize = GetClientSize();
	const ImageLayout::Rect ButtonRect = ImageLayout::ComputeMaximizeButtonRect(
		ClientSize.x,
		ClientSize.y,
		kMaximizeButtonSizePx,
		kMaximizeButtonMarginPx);
	const ImageLayout::Point Point = { ptClient.x, ptClient.y };
	return ImageLayout::RectContains(ButtonRect, Point);
}

void ImagePreviewViewer::RefreshMaximizeOverlay()
{
	const wxSize ClientSize = GetClientSize();
	m_bRepaintOverlayOnly = true;
	RefreshRect(GetMaximizeButtonRect(ClientSize.x, ClientSize.y), false);
}

void ImagePreviewViewer::PaintMaximizeOverlayOnly(wxDC& dc, const wxRect& rButtonRect)
{
	const wxSize ClientSize = GetClientSize();
	EnsureScaledBitmap(ClientSize.x, ClientSize.y);

	dc.SetBrush(wxBrush(GetBackgroundColour()));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(rButtonRect);

	if (m_bitmapImg.IsOk())
	{
		const wxRect ImageRect(
			m_nImageDrawX,
			m_nImageDrawY,
			m_nCachedDrawW,
			m_nCachedDrawH);
		const wxRect Overlap = ImageRect.Intersect(rButtonRect);
		if (Overlap.width > 0 && Overlap.height > 0)
		{
			const int nSrcX = Overlap.x - m_nImageDrawX;
			const int nSrcY = Overlap.y - m_nImageDrawY;
			wxMemoryDC MemDc;
			MemDc.SelectObject(m_bitmapImg);
			dc.Blit(
				Overlap.x,
				Overlap.y,
				Overlap.width,
				Overlap.height,
				&MemDc,
				nSrcX,
				nSrcY);
			MemDc.SelectObject(wxNullBitmap);
		}
	}

	RenderMaximizeOverlay(dc, ClientSize.x, ClientSize.y);
}

void ImagePreviewViewer::RenderMaximizeOverlay(wxDC& dc, int nWidth, int nHeight)
{
	const wxRect ButtonRect = GetMaximizeButtonRect(nWidth, nHeight);

	if (m_bMaximizeHovered || m_bMaximizePressed)
	{
		const Theme& ThemeRef = Theme::instance();
		const wxColour cHi = m_bMaximizePressed
			? ThemeRef.Get(ColorRole::Pressed)
			: ThemeRef.Get(ColorRole::Hover);
		dc.SetBrush(wxBrush(cHi));
		dc.SetPen(*wxTRANSPARENT_PEN);
		dc.DrawRoundedRectangle(
			ButtonRect,
			kMaximizeHoverCornerRadiusPx);
	}

	const wxBitmap& IconBmp = CachedMaximizeIconBitmap();
	if (IconBmp.IsOk())
	{
		const int nIconX = ButtonRect.x + (ButtonRect.width - kMaximizeIconSizePx) / 2;
		const int nIconY = ButtonRect.y + (ButtonRect.height - kMaximizeIconSizePx) / 2;
		dc.DrawBitmap(IconBmp, nIconX, nIconY, true);
	}
	else
	{
		dc.SetTextForeground(Theme::instance().Get(ColorRole::Text));
		dc.DrawText(wxT("[]"), ButtonRect.x + 6, ButtonRect.y + 4);
	}
}

void ImagePreviewViewer::ReleaseMouseCaptureIfHeld()
{
	if (HasCapture())
	{
		ReleaseMouse();
	}
}

void ImagePreviewViewer::PaintEvent(wxPaintEvent& /*event*/)
{
	wxAutoBufferedPaintDC dc(this);
	const wxSize ClientSize = GetClientSize();
	const wxRect ButtonRect = GetMaximizeButtonRect(ClientSize.x, ClientSize.y);
	if (m_bRepaintOverlayOnly)
	{
		m_bRepaintOverlayOnly = false;
		PaintMaximizeOverlayOnly(dc, ButtonRect);
		return;
	}

	Render(dc);
	RenderMaximizeOverlay(dc, ClientSize.x, ClientSize.y);
}

void ImagePreviewViewer::OnMouseMotion(wxMouseEvent& rEvent)
{
	const bool bHover = HitTestMaximize(rEvent.GetPosition());
	if (bHover != m_bMaximizeHovered)
	{
		m_bMaximizeHovered = bHover;
		RefreshMaximizeOverlay();
	}
	SetCursor(bHover ? wxCursor(wxCURSOR_HAND) : wxCursor(wxCURSOR_ARROW));
	rEvent.Skip();
}

void ImagePreviewViewer::OnMouseLeave(wxMouseEvent& rEvent)
{
	if (m_bMaximizeHovered || m_bMaximizePressed)
	{
		m_bMaximizeHovered = false;
		m_bMaximizePressed = false;
		SetCursor(wxCursor(wxCURSOR_ARROW));
		RefreshMaximizeOverlay();
	}
	ReleaseMouseCaptureIfHeld();
	rEvent.Skip();
}

void ImagePreviewViewer::OnMouseLeftDown(wxMouseEvent& rEvent)
{
	if (HitTestMaximize(rEvent.GetPosition()))
	{
		m_bMaximizePressed = true;
		CaptureMouse();
		RefreshMaximizeOverlay();
		rEvent.Skip(false);
		return;
	}
	rEvent.Skip();
}

void ImagePreviewViewer::OnMouseLeftUp(wxMouseEvent& rEvent)
{
	if (m_bMaximizePressed)
	{
		m_bMaximizePressed = false;
		ReleaseMouseCaptureIfHeld();
		RefreshMaximizeOverlay();
		if (HitTestMaximize(rEvent.GetPosition()) && m_fnOnMaximize)
		{
			m_fnOnMaximize();
		}
		rEvent.Skip(false);
		return;
	}
	ReleaseMouseCaptureIfHeld();
	rEvent.Skip();
}
