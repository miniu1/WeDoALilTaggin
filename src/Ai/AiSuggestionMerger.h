#ifndef AI_SUGGESTION_MERGER_H
#define AI_SUGGESTION_MERGER_H

#include "Ai/IAiModelBackend.h"
#include "Ai/InterrogationTypes.h"

#include <vector>

/* Merge per-model interrogation results. Manager-service internal. */
std::vector<CTagSuggestion> MergeTagSuggestions(
	const std::vector<IAiModelBackend*>&        rBackends,
	const std::vector<CInterrogateImageResult>& rModelResults);

#endif
