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

Rect ComputeMaximizeButtonRect(
	int nClientW,
	int nClientH,
	int nButtonSizePx,
	int nMarginPx);

bool RectContains(const Rect& rRect, const Point& rPoint);

} /* namespace ImageLayout */

#endif
