#ifndef SUGGESTION_ROUTER_H
#define SUGGESTION_ROUTER_H

#include "DeepDanbooru.h"

#include <vector>

/* Phase 3 hybrid merge: Danbooru base tags + CLIP custom/expanded tags. */
InterrogateImageResult InterrogateImageFull(PFile pFile);

std::vector<DeepDanbooruTagSuggestion> InterrogateImageHybrid(PFile pFile);

std::vector<DeepDanbooruTagSuggestion> MergeInterrogationSuggestions(
	const std::vector<DeepDanbooruTagSuggestion>& rDanbooru,
	const std::vector<DeepDanbooruTagSuggestion>& rClip);

void MaybePromoteClipTags(const std::vector<DeepDanbooruTagSuggestion>& rAccepted);

#endif
