#ifndef SUGGESTION_VOCABULARY_CACHE_H
#define SUGGESTION_VOCABULARY_CACHE_H

#include "Ai/IAiModelBackend.h"

#include <string>
#include <vector>

/* ========================================================================= */
/* ====================== CSuggestionVocabularyCache ======================= */
/* ========================================================================= */
/* Unions VocabularyTags() from registered model backends that expose a
   vocabulary capability. Rebuilds when any model's VocabularyCacheKey() or
   the live model set changes. Manager-internal only. */
/* ========================================================================= */
class CSuggestionVocabularyCache
{
public:
	struct CModelRecord
	{
		std::string              sModelId;
		std::string              sCacheKey;
		std::vector<std::string> Tags;
	};

	void Clear();

	const std::vector<std::string>& EnsureFresh(
		const std::vector<IAiModelBackend*>& rBackends);

	const std::vector<std::string>& Tags() const;

	bool NeedsRebuild(const std::vector<IAiModelBackend*>& rBackends) const;
	const std::vector<CModelRecord>& ModelRecords() const;

private:
	const CModelRecord* FindRecord(const std::string& sModelId) const;
	void                Rebuild(const std::vector<IAiModelBackend*>& rBackends);

	std::vector<CModelRecord> m_modelRecords;
	std::vector<std::string>  m_sortedTags;
};

#endif
