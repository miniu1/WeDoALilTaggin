#include "ImageLayout.h"

namespace ImageLayout {

namespace {

ScaledImageLayout MakeEmptyLayout()
{
	ScaledImageLayout Layout;
	Layout.nDrawW = 0;
	Layout.nDrawH = 0;
	Layout.nDrawX = 0;
	Layout.nDrawY = 0;
	return Layout;
}

int ClampPositiveDrawSize(int nSize)
{
	int nRet = nSize;
	if (nRet < 1)
	{
		nRet = 1;
	}
	return nRet;
}

} /* anonymous namespace */

ScaledImageLayout ComputeScaledImageLayout(
	int nClientW,
	int nClientH,
	int nImageW,
	int nImageH)
{
	ScaledImageLayout Layout = MakeEmptyLayout();

	if (nClientW < 1 || nClientH < 1 || nImageW < 1 || nImageH < 1)
	{
		return Layout;
	}

	const double dScaleW = static_cast<double>(nClientW) / static_cast<double>(nImageW);
	const double dScaleH = static_cast<double>(nClientH) / static_cast<double>(nImageH);
	const double dScale = (dScaleW < dScaleH) ? dScaleW : dScaleH;

	int nDrawW = ClampPositiveDrawSize(
		static_cast<int>(static_cast<double>(nImageW) * dScale + 0.5));
	int nDrawH = ClampPositiveDrawSize(
		static_cast<int>(static_cast<double>(nImageH) * dScale + 0.5));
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

ScaledImageLayout ComputeZoomedImageLayout(
	int nClientW,
	int nClientH,
	int nImageW,
	int nImageH,
	double dZoomFactor,
	int nPanX,
	int nPanY)
{
	ScaledImageLayout Layout = MakeEmptyLayout();

	if (nClientW < 1 || nClientH < 1 || nImageW < 1 || nImageH < 1)
	{
		return Layout;
	}

	const ScaledImageLayout FitLayout =
		ComputeScaledImageLayout(nClientW, nClientH, nImageW, nImageH);
	if (FitLayout.nDrawW < 1 || FitLayout.nDrawH < 1)
	{
		return Layout;
	}

	double dZoom = dZoomFactor;
	if (dZoom < 1.0)
	{
		dZoom = 1.0;
	}

	const int nDrawW = ClampPositiveDrawSize(
		static_cast<int>(static_cast<double>(FitLayout.nDrawW) * dZoom + 0.5));
	const int nDrawH = ClampPositiveDrawSize(
		static_cast<int>(static_cast<double>(FitLayout.nDrawH) * dZoom + 0.5));

	Layout.nDrawW = nDrawW;
	Layout.nDrawH = nDrawH;
	Layout.nDrawX = (nClientW - nDrawW) / 2 + nPanX;
	Layout.nDrawY = (nClientH - nDrawH) / 2 + nPanY;
	return Layout;
}

Point ClampPanOffset(
	int nClientW,
	int nClientH,
	int nDrawW,
	int nDrawH,
	int nPanX,
	int nPanY,
	int nMarginPx)
{
	Point Pan;
	Pan.nX = nPanX;
	Pan.nY = nPanY;

	const int nMargin = (nMarginPx < 0) ? 0 : nMarginPx;
	const int nCenterX = (nClientW - nDrawW) / 2;
	const int nCenterY = (nClientH - nDrawH) / 2;

	int nMinPanX = 0;
	int nMaxPanX = 0;
	if (nDrawW <= nClientW)
	{
		nMinPanX = -nCenterX;
		nMaxPanX = nClientW - nDrawW - nCenterX;
	}
	else
	{
		nMinPanX = nClientW - nDrawW - nCenterX + nMargin;
		nMaxPanX = -nCenterX - nMargin;
	}

	int nMinPanY = 0;
	int nMaxPanY = 0;
	if (nDrawH <= nClientH)
	{
		nMinPanY = -nCenterY;
		nMaxPanY = nClientH - nDrawH - nCenterY;
	}
	else
	{
		nMinPanY = nClientH - nDrawH - nCenterY + nMargin;
		nMaxPanY = -nCenterY - nMargin;
	}

	if (nMinPanX > nMaxPanX)
	{
		const int nTmp = nMinPanX;
		nMinPanX = nMaxPanX;
		nMaxPanX = nTmp;
	}
	if (nMinPanY > nMaxPanY)
	{
		const int nTmp = nMinPanY;
		nMinPanY = nMaxPanY;
		nMaxPanY = nTmp;
	}

	if (Pan.nX < nMinPanX)
	{
		Pan.nX = nMinPanX;
	}
	else if (Pan.nX > nMaxPanX)
	{
		Pan.nX = nMaxPanX;
	}

	if (Pan.nY < nMinPanY)
	{
		Pan.nY = nMinPanY;
	}
	else if (Pan.nY > nMaxPanY)
	{
		Pan.nY = nMaxPanY;
	}

	return Pan;
}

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
	int nFocusClientY)
{
	Point Pan;
	Pan.nX = nOldPanX;
	Pan.nY = nOldPanY;

	const ScaledImageLayout OldLayout = ComputeZoomedImageLayout(
		nClientW,
		nClientH,
		nImageW,
		nImageH,
		dOldZoom,
		nOldPanX,
		nOldPanY);
	if (OldLayout.nDrawW < 1 || OldLayout.nDrawH < 1)
	{
		return Pan;
	}

	const double dRelX =
		static_cast<double>(nFocusClientX - OldLayout.nDrawX)
		/ static_cast<double>(OldLayout.nDrawW);
	const double dRelY =
		static_cast<double>(nFocusClientY - OldLayout.nDrawY)
		/ static_cast<double>(OldLayout.nDrawH);

	const ScaledImageLayout NewCentered = ComputeZoomedImageLayout(
		nClientW,
		nClientH,
		nImageW,
		nImageH,
		dNewZoom,
		0,
		0);
	if (NewCentered.nDrawW < 1 || NewCentered.nDrawH < 1)
	{
		return Pan;
	}

	const int nTargetX = NewCentered.nDrawX
		+ static_cast<int>(dRelX * static_cast<double>(NewCentered.nDrawW) + 0.5);
	const int nTargetY = NewCentered.nDrawY
		+ static_cast<int>(dRelY * static_cast<double>(NewCentered.nDrawH) + 0.5);

	Pan.nX = nFocusClientX - nTargetX;
	Pan.nY = nFocusClientY - nTargetY;
	return Pan;
}

double ClampZoomFactor(double dZoomFactor, double dMinZoom, double dMaxZoom)
{
	double dZoom = dZoomFactor;
	if (dZoom < dMinZoom)
	{
		dZoom = dMinZoom;
	}
	else if (dZoom > dMaxZoom)
	{
		dZoom = dMaxZoom;
	}
	return dZoom;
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
