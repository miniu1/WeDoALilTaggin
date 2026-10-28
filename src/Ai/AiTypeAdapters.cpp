#include "Ai/AiTypeAdapters.h"

namespace AiTypeAdapters
{

namespace
{

const char* const kSourcePrimary = "danbooru";

} /* anonymous namespace */

EInterrogationSource SourceFromString(const std::string& sSource)
{
	return InterrogationSourceFromString(sSource);
}

std::string SourceToString(EInterrogationSource eSource)
{
	return InterrogationSourceToString(eSource);
}

CTagSuggestion ToNeutral(const DeepDanbooruTagSuggestion& rIn)
{
	CTagSuggestion out;
	out.sTag = rIn.sTag;
	out.fScore = rIn.fScore;
	out.eSource = SourceFromString(rIn.sSource.empty() ? kSourcePrimary : rIn.sSource);
	out.Heatmap = rIn.Heatmap;
	return out;
}

DeepDanbooruTagSuggestion FromNeutral(const CTagSuggestion& rIn)
{
	DeepDanbooruTagSuggestion out;
	out.sTag = rIn.sTag;
	out.fScore = rIn.fScore;
	out.sSource = SourceToString(rIn.eSource);
	out.Heatmap = rIn.Heatmap;
	return out;
}

CInterrogateImageResult ToNeutral(const InterrogateImageResult& rIn)
{
	CInterrogateImageResult out;
	out.suggestions = ToNeutral(rIn.suggestions);
	out.belowThresholdDebug = ToNeutral(rIn.clipBelowThreshold);
	out.fDebugThreshold = 0.0f;
	return out;
}

InterrogateImageResult FromNeutral(const CInterrogateImageResult& rIn)
{
	InterrogateImageResult out;
	out.suggestions = FromNeutral(rIn.suggestions);
	out.clipBelowThreshold = FromNeutral(rIn.belowThresholdDebug);
	return out;
}

std::vector<CTagSuggestion> ToNeutral(
	const std::vector<DeepDanbooruTagSuggestion>& rIn)
{
	std::vector<CTagSuggestion> out;
	out.reserve(rIn.size());
	for (size_t i = 0; i < rIn.size(); ++i)
	{
		out.push_back(ToNeutral(rIn[i]));
	}
	return out;
}

std::vector<DeepDanbooruTagSuggestion> FromNeutral(
	const std::vector<CTagSuggestion>& rIn)
{
	std::vector<DeepDanbooruTagSuggestion> out;
	out.reserve(rIn.size());
	for (size_t i = 0; i < rIn.size(); ++i)
	{
		out.push_back(FromNeutral(rIn[i]));
	}
	return out;
}

CAiTrainParams ToNeutral(const DeepDanbooruTrainParams& rIn)
{
	CAiTrainParams out;
	out.nEpochCount = rIn.nEpochCount;
	out.fLearningRate = rIn.fLearningRate;
	out.bBlocked = rIn.bBlocked;
	out.nTrainingDbImages = rIn.nTrainingDbImages;
	out.nMaxEpochCount = rIn.nMaxEpochCount;
	out.bHeadOnly = rIn.bHeadOnly;
	out.bNewImagesOnly = rIn.bNewImagesOnly;
	out.bSkipCheckpoints = rIn.bSkipCheckpoints;
	out.selectedFilePaths = rIn.selectedFilePaths;
	return out;
}

DeepDanbooruTrainParams FromNeutral(const CAiTrainParams& rIn)
{
	DeepDanbooruTrainParams out;
	out.nEpochCount = rIn.nEpochCount;
	out.fLearningRate = rIn.fLearningRate;
	out.bBlocked = rIn.bBlocked;
	out.nTrainingDbImages = rIn.nTrainingDbImages;
	out.nMaxEpochCount = rIn.nMaxEpochCount;
	out.bHeadOnly = rIn.bHeadOnly;
	out.bNewImagesOnly = rIn.bNewImagesOnly;
	out.bSkipCheckpoints = rIn.bSkipCheckpoints;
	out.selectedFilePaths = rIn.selectedFilePaths;
	return out;
}

CAiTrainPreview ToNeutral(const DeepDanbooruTrainPreview& rIn)
{
	return rIn;
}

DeepDanbooruTrainPreview FromNeutral(const CAiTrainPreview& rIn)
{
	return rIn;
}

CAiSecondaryTrainPreview ToNeutral(const Clip::TrainLoraPreview& rIn)
{
	return rIn;
}

Clip::TrainLoraPreview FromNeutral(const CAiSecondaryTrainPreview& rIn)
{
	return rIn;
}

} /* namespace AiTypeAdapters */
