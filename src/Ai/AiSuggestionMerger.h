#ifndef AI_SUGGESTION_MERGER_H
#define AI_SUGGESTION_MERGER_H

#include "Ai/ITagSuggestionAiModel.h"
#include "Ai/InterrogationTypes.h"

#include <vector>

/* Merge per-model interrogate results using each model's OwnsTag / Source rules. */
std::vector<CTagSuggestion> MergeTagSuggestions(
	const std::vector<ITagSuggestionAiModel*>&    rModels,
	const std::vector<CInterrogateImageResult>&   rModelResults);

#endif
