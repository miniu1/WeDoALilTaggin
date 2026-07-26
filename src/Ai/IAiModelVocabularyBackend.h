#ifndef I_AI_MODEL_VOCABULARY_BACKEND_H
#define I_AI_MODEL_VOCABULARY_BACKEND_H

#include <string>
#include <vector>

/* Vocabulary capability of one concrete AI model (e.g. tags.txt for DD).
   Consumed only inside CAiManager / its private services. */
class IAiModelVocabularyBackend
{
public:
	virtual ~IAiModelVocabularyBackend() {}

	/* Callers must not retain the reference across InvalidateVocabularyCache
	   / model reload. */
	virtual const std::vector<std::string>& VocabularyTags() const = 0;

	/* Fingerprint of the current vocabulary; changes when VocabularyTags()
	   would return different content. */
	virtual std::string VocabularyCacheKey() const = 0;

	virtual void InvalidateVocabularyCache() = 0;
};

#endif
