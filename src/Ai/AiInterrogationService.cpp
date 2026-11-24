#include "Ai/AiInterrogationService.h"

#include "Ai/AiMediaSupport.h"
#include "Ai/AiSuggestionMerger.h"
#include "Ai/IAiConfigStore.h"

#include <algorithm>
#include <map>

namespace {

bool SuggestionScoreGreater(const CTagSuggestion& a, const CTagSuggestion& b)
{
	return a.fScore > b.fScore;
}

bool ShouldRunInterrogationBackend(
	InterrogateBackend eMode,
	EAiBackendRole     eRole)
{
	const bool bPrimary = (EAiBackendRole::Primary == eRole);
	return (InterrogateBackend::Both == eMode)
		|| (InterrogateBackend::DanbooruOnly == eMode && bPrimary)
		|| (InterrogateBackend::ClipOnly == eMode && !bPrimary);
}

void MergeLocalizationsPreferExisting(
	CLocalizeTagsResult&       rOut,
	const CLocalizeTagsResult& rIn)
{
	// rOut is the existing result, rIn is the new result
	// Use a map to help with finding tags in the existing result
	std::map<std::string, size_t> IndexByTag;
	for (size_t i = 0; i < rOut.Localizations.size(); ++i)
	{
		IndexByTag[rOut.Localizations[i].sTag] = i;
	}

	// Swap spatial meta if the out is invalid and the in is valid
	if (!rOut.Meta.IsValid() && rIn.Meta.IsValid())
	{
		rOut.Meta = rIn.Meta;
	}

	// Add only the tags that are not in the existing result
	for (size_t i = 0; i < rIn.Localizations.size(); ++i)
	{
		const CTagLocalization& loc = rIn.Localizations[i];
		if (!loc.Heatmap.HasData())
		{
			continue;
		}
		std::map<std::string, size_t>::const_iterator it = IndexByTag.find(loc.sTag);
		if (IndexByTag.end() == it)
		{
			IndexByTag[loc.sTag] = rOut.Localizations.size();
			rOut.Localizations.push_back(loc);
		}
	}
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
		if (!AiMediaSupport::BackendSupportsFile(pBackend, pFile))
		{
			continue;
		}

		IAiModelInterrogationBackend* const pInterrogation = pBackend->Interrogation();
		if (NULL == pInterrogation)
		{
			continue;
		}

		if (ShouldRunInterrogationBackend(backend, pBackend->Role()))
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

CLocalizeTagsResult CAiInterrogationService::LocalizeTags(
	const std::vector<IAiModelBackend*>& rBackends,
	File*                                pFile,
	const std::vector<std::string>&      rTagNames) const
{
	CLocalizeTagsResult result;
	if (NULL == pFile || rTagNames.empty())
	{
		return result;
	}

	// TODO: don't like the idea of having to know about backend modes or primary/secondary stuff
	//       the primary/secondary stuff is meant for DD only, it should be handled by that model itself only.
	const InterrogateBackend eMode = m_rConfig.InterrogateBackendMode();

	/* Primary first so secondary only fills tags primary did not cover. */
	for (int nPass = 0; nPass < 2; ++nPass)
	{
		const bool bWantPrimary = (0 == nPass);
		for (size_t i = 0; i < rBackends.size(); ++i)
		{
			IAiModelBackend* const pBackend = rBackends[i];
			if (!AiMediaSupport::BackendSupportsFile(pBackend, pFile))
			{
				continue;
			}
			const bool bPrimary = (EAiBackendRole::Primary == pBackend->Role());
			if (bPrimary != bWantPrimary)
			{
				continue;
			}
			if (!ShouldRunInterrogationBackend(eMode, pBackend->Role()))
			{
				continue;
			}

			IAiModelInterrogationBackend* const pInterrogation = pBackend->Interrogation();
			if (NULL == pInterrogation)
			{
				continue;
			}

			std::vector<std::string> OwnedTags;
			for (size_t t = 0; t < rTagNames.size(); ++t)
			{
				if (pInterrogation->OwnsTag(rTagNames[t]))
				{
					OwnedTags.push_back(rTagNames[t]);
				}
			}

			/* When OwnsTag yields nothing, still ask primary so unknown tags
			   no-op inside the concrete model rather than being skipped here. */
			if (OwnedTags.empty() && bPrimary
				&& InterrogateBackend::ClipOnly != eMode)
			{
				OwnedTags = rTagNames;
			}

			if (OwnedTags.empty())
			{
				continue;
			}

			const CLocalizeTagsResult partial =
				pInterrogation->LocalizeTags(pFile, OwnedTags);
			MergeLocalizationsPreferExisting(result, partial);
		}
	}

	return result;
}
