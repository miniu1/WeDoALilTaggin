#ifndef IMAGE_PREVIEW_VIEWER_H
#define IMAGE_PREVIEW_VIEWER_H

#include "Ai/InterrogationTypes.h"
#include "ImageHeatmapLayout.h"
#include "ImageLayout.h"
#include "ImageViewer.h"

#include <functional>
#include <vector>

/* One CAM grid tinted for multi-tag image hover. */
struct CHeatmapOverlayLayer
{
	CSpatialHeatmap Heatmap;
	unsigned char   unR;
	unsigned char   unG;
	unsigned char   unB;

	CHeatmapOverlayLayer()
		: unR(255),
		  unG(64),
		  unB(64)
	{
	}
};

namespace HeatmapOverlayPalette
{
size_t Count();
void ColorAt(size_t nIndex, unsigned char* pR, unsigned char* pG, unsigned char* pB);
const char* NameAt(size_t nIndex);
} /* namespace HeatmapOverlayPalette */

/* ========================================================================= */
/* ========================== ImagePreviewViewer =========================== */
/* ========================================================================= */
/* ImageViewer with a maximize affordance in the top-right corner. Used only
   inside ImagePreviewPanel so catalog thumbnails stay on plain ImageViewer. */
class ImagePreviewViewer : public ImageViewer
{
	DECLARE_DYNAMIC_CLASS(ImagePreviewViewer);

public:
	using MaximizeCallback = std::function<void()>;
	using HeatmapMotionCallback = std::function<void(int nClientX, int nClientY, bool bInsideImage)>;

	ImagePreviewViewer(wxWindow* pParent);
	ImagePreviewViewer();

	void SetOnMaximize(MaximizeCallback fn);
	bool HitTestMaximize(const wxPoint& ptClient) const;

	/* Single-layer overlay (palette color 0 / red). */
	void SetActiveHeatmap(const CSpatialHeatmap& rHeatmap);
	/* Multi-layer overlay; each layer uses its own RGB tint. */
	void SetActiveHeatmaps(const std::vector<CHeatmapOverlayLayer>& rLayers);
	/* Paint each tag in palette order and list "tag (color)" in the tooltip.
	   Empty input clears both. */
	void ShowTagHeatmaps(const std::vector<CTagHeatmapOverlay>& rOverlays);
	void ClearActiveHeatmap();
	bool HasActiveHeatmap() const;

	ImageLayout::ScaledImageLayout GetImageDrawLayout() const;

	void SetOnHeatmapMotion(HeatmapMotionCallback fn);

	void ApplyTheme() override;

private:
	void PaintEvent(wxPaintEvent& event);
	void OnMouseMotion(wxMouseEvent& rEvent);
	void OnMouseLeave(wxMouseEvent& rEvent);
	void OnMouseLeftDown(wxMouseEvent& rEvent);
	void OnMouseLeftUp(wxMouseEvent& rEvent);

	void RefreshMaximizeOverlay();
	void PaintMaximizeOverlayOnly(wxDC& dc, const wxRect& rButtonRect);
	void RenderMaximizeOverlay(wxDC& dc, int nWidth, int nHeight);
	void RenderHeatmapOverlay(wxDC& dc);
	wxRect GetMaximizeButtonRect(int nWidth, int nHeight) const;
	void ReleaseMouseCaptureIfHeld();

	bool                                 m_bRepaintOverlayOnly;
	bool                                 m_bMaximizeHovered;
	bool                                 m_bMaximizePressed;
	MaximizeCallback                     m_fnOnMaximize;
	HeatmapMotionCallback                m_fnOnHeatmapMotion;
	std::vector<CHeatmapOverlayLayer>    m_ActiveHeatmaps;

	DECLARE_EVENT_TABLE();
};

#endif
