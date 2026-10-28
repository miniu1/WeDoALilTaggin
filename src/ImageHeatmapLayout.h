#ifndef IMAGE_HEATMAP_LAYOUT_H
#define IMAGE_HEATMAP_LAYOUT_H

#include "Ai/InterrogationTypes.h"
#include "ImageLayout.h"

#include <string>

/* A tag's heatmap to paint on the preview; views assign the tint. */
struct CTagHeatmapOverlay
{
	std::string     sTag;
	CSpatialHeatmap Heatmap;
};

/* Map CAM grids (model canvas) onto preview draw rects. */
namespace ImageHeatmapLayout {

/* 
 * U and V are basically X and Y but are normalized to the image size. Meaning, U and V are in the range [0,1].
 * @brief Convert a client point to [0,1] coords within the displayed image.
 * @param rDraw The draw rect of the image.
 * @param nClientX The x coordinate of the client point.
 * @param nClientY The y coordinate of the client point.
 * @param pfOutU The output u coordinate.
 * @param pfOutV The output v coordinate.
 * @return True if the point is inside the draw rect, false otherwise.
 */
bool DrawPointToImageUV(
	const ImageLayout::ScaledImageLayout& rDraw,
	int                                   nClientX,
	int                                   nClientY,
	float*                                pfOutU,
	float*                                pfOutV);

/* Sample heatmap at [0,1] coords of the displayed image (mapped through
   spatial_meta's content rect when present). Returns false if invalid. */
bool SampleHeatmapAtImageUV(
	const CSpatialHeatmap& rHeatmap,
	float                  fImageU,
	float                  fImageV,
	float*                 pfOutValue);

/* Sample heatmap at a point in the displayed image draw rect.
   Returns false if outside content / invalid. */
bool SampleHeatmapAtDrawPoint(
	const CSpatialHeatmap&           rHeatmap,
	const ImageLayout::ScaledImageLayout& rDraw,
	int                              nClientX,
	int                              nClientY,
	float*                           pfOutValue);

/* Bilinear sample of heatmap in [0,1] normalized content coords. */
float SampleHeatmapNormalized(
	const CSpatialHeatmap& rHeatmap,
	float                  fNormX,
	float                  fNormY);

} /* namespace ImageHeatmapLayout */

#endif
