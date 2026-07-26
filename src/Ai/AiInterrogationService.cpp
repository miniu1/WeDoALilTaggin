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
	const std::vector<IAiModelBackend*>& rBackends,
	File*                                pFile) const
{
	CInterrogateImageResult result;
	if (NULL == pFile)
	{
		return result;
	}

	const InterrogateBackend backend = m_rConfig.InterrogateBackendMode();
	std::vector<CInterrogateImageResult> modelResults;
	modelResults.resize(rBackends.size());

	for (size_t i = 0; i < rBackends.size(); ++i)
	{
		IAiModelBackend* const pBackend = rBackends[i];
		if (NULL == pBackend)
		{
			continue;
		}

		IAiModelInterrogationBackend* const pInterrogation = pBackend->Interrogation();
		if (NULL == pInterrogation)
		{
			continue;
		}

		const bool bPrimary = (EAiBackendRole::Primary == pBackend->Role());
		const bool bRun =
			(InterrogateBackend::Both == backend)
			|| (InterrogateBackend::DanbooruOnly == backend && bPrimary)
			|| (InterrogateBackend::ClipOnly == backend && !bPrimary);

		if (bRun)
		{
			modelResults[i] = pInterrogation->Interrogate(pFile);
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
		result.suggestions = MergeTagSuggestions(rBackends, modelResults);
	}

	return result;
}
