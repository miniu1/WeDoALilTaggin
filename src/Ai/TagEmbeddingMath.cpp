#include "Ai/TagEmbeddingMath.h"

#include <algorithm>

namespace TagEmbeddingMath {

float CosineSimilarity(const std::vector<float>& rA, const std::vector<float>& rB)
{
	float fRet = 0.0f;
	if (rA.size() == rB.size() && !rA.empty())
	{
		double dSum = 0.0;
		for (size_t i = 0; i < rA.size(); ++i)
		{
			dSum += static_cast<double>(rA[i]) * static_cast<double>(rB[i]);
		}
		fRet = static_cast<float>(dSum);
	}
	return fRet;
}

std::vector<RankedHit> RankSimilar(
	const std::vector<float>&         rQuery,
	const std::vector<EmbeddingEntry>& rCatalog,
	size_t                            unTopK,
	float                             fAbsoluteFloor,
	float                             fRelativeMargin)
{
	std::vector<RankedHit> ranked;
	if (rQuery.empty() || rCatalog.empty() || 0 == unTopK)
	{
		return ranked;
	}

	for (size_t i = 0; i < rCatalog.size(); ++i)
	{
		const float fScore = CosineSimilarity(rQuery, rCatalog[i].Vector);
		RankedHit hit;
		hit.sName = rCatalog[i].sName;
		hit.fScore = fScore;
		ranked.push_back(hit);
	}

	std::sort(
		ranked.begin(),
		ranked.end(),
		[](const RankedHit& rLeft, const RankedHit& rRight)
		{
			return rLeft.fScore > rRight.fScore;
		});

	const float fTopScore = ranked[0].fScore;
	const float fCutoff = (fTopScore - fRelativeMargin > fAbsoluteFloor)
		? (fTopScore - fRelativeMargin)
		: fAbsoluteFloor;

	std::vector<RankedHit> kept;
	for (size_t i = 0; i < ranked.size() && kept.size() < unTopK; ++i)
	{
		if (ranked[i].fScore >= fCutoff)
		{
			kept.push_back(ranked[i]);
		}
	}
	return kept;
}

} /* namespace TagEmbeddingMath */
