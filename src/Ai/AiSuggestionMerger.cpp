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
	const std::vector<ITagSuggestionAiModel*>&  rModels,
	const std::vector<CInterrogateImageResult>& rModelResults)
{
	std::map<std::string, CTagSuggestion> merged;

	for (size_t m = 0; m < rModels.size() && m < rModelResults.size(); ++m)
	{
		ITagSuggestionAiModel* const pModel = rModels[m];
		const CInterrogateImageResult& rResult = rModelResults[m];
		if (NULL == pModel)
		{
			continue;
		}

		for (size_t i = 0; i < rResult.suggestions.size(); ++i)
		{
			const CTagSuggestion& item = rResult.suggestions[i];
			bool bKeep = pModel->OwnsTag(item.sTag);
			if (!bKeep
				&& EInterrogationSource::Secondary == pModel->Source()
				&& item.eSource == pModel->Source())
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
