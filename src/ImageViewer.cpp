#include "ImageViewer.h"

#include "Theme.h"

#include <wx/dcbuffer.h>
#include <wx/dcmemory.h>
#include <wx/wx.h>
#include <wx/settings.h>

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
			if (!IconImage.HasAlpha())
			{
				IconImage.SetMaskColour(0, 0, 0);
			}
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

IMPLEMENT_DYNAMIC_CLASS(ImageViewer, wxPanel);

BEGIN_EVENT_TABLE(ImageViewer, wxPanel)

	EVT_PAINT(ImageViewer::PaintEvent)
	EVT_SIZE(ImageViewer::OnSize)

END_EVENT_TABLE()

ImageViewer::ImageViewer(wxWindow* parent)
	: BaseView(parent),
	  m_nCachedDrawW(0),
	  m_nCachedDrawH(0),
	  m_nCachedClientW(0),
	  m_nCachedClientH(0),
	  m_nImageDrawX(0),
	  m_nImageDrawY(0),
	  m_bScaledBitmapValid(false),
	  m_bMaximizeMouseHandlersBound(false),
	  m_bRepaintOverlayOnly(false),
	  m_bSelected(false),
	  m_bShowMaximize(false),
	  m_bMaximizeHovered(false),
	  m_bMaximizePressed(false)
{
	SetCanFocus(true);
}

ImageViewer::ImageViewer() : ImageViewer(NULL)
{
}

void ImageViewer::SetImage(wxString filename, wxBitmapType format)
{
	m_image.LoadFile(filename, format);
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

	m_nImageDrawX = (nWidth - drawW) / 2;
	m_nImageDrawY = (nHeight - drawH) / 2;

	if (m_bScaledBitmapValid
		&& m_nCachedDrawW == drawW
		&& m_nCachedDrawH == drawH
		&& m_nCachedClientW == nWidth
		&& m_nCachedClientH == nHeight)
	{
		return;
	}

	bitmapImg = wxBitmap(m_image.Scale(drawW, drawH));
	m_nCachedDrawW = drawW;
	m_nCachedDrawH = drawH;
	m_nCachedClientW = nWidth;
	m_nCachedClientH = nHeight;
	m_bScaledBitmapValid = bitmapImg.IsOk();
}

void ImageViewer::RefreshMaximizeOverlay()
{
	if (!m_bShowMaximize)
	{
		return;
	}
	const wxSize ClientSize = GetClientSize();
	m_bRepaintOverlayOnly = true;
	RefreshRect(GetMaximizeButtonRect(ClientSize.x, ClientSize.y), false);
}

void ImageViewer::PaintMaximizeOverlayOnly(wxDC& dc, const wxRect& rButtonRect)
{
	const wxSize ClientSize = GetClientSize();
	EnsureScaledBitmap(ClientSize.x, ClientSize.y);

	dc.SetBrush(wxBrush(GetBackgroundColour()));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(rButtonRect);

	if (bitmapImg.IsOk())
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
			MemDc.SelectObject(bitmapImg);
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

void ImageViewer::SetMaximizeOverlayEnabled(bool bEnabled)
{
	if (m_bShowMaximize == bEnabled)
	{
		return;
	}
	m_bShowMaximize = bEnabled;
	if (bEnabled)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		BindMaximizeMouseHandlers();
	}
	else
	{
		m_bMaximizeHovered = false;
		m_bMaximizePressed = false;
		m_bRepaintOverlayOnly = false;
		UnbindMaximizeMouseHandlers();
		SetBackgroundStyle(wxBG_STYLE_ERASE);
	}
	Refresh();
}

void ImageViewer::BindMaximizeMouseHandlers()
{
	if (m_bMaximizeMouseHandlersBound)
	{
		return;
	}
	Bind(wxEVT_MOTION, &ImageViewer::OnMouseMotion, this);
	Bind(wxEVT_LEAVE_WINDOW, &ImageViewer::OnMouseLeave, this);
	Bind(wxEVT_LEFT_DOWN, &ImageViewer::OnMouseLeftDown, this);
	Bind(wxEVT_LEFT_UP, &ImageViewer::OnMouseLeftUp, this);
	m_bMaximizeMouseHandlersBound = true;
}

void ImageViewer::UnbindMaximizeMouseHandlers()
{
	if (!m_bMaximizeMouseHandlersBound)
	{
		return;
	}
	Unbind(wxEVT_MOTION, &ImageViewer::OnMouseMotion, this);
	Unbind(wxEVT_LEAVE_WINDOW, &ImageViewer::OnMouseLeave, this);
	Unbind(wxEVT_LEFT_DOWN, &ImageViewer::OnMouseLeftDown, this);
	Unbind(wxEVT_LEFT_UP, &ImageViewer::OnMouseLeftUp, this);
	m_bMaximizeMouseHandlersBound = false;
}

void ImageViewer::SetOnMaximize(MaximizeCallback fn)
{
	m_fnOnMaximize = std::move(fn);
}

wxRect ImageViewer::GetMaximizeButtonRect(int nWidth, int nHeight) const
{
	return wxRect(
		nWidth - kMaximizeButtonSizePx - kMaximizeButtonMarginPx,
		kMaximizeButtonMarginPx,
		kMaximizeButtonSizePx,
		kMaximizeButtonSizePx);
}

bool ImageViewer::HitTestMaximize(const wxPoint& ptClient) const
{
	if (!m_bShowMaximize)
	{
		return false;
	}
	const wxSize ClientSize = GetClientSize();
	return GetMaximizeButtonRect(ClientSize.x, ClientSize.y).Contains(ptClient);
}

void ImageViewer::RenderMaximizeOverlay(wxDC& dc, int nWidth, int nHeight)
{
	if (!m_bShowMaximize)
	{
		return;
	}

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

	if (!m_image.IsOk())
	{
		RenderMaximizeOverlay(dc, nWidth, nHeight);
		dc.SetTextForeground(*wxRED);
		dc.DrawText("Could not load image (missing path or bad file).", 8, 8);
		return;
	}

	const int imgW = m_image.GetWidth();
	const int imgH = m_image.GetHeight();
	if (imgW < 1 || imgH < 1)
	{
		RenderMaximizeOverlay(dc, nWidth, nHeight);
		return;
	}

	EnsureScaledBitmap(nWidth, nHeight);
	if (!bitmapImg.IsOk())
	{
		RenderMaximizeOverlay(dc, nWidth, nHeight);
		return;
	}
	dc.DrawBitmap(bitmapImg, m_nImageDrawX, m_nImageDrawY, true);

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
			nHeight - 2 * nPad);
	}

	RenderMaximizeOverlay(dc, nWidth, nHeight);
}

void ImageViewer::PaintEvent(wxPaintEvent& event)
{
	if (m_bShowMaximize)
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
	}
	else
	{
		wxPaintDC dc(this);
		Render(dc);
	}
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

void ImageViewer::OnMouseMotion(wxMouseEvent& rEvent)
{
	if (!m_bShowMaximize)
	{
		rEvent.Skip();
		return;
	}

	const bool bHover = HitTestMaximize(rEvent.GetPosition());
	if (bHover != m_bMaximizeHovered)
	{
		m_bMaximizeHovered = bHover;
		RefreshMaximizeOverlay();
	}
	SetCursor(bHover ? wxCursor(wxCURSOR_HAND) : wxNullCursor);
	rEvent.Skip();
}

void ImageViewer::OnMouseLeave(wxMouseEvent& rEvent)
{
	if (m_bMaximizeHovered || m_bMaximizePressed)
	{
		m_bMaximizeHovered = false;
		m_bMaximizePressed = false;
		SetCursor(wxNullCursor);
		RefreshMaximizeOverlay();
	}
	rEvent.Skip();
}

void ImageViewer::OnMouseLeftDown(wxMouseEvent& rEvent)
{
	if (m_bShowMaximize && HitTestMaximize(rEvent.GetPosition()))
	{
		m_bMaximizePressed = true;
		CaptureMouse();
		RefreshMaximizeOverlay();
		rEvent.Skip(false);
		return;
	}
	rEvent.Skip();
}

void ImageViewer::OnMouseLeftUp(wxMouseEvent& rEvent)
{
	if (m_bShowMaximize && m_bMaximizePressed)
	{
		m_bMaximizePressed = false;
		if (HasCapture())
		{
			ReleaseMouse();
		}
		RefreshMaximizeOverlay();
		if (HitTestMaximize(rEvent.GetPosition()) && m_fnOnMaximize)
		{
			m_fnOnMaximize();
		}
		rEvent.Skip(false);
		return;
	}
	rEvent.Skip();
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
