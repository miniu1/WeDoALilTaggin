#ifndef AI_TYPE_ADAPTERS_H
#define AI_TYPE_ADAPTERS_H

#include "Ai/AiTrainingTypes.h"
#include "Ai/InterrogationTypes.h"
#include "ClipInterrogator.h"
#include "DeepDanbooru.h"

#include <string>
#include <vector>

/* DD/CLIP ↔ provider-neutral conversions (implementation-only header). */

namespace AiTypeAdapters
{

EInterrogationSource SourceFromString(const std::string& sSource);
std::string          SourceToString(EInterrogationSource eSource);

CTagSuggestion             ToNeutral(const DeepDanbooruTagSuggestion& rIn);
DeepDanbooruTagSuggestion  FromNeutral(const CTagSuggestion& rIn);

CInterrogateImageResult ToNeutral(const InterrogateImageResult& rIn);
InterrogateImageResult  FromNeutral(const CInterrogateImageResult& rIn);

std::vector<CTagSuggestion>            ToNeutral(
	const std::vector<DeepDanbooruTagSuggestion>& rIn);
std::vector<DeepDanbooruTagSuggestion> FromNeutral(
	const std::vector<CTagSuggestion>& rIn);

CAiTrainParams         ToNeutral(const DeepDanbooruTrainParams& rIn);
DeepDanbooruTrainParams FromNeutral(const CAiTrainParams& rIn);

CAiTrainPreview         ToNeutral(const DeepDanbooruTrainPreview& rIn);
DeepDanbooruTrainPreview FromNeutral(const CAiTrainPreview& rIn);

CAiSecondaryTrainPreview ToNeutral(const Clip::TrainLoraPreview& rIn);
Clip::TrainLoraPreview   FromNeutral(const CAiSecondaryTrainPreview& rIn);

} /* namespace AiTypeAdapters */

#endif
