#ifndef AI_I_TAG_SIMILARITY_PROVIDER_H
#define AI_I_TAG_SIMILARITY_PROVIDER_H

#include <cstddef>
#include <string>
#include <vector>

/* Backend interface for expanding a similarity query into related tag names. */
struct SimilarTagHit
{
	std::string sTagName;
	float       fScore;
};

class ITagSimilarityProvider
{
public:
	virtual ~ITagSimilarityProvider() {}

	/* Returns catalog tag names ranked by similarity to sQuery. Empty on
	   failure or when the backend is unavailable. */
	virtual std::vector<SimilarTagHit> FindSimilarTags(
		const std::string& sQuery,
		size_t             unTopK,
		float              fAbsoluteFloor,
		float              fRelativeMargin) = 0;
};

#endif
