#include "ImageHeatmapLayout.h"

namespace ImageHeatmapLayout {

namespace {

float Clampf(float fValue, float fMin, float fMax)
{
	float fRet = fValue;
	if (fRet < fMin)
	{
		fRet = fMin;
	}
	else if (fRet > fMax)
	{
		fRet = fMax;
	}
	return fRet;
}

} /* anonymous namespace */

float SampleHeatmapNormalized(
	const CSpatialHeatmap& rHeatmap,
	float                  fNormX,
	float                  fNormY)
{
	float fRet = 0.0f;
	if (rHeatmap.HasData())
	{
		const float fX = Clampf(fNormX, 0.0f, 1.0f) * static_cast<float>(rHeatmap.unWidth - 1);
		const float fY = Clampf(fNormY, 0.0f, 1.0f) * static_cast<float>(rHeatmap.unHeight - 1);
		const int nX0 = static_cast<int>(fX);
		const int nY0 = static_cast<int>(fY);
		int nX1 = nX0 + 1;
		int nY1 = nY0 + 1;
		if (nX1 >= static_cast<int>(rHeatmap.unWidth))
		{
			nX1 = static_cast<int>(rHeatmap.unWidth) - 1;
		}
		if (nY1 >= static_cast<int>(rHeatmap.unHeight))
		{
			nY1 = static_cast<int>(rHeatmap.unHeight) - 1;
		}
		const float fTx = fX - static_cast<float>(nX0);
		const float fTy = fY - static_cast<float>(nY0);
		const size_t nW = static_cast<size_t>(rHeatmap.unWidth);
		const float f00 = rHeatmap.Heatmap[static_cast<size_t>(nY0) * nW + static_cast<size_t>(nX0)];
		const float f10 = rHeatmap.Heatmap[static_cast<size_t>(nY0) * nW + static_cast<size_t>(nX1)];
		const float f01 = rHeatmap.Heatmap[static_cast<size_t>(nY1) * nW + static_cast<size_t>(nX0)];
		const float f11 = rHeatmap.Heatmap[static_cast<size_t>(nY1) * nW + static_cast<size_t>(nX1)];
		const float fTop = f00 + (f10 - f00) * fTx;
		const float fBot = f01 + (f11 - f01) * fTx;
		fRet = fTop + (fBot - fTop) * fTy;
	}
	return fRet;
}

bool DrawPointToImageUV(
	const ImageLayout::ScaledImageLayout& rDraw,
	int                                   nClientX,
	int                                   nClientY,
	float*                                pfOutU,
	float*                                pfOutV)
{
	bool bOk = false;
	if (NULL != pfOutU
		&& NULL != pfOutV
		&& rDraw.nDrawW > 0
		&& rDraw.nDrawH > 0
		&& nClientX >= rDraw.nDrawX
		&& nClientY >= rDraw.nDrawY
		&& nClientX < rDraw.nDrawX + rDraw.nDrawW
		&& nClientY < rDraw.nDrawY + rDraw.nDrawH)
	{
		*pfOutU =
			static_cast<float>(nClientX - rDraw.nDrawX) / static_cast<float>(rDraw.nDrawW);
		*pfOutV =
			static_cast<float>(nClientY - rDraw.nDrawY) / static_cast<float>(rDraw.nDrawH);
		bOk = true;
	}
	return bOk;
}

bool SampleHeatmapAtImageUV(
	const CSpatialHeatmap& rHeatmap,
	float                  fImageU,
	float                  fImageV,
	float*                 pfOutValue)
{
	bool bOk = false;
	if (NULL != pfOutValue && rHeatmap.HasData())
	{
		float fNormX = fImageU;
		float fNormY = fImageV;
		if (rHeatmap.Meta.IsValid())
		{
			/* Map image coords through content rect inside model canvas,
			   then into the full-canvas heatmap (which spans the model tensor). */
			fNormX =
				(static_cast<float>(rHeatmap.Meta.unContentX)
					+ fImageU * static_cast<float>(rHeatmap.Meta.unContentWidth))
				/ static_cast<float>(rHeatmap.Meta.unModelWidth);
			fNormY =
				(static_cast<float>(rHeatmap.Meta.unContentY)
					+ fImageV * static_cast<float>(rHeatmap.Meta.unContentHeight))
				/ static_cast<float>(rHeatmap.Meta.unModelHeight);
		}

		*pfOutValue = SampleHeatmapNormalized(rHeatmap, fNormX, fNormY);
		bOk = true;
	}
	return bOk;
}

bool SampleHeatmapAtDrawPoint(
	const CSpatialHeatmap&                rHeatmap,
	const ImageLayout::ScaledImageLayout& rDraw,
	int                                   nClientX,
	int                                   nClientY,
	float*                                pfOutValue)
{
	float fImageU = 0.0f;
	float fImageV = 0.0f;
	return DrawPointToImageUV(rDraw, nClientX, nClientY, &fImageU, &fImageV)
		&& SampleHeatmapAtImageUV(rHeatmap, fImageU, fImageV, pfOutValue);
}

} /* namespace ImageHeatmapLayout */
