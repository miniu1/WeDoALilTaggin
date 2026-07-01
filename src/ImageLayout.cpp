#include "ImageLayout.h"

namespace ImageLayout {

ScaledImageLayout ComputeScaledImageLayout(
	int nClientW,
	int nClientH,
	int nImageW,
	int nImageH)
{
	ScaledImageLayout Layout;
	Layout.nDrawW = 0;
	Layout.nDrawH = 0;
	Layout.nDrawX = 0;
	Layout.nDrawY = 0;

	if (nClientW < 1 || nClientH < 1 || nImageW < 1 || nImageH < 1)
	{
		return Layout;
	}

	const double dScaleW = static_cast<double>(nClientW) / static_cast<double>(nImageW);
	const double dScaleH = static_cast<double>(nClientH) / static_cast<double>(nImageH);
	const double dScale = (dScaleW < dScaleH) ? dScaleW : dScaleH;

	int nDrawW = static_cast<int>(static_cast<double>(nImageW) * dScale + 0.5);
	int nDrawH = static_cast<int>(static_cast<double>(nImageH) * dScale + 0.5);
	if (nDrawW < 1)
	{
		nDrawW = 1;
	}
	if (nDrawH < 1)
	{
		nDrawH = 1;
	}
	if (nDrawW > nClientW)
	{
		nDrawW = nClientW;
	}
	if (nDrawH > nClientH)
	{
		nDrawH = nClientH;
	}

	Layout.nDrawW = nDrawW;
	Layout.nDrawH = nDrawH;
	Layout.nDrawX = (nClientW - nDrawW) / 2;
	Layout.nDrawY = (nClientH - nDrawH) / 2;
	return Layout;
}

Rect ComputeMaximizeButtonRect(
	int nClientW,
	int nClientH,
	int nButtonSizePx,
	int nMarginPx)
{
	Rect ButtonRect;
	ButtonRect.nWidth = nButtonSizePx;
	ButtonRect.nHeight = nButtonSizePx;
	ButtonRect.nX = nClientW - nButtonSizePx - nMarginPx;
	ButtonRect.nY = nMarginPx;
	if (ButtonRect.nX < 0)
	{
		ButtonRect.nX = 0;
	}
	if (ButtonRect.nY < 0)
	{
		ButtonRect.nY = 0;
	}
	return ButtonRect;
}

bool RectContains(const Rect& rRect, const Point& rPoint)
{
	return rPoint.nX >= rRect.nX
		&& rPoint.nY >= rRect.nY
		&& rPoint.nX < rRect.nX + rRect.nWidth
		&& rPoint.nY < rRect.nY + rRect.nHeight;
}

} /* namespace ImageLayout */
