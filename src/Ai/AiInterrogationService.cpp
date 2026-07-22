#include "Ai/AiInterrogationService.h"

#include "Ai/AiSuggestionMerger.h"
#include "Ai/IAiConfigStore.h"

#include <algorithm>

namespace {

bool SuggestionScoreGreater(const CTagSuggestion& a, const CTagSuggestion& b)
{
	return a.fScore > b.fScore;
}

} /* anonymous namespace */

CAiInterrogationService::CAiInterrogationService(IAiConfigStore& rConfig)
	: m_rConfig(rConfig)
{
}

CInterrogateImageResult CAiInterrogationService::Interrogate(
	const std::vector<ITagSuggestionAiModel*>& rModels,
	File*                                      pFile) const
{
	CInterrogateImageResult result;
	if (NULL == pFile)
	{
		return result;
	}

	const InterrogateBackend backend = m_rConfig.InterrogateBackendMode();
	std::vector<CInterrogateImageResult> modelResults;
	modelResults.resize(rModels.size());

	for (size_t i = 0; i < rModels.size(); ++i)
	{
		ITagSuggestionAiModel* const pModel = rModels[i];
		if (NULL == pModel)
		{
			continue;
		}

		const bool bPrimary = (EInterrogationSource::Primary == pModel->Source());
		const bool bRun =
			(InterrogateBackend::Both == backend)
			|| (InterrogateBackend::DanbooruOnly == backend && bPrimary)
			|| (InterrogateBackend::ClipOnly == backend && !bPrimary);

		if (bRun)
		{
			modelResults[i] = pModel->Interrogate(pFile);
			if (modelResults[i].fDebugThreshold > result.fDebugThreshold)
			{
				result.fDebugThreshold = modelResults[i].fDebugThreshold;
			}
			for (size_t d = 0; d < modelResults[i].belowThresholdDebug.size(); ++d)
			{
				result.belowThresholdDebug.push_back(
					modelResults[i].belowThresholdDebug[d]);
			}
		}
	}

	if (InterrogateBackend::DanbooruOnly == backend
		|| InterrogateBackend::ClipOnly == backend)
	{
		for (size_t i = 0; i < modelResults.size(); ++i)
		{
			for (size_t s = 0; s < modelResults[i].suggestions.size(); ++s)
			{
				result.suggestions.push_back(modelResults[i].suggestions[s]);
			}
		}
		std::sort(result.suggestions.begin(), result.suggestions.end(), SuggestionScoreGreater);
	}
	else
	{
		result.suggestions = MergeTagSuggestions(rModels, modelResults);
	}

	return result;
}
