#include "SuggestionRouter.h"

#include "ClipInterrogator.h"
#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"

#include <algorithm>
#include <map>

namespace {

std::vector<DeepDanbooruTagSuggestion> InterrogateDanbooruOnly(PFile pFile)
{
	std::vector<DeepDanbooruTagSuggestion> all = DeepDanbooruInterrogateDanbooru(pFile);
	std::vector<DeepDanbooruTagSuggestion> filtered;
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	for (size_t i = 0; i < all.size(); ++i)
	{
		if (!cfg.IsExpandedTag(all[i].sTag))
		{
			filtered.push_back(all[i]);
		}
	}
	return filtered;
}

bool SuggestionScoreGreater(
	const DeepDanbooruTagSuggestion& a,
	const DeepDanbooruTagSuggestion& b)
{
	return a.fScore > b.fScore;
}

} // namespace

std::vector<DeepDanbooruTagSuggestion> MergeInterrogationSuggestions(
	const std::vector<DeepDanbooruTagSuggestion>& rDanbooru,
	const std::vector<DeepDanbooruTagSuggestion>& rClip)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	std::map<std::string, DeepDanbooruTagSuggestion> merged;

	for (size_t i = 0; i < rDanbooru.size(); ++i)
	{
		const DeepDanbooruTagSuggestion& item = rDanbooru[i];
		if (cfg.IsExpandedTag(item.sTag))
		{
			continue;
		}
		merged[item.sTag] = item;
	}

	for (size_t i = 0; i < rClip.size(); ++i)
	{
		const DeepDanbooruTagSuggestion& item = rClip[i];
		const bool bClipOwned =
			cfg.IsExpandedTag(item.sTag) || item.sSource == "clip";
		if (!bClipOwned)
		{
			continue;
		}

		std::map<std::string, DeepDanbooruTagSuggestion>::iterator it =
			merged.find(item.sTag);
		if (merged.end() == it || item.fScore > it->second.fScore)
		{
			merged[item.sTag] = item;
		}
	}

	std::vector<DeepDanbooruTagSuggestion> out;
	out.reserve(merged.size());
	for (std::map<std::string, DeepDanbooruTagSuggestion>::const_iterator it = merged.begin();
		it != merged.end();
		++it)
	{
		out.push_back(it->second);
	}
	std::sort(out.begin(), out.end(), SuggestionScoreGreater);
	return out;
}

std::vector<DeepDanbooruTagSuggestion> InterrogateImageHybrid(PFile pFile)
{
	return InterrogateImageFull(pFile).suggestions;
}

InterrogateImageResult InterrogateImageFull(PFile pFile)
{
	InterrogateImageResult result;
	if (NULL == pFile)
	{
		return result;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const InterrogateBackend backend = cfg.InterrogateBackendMode();

	if (InterrogateBackend::DanbooruOnly == backend)
	{
		result.suggestions = DeepDanbooruInterrogateDanbooru(pFile);
		return result;
	}
	if (InterrogateBackend::ClipOnly == backend)
	{
		result.suggestions = ClipInterrogateImageEx(pFile, &result.clipBelowThreshold);
		return result;
	}

	const std::vector<DeepDanbooruTagSuggestion> danbooru = InterrogateDanbooruOnly(pFile);
	const std::vector<DeepDanbooruTagSuggestion> clip =
		ClipInterrogateImageEx(pFile, &result.clipBelowThreshold);
	result.suggestions = MergeInterrogationSuggestions(danbooru, clip);
	return result;
}

void MaybePromoteClipTags(const std::vector<DeepDanbooruTagSuggestion>& rAccepted)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	if (!cfg.ClipAutoPromote())
	{
		return;
	}

	const int nRequired = cfg.ClipPromoteAcceptCount();
	TagFeedbackStore& store = TagFeedbackStore::instance();

	for (size_t i = 0; i < rAccepted.size(); ++i)
	{
		const DeepDanbooruTagSuggestion& item = rAccepted[i];
		if (item.sSource != "clip")
		{
			continue;
		}
		if (store.CountAccepted(item.sTag, "clip") < nRequired)
		{
			continue;
		}

		PTag pTag = NULL;
		const std::vector<PTag>& rTags = TagManager::instance().tags();
		for (size_t t = 0; t < rTags.size(); ++t)
		{
			if (NULL != rTags[t] && rTags[t]->getName() == item.sTag)
			{
				pTag = rTags[t];
				break;
			}
		}
		if (NULL != pTag && !CDeepDanbooruManager::instance().DoesTagExist(pTag))
		{
			CDeepDanbooruManager::instance().AddNewTag(pTag);
		}
	}
}
