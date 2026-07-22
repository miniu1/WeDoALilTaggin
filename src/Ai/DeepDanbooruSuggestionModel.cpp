#include "Ai/DeepDanbooruSuggestionModel.h"

#include "Ai/AiTypeAdapters.h"
#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"

EInterrogationSource CDeepDanbooruSuggestionModel::Source() const
{
	return EInterrogationSource::Primary;
}

std::string CDeepDanbooruSuggestionModel::Id() const
{
	return "deepdanbooru";
}

CInterrogateImageResult CDeepDanbooruSuggestionModel::Interrogate(File* pFile)
{
	/* Return all DD scores; hybrid merge filters via OwnsTag. Primary-only
	   mode preserves legacy behavior of including expanded-vocab hits. */
	CInterrogateImageResult result;
	result.suggestions =
		AiTypeAdapters::ToNeutral(DeepDanbooruInterrogateDanbooru(pFile));
	result.fDebugThreshold = 0.0f;
	return result;
}

bool CDeepDanbooruSuggestionModel::OwnsTag(const std::string& sTag) const
{
	return !DeepDanbooruConfig::instance().IsExpandedTag(sTag);
}
