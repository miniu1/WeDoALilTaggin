#include "Ai/ClipSuggestionModel.h"

#include "Ai/AiTypeAdapters.h"
#include "ClipInterrogator.h"
#include "DeepDanbooruConfig.h"

EInterrogationSource CClipSuggestionModel::Source() const
{
	return EInterrogationSource::Secondary;
}

std::string CClipSuggestionModel::Id() const
{
	return "clip";
}

CInterrogateImageResult CClipSuggestionModel::Interrogate(File* pFile)
{
	CInterrogateImageResult result;
	std::vector<DeepDanbooruTagSuggestion> below;
	const std::vector<DeepDanbooruTagSuggestion> raw =
		Clip::InterrogateImageEx(pFile, &below);
	result.suggestions = AiTypeAdapters::ToNeutral(raw);
	result.belowThresholdDebug = AiTypeAdapters::ToNeutral(below);

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	if (cfg.ClipInterrogateDebug() && !below.empty())
	{
		result.fDebugThreshold = cfg.ClipThreshold();
	}
	else
	{
		result.fDebugThreshold = 0.0f;
	}
	return result;
}

bool CClipSuggestionModel::OwnsTag(const std::string& sTag) const
{
	return DeepDanbooruConfig::instance().IsExpandedTag(sTag);
}
