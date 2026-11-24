#include "ImagePreviewViewer.h"

#include "ImageHeatmapLayout.h"
#include "ImageLayout.h"
#include "Theme.h"
#include "ThemeWidgets.h"

#include <sstream>

#include <wx/dcbuffer.h>
#include <wx/dcmemory.h>
#include <wx/image.h>

namespace {

const unsigned char kHeatmapOverlayAlpha = 210;
const float kHeatmapPaintMinValue = 0.05f;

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

unsigned char ClampToByte(float fValue)
{
	unsigned char cRet = 0;
	if (fValue >= 255.0f)
	{
		cRet = 255;
	}
	else if (fValue > 0.0f)
	{
		cRet = static_cast<unsigned char>(fValue);
	}
	return cRet;
}

} /* anonymous namespace */

namespace HeatmapOverlayPalette
{

namespace {

struct CPaletteEntry
{
	unsigned char unR;
	unsigned char unG;
	unsigned char unB;
	const char*   pszName;
};

const CPaletteEntry kEntries[] = {
	{ 255, 64, 64, "red" },
	{ 64, 200, 64, "green" },
	{ 64, 128, 255, "blue" },
	{ 255, 180, 32, "orange" },
	{ 32, 220, 220, "cyan" },
	{ 220, 64, 220, "magenta" },
	{ 240, 220, 48, "yellow" },
	{ 180, 120, 64, "brown" },
};
const size_t kEntryCount = sizeof(kEntries) / sizeof(kEntries[0]);

} /* anonymous namespace */

size_t Count()
{
	return kEntryCount;
}

void ColorAt(size_t nIndex, unsigned char* pR, unsigned char* pG, unsigned char* pB)
{
	if (NULL == pR || NULL == pG || NULL == pB || 0 == kEntryCount)
	{
		return;
	}
	const CPaletteEntry& entry = kEntries[nIndex % kEntryCount];
	*pR = entry.unR;
	*pG = entry.unG;
	*pB = entry.unB;
}

const char* NameAt(size_t nIndex)
{
	const char* pszName = "";
	if (0 != kEntryCount)
	{
		pszName = kEntries[nIndex % kEntryCount].pszName;
	}
	return pszName;
}

} /* namespace HeatmapOverlayPalette */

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

void ImagePreviewViewer::SetOnHeatmapMotion(HeatmapMotionCallback fn)
{
	m_fnOnHeatmapMotion = std::move(fn);
}

void ImagePreviewViewer::SetActiveHeatmap(const CSpatialHeatmap& rHeatmap)
{
	std::vector<CHeatmapOverlayLayer> Layers;
	if (rHeatmap.HasData())
	{
		CHeatmapOverlayLayer layer;
		layer.Heatmap = rHeatmap;
		HeatmapOverlayPalette::ColorAt(0, &layer.unR, &layer.unG, &layer.unB);
		Layers.push_back(layer);
	}
	SetActiveHeatmaps(Layers);
}

void ImagePreviewViewer::SetActiveHeatmaps(const std::vector<CHeatmapOverlayLayer>& rLayers)
{
	m_ActiveHeatmaps = rLayers;
	m_bRepaintOverlayOnly = false;
	Refresh(false);
}

void ImagePreviewViewer::ShowTagHeatmaps(const std::vector<CTagHeatmapOverlay>& rOverlays)
{
	std::vector<CHeatmapOverlayLayer> Layers;
	std::ostringstream oss;
	for (size_t i = 0; i < rOverlays.size(); ++i)
	{
		CHeatmapOverlayLayer layer;
		layer.Heatmap = rOverlays[i].Heatmap;
		HeatmapOverlayPalette::ColorAt(i, &layer.unR, &layer.unG, &layer.unB);
		Layers.push_back(layer);

		if (0 != i)
		{
			oss << ", ";
		}
		oss << rOverlays[i].sTag << " (" << HeatmapOverlayPalette::NameAt(i) << ")";
	}

	SetActiveHeatmaps(Layers);
	if (Layers.empty())
	{
		UnsetToolTip();
	}
	else
	{
		SetToolTip(wxString::FromUTF8(oss.str().c_str()));
	}
}

void ImagePreviewViewer::ClearActiveHeatmap()
{
	m_ActiveHeatmaps.clear();
	m_bRepaintOverlayOnly = false;
	Refresh(false);
}

bool ImagePreviewViewer::HasActiveHeatmap() const
{
	bool bHas = false;
	for (size_t i = 0; i < m_ActiveHeatmaps.size(); ++i)
	{
		if (m_ActiveHeatmaps[i].Heatmap.HasData())
		{
			bHas = true;
			break;
		}
	}
	return bHas;
}

ImageLayout::ScaledImageLayout ImagePreviewViewer::GetImageDrawLayout() const
{
	ImageLayout::ScaledImageLayout Layout;
	Layout.nDrawX = m_nImageDrawX;
	Layout.nDrawY = m_nImageDrawY;
	Layout.nDrawW = m_nCachedDrawW;
	Layout.nDrawH = m_nCachedDrawH;
	return Layout;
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

void ImagePreviewViewer::RenderHeatmapOverlay(wxDC& dc)
{
	if (!HasActiveHeatmap() || !m_image.IsOk()
		|| m_nCachedDrawW < 1 || m_nCachedDrawH < 1)
	{
		return;
	}

	wxImage Overlay(m_nCachedDrawW, m_nCachedDrawH, true);
	if (!Overlay.HasAlpha())
	{
		Overlay.InitAlpha();
	}

	// TODO: I find the blending of the bitmaps makes for a hard to read heatmap, hard to distinguish between different heatmaps.
	ImageLayout::ScaledImageLayout DrawLayout = GetImageDrawLayout();
	for (int nY = 0; nY < m_nCachedDrawH; ++nY)
	{
		for (int nX = 0; nX < m_nCachedDrawW; ++nX)
		{
			float fAccR = 0.0f;
			float fAccG = 0.0f;
			float fAccB = 0.0f;
			float fWeightSum = 0.0f;
			float fPeak = 0.0f;

			for (size_t i = 0; i < m_ActiveHeatmaps.size(); ++i)
			{
				const CHeatmapOverlayLayer& layer = m_ActiveHeatmaps[i];
				if (!layer.Heatmap.HasData())
				{
					continue;
				}
				float fValue = 0.0f;
				if (!ImageHeatmapLayout::SampleHeatmapAtDrawPoint(
						layer.Heatmap,
						DrawLayout,
						DrawLayout.nDrawX + nX,
						DrawLayout.nDrawY + nY,
						&fValue)
					|| fValue < kHeatmapPaintMinValue)
				{
					continue;
				}
				fAccR += static_cast<float>(layer.unR) * fValue;
				fAccG += static_cast<float>(layer.unG) * fValue;
				fAccB += static_cast<float>(layer.unB) * fValue;
				fWeightSum += fValue;
				if (fValue > fPeak)
				{
					fPeak = fValue;
				}
			}

			if (fWeightSum < kHeatmapPaintMinValue)
			{
				Overlay.SetRGB(nX, nY, 0, 0, 0);
				Overlay.SetAlpha(nX, nY, 0);
			}
			else
			{
				Overlay.SetRGB(
					nX,
					nY,
					ClampToByte(fAccR / fWeightSum),
					ClampToByte(fAccG / fWeightSum),
					ClampToByte(fAccB / fWeightSum));
				Overlay.SetAlpha(
					nX,
					nY,
					ClampToByte(fPeak * static_cast<float>(kHeatmapOverlayAlpha)));
			}
		}
	}

	const wxBitmap OverlayBmp(Overlay);
	dc.DrawBitmap(OverlayBmp, m_nImageDrawX, m_nImageDrawY, true);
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
	RenderHeatmapOverlay(dc);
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

	if (m_fnOnHeatmapMotion)
	{
		const ImageLayout::ScaledImageLayout Layout = GetImageDrawLayout();
		const bool bInside =
			rEvent.GetX() >= Layout.nDrawX
			&& rEvent.GetY() >= Layout.nDrawY
			&& rEvent.GetX() < Layout.nDrawX + Layout.nDrawW
			&& rEvent.GetY() < Layout.nDrawY + Layout.nDrawH;
		m_fnOnHeatmapMotion(rEvent.GetX(), rEvent.GetY(), bInside);
	}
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
	if (m_fnOnHeatmapMotion)
	{
		m_fnOnHeatmapMotion(-1, -1, false);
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
