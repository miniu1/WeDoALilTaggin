#ifndef AI_CLIP_TAG_EMBEDDING_INDEX_H
#define AI_CLIP_TAG_EMBEDDING_INDEX_H

#include "Ai/ITagSimilarityProvider.h"
#include "Ai/TagEmbeddingStore.h"

#include <string>

/* CLIP text-embedding index for catalog tags. Lazy-encodes missing tags via
   scripts/taggin_clip/encode_text.py and caches vectors in SQLite. */
class CClipTagEmbeddingIndex : public ITagSimilarityProvider
{
public:
	static CClipTagEmbeddingIndex& instance();

	explicit CClipTagEmbeddingIndex(const std::string& sDatabasePath);
	CClipTagEmbeddingIndex();
	~CClipTagEmbeddingIndex();

	CClipTagEmbeddingIndex(const CClipTagEmbeddingIndex&) = delete;
	CClipTagEmbeddingIndex& operator=(const CClipTagEmbeddingIndex&) = delete;

	std::vector<SimilarTagHit> FindSimilarTags(
		const std::string& sQuery,
		size_t             unTopK,
		float              fAbsoluteFloor,
		float              fRelativeMargin) override;

	/* Rebuild in-memory view for the active CLIP model fingerprint. */
	bool EnsureReady();

private:
	std::string BuildModelKey() const;
	bool EncodeMissing(
		const std::vector<std::string>& rTexts,
		std::string*                    psError);

	CTagEmbeddingStore m_Store;
	bool               m_bLoaded;
	std::string        m_sLoadedModelKey;
};

#endif
