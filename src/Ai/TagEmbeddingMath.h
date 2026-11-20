#ifndef AI_TAG_EMBEDDING_MATH_H
#define AI_TAG_EMBEDDING_MATH_H

#include <cstddef>
#include <string>
#include <vector>

/* Pure ranking helpers for CLIP (or fake) tag embedding vectors. */

namespace TagEmbeddingMath {

struct EmbeddingEntry
{
	std::string       sName;
	std::vector<float> Vector;
};

struct RankedHit
{
	std::string sName;
	float       fScore;
};

/* Dot product of two equal-length L2-normalized vectors. Returns 0 on size mismatch. */
float CosineSimilarity(const std::vector<float>& rA, const std::vector<float>& rB);

/* Rank catalog entries by cosine similarity to the query. Keeps hits with
   score >= max(fAbsoluteFloor, topScore - fRelativeMargin), capped at unTopK.
   Results are sorted descending by score. */
std::vector<RankedHit> RankSimilar(
	const std::vector<float>&         rQuery,
	const std::vector<EmbeddingEntry>& rCatalog,
	size_t                            unTopK,
	float                             fAbsoluteFloor,
	float                             fRelativeMargin);

} /* namespace TagEmbeddingMath */

#endif
