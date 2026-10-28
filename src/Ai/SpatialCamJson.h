#ifndef AI_SPATIAL_CAM_JSON_H
#define AI_SPATIAL_CAM_JSON_H

#include "Ai/InterrogationTypes.h"
#include "DeepDanbooru.h"

#include <string>
#include <vector>

/* Parse Taggin DD CAM sidecar JSON into suggestions / localizations. */
namespace SpatialCamJson
{

bool ParseEvaluateJson(
	const std::string&                       sJson,
	std::vector<DeepDanbooruTagSuggestion>&  rOutSuggestions,
	CSpatialMeta*                            pOutMeta);

bool ParseLocalizeJson(
	const std::string&            sJson,
	CLocalizeTagsResult&          rOut);

bool HeatmapHasData(const CSpatialHeatmap& rHeatmap);

} /* namespace SpatialCamJson */

#endif
