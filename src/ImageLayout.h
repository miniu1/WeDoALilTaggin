#ifndef IMAGE_LAYOUT_H
#define IMAGE_LAYOUT_H

/* ========================================================================= */
/* ============================== ImageLayout ============================== */
/* ========================================================================= */
/* Pure layout helpers for fitting an image inside a client rect and placing
   the maximize affordance. Kept free of wxWidgets so they can be unit-tested
   without initializing the GUI toolkit. */
namespace ImageLayout {

struct Point
{
	int nX;
	int nY;
};

struct Rect
{
	int nX;
	int nY;
	int nWidth;
	int nHeight;
};

struct ScaledImageLayout
{
	int nDrawW;
	int nDrawH;
	int nDrawX;
	int nDrawY;
};

ScaledImageLayout ComputeScaledImageLayout(
	int nClientW,
	int nClientH,
	int nImageW,
	int nImageH);

/* Zoom relative to fit-to-client (1.0 = fitted). Pan offsets are in client
   pixels added after centering the zoomed draw rect. */
ScaledImageLayout ComputeZoomedImageLayout(
	int nClientW,
	int nClientH,
	int nImageW,
	int nImageH,
	double dZoomFactor,
	int nPanX,
	int nPanY);

/* Keep at least nMarginPx of the image inside the client on each axis. */
Point ClampPanOffset(
	int nClientW,
	int nClientH,
	int nDrawW,
	int nDrawH,
	int nPanX,
	int nPanY,
	int nMarginPx);

/* Recompute pan so the client focus point maps to the same image point after
   a zoom change (wheel-zoom-toward-cursor). */
Point AdjustPanForZoomAtPoint(
	int nClientW,
	int nClientH,
	int nImageW,
	int nImageH,
	double dOldZoom,
	double dNewZoom,
	int nOldPanX,
	int nOldPanY,
	int nFocusClientX,
	int nFocusClientY);

double ClampZoomFactor(double dZoomFactor, double dMinZoom, double dMaxZoom);

Rect ComputeMaximizeButtonRect(
	int nClientW,
	int nClientH,
	int nButtonSizePx,
	int nMarginPx);

bool RectContains(const Rect& rRect, const Point& rPoint);

} /* namespace ImageLayout */

#endif
