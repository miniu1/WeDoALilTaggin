#include "Ai/AiSuggestionMerger.h"

#include <algorithm>
#include <map>

namespace {

bool SuggestionScoreGreater(const CTagSuggestion& a, const CTagSuggestion& b)
{
	return a.fScore > b.fScore;
}

} /* anonymous namespace */

std::vector<CTagSuggestion> MergeTagSuggestions(
	const std::vector<IAiModelBackend*>&        rBackends,
	const std::vector<CInterrogateImageResult>& rModelResults)
{
	std::map<std::string, CTagSuggestion> merged;

	for (size_t m = 0; m < rBackends.size() && m < rModelResults.size(); ++m)
	{
		IAiModelBackend* const pBackend = rBackends[m];
		const CInterrogateImageResult& rResult = rModelResults[m];
		if (NULL == pBackend)
		{
			continue;
		}

		IAiModelInterrogationBackend* const pInterrogation = pBackend->Interrogation();
		if (NULL == pInterrogation)
		{
			continue;
		}

		const EInterrogationSource eSource =
			InterrogationSourceFromRole(pBackend->Role());

		for (size_t i = 0; i < rResult.suggestions.size(); ++i)
		{
			const CTagSuggestion& item = rResult.suggestions[i];
			bool bKeep = pInterrogation->OwnsTag(item.sTag);
			if (!bKeep
				&& EInterrogationSource::Secondary == eSource
				&& item.eSource == eSource)
			{
				bKeep = true;
			}
			if (!bKeep)
			{
				continue;
			}

			std::map<std::string, CTagSuggestion>::iterator it = merged.find(item.sTag);
			if (merged.end() == it || item.fScore > it->second.fScore)
			{
				merged[item.sTag] = item;
			}
		}
	}

	std::vector<CTagSuggestion> out;
	out.reserve(merged.size());
	for (std::map<std::string, CTagSuggestion>::const_iterator it = merged.begin();
		it != merged.end();
		++it)
	{
		out.push_back(it->second);
	}
	std::sort(out.begin(), out.end(), SuggestionScoreGreater);
	return out;
}
