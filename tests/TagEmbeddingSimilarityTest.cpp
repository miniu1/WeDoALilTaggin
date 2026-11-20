#include "Ai/TagEmbeddingMath.h"
#include "Ai/TagEmbeddingStore.h"
#include "Ai/TagSimilarityConstants.h"
#include "Ai/TagSimilarityToken.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

int g_nFailures = 0;

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void ExpectNear(float fActual, float fExpected, float fEps, const char* pszMessage)
{
	const float fDelta = (fActual > fExpected) ? (fActual - fExpected) : (fExpected - fActual);
	if (fDelta > fEps)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected ~%f, got %f)\n",
			pszMessage,
			static_cast<double>(fExpected),
			static_cast<double>(fActual));
	}
}

std::string TempDbPath()
{
	static int nCounter = 0;
	++nCounter;
	char szName[64];
	std::snprintf(szName, sizeof(szName), "taggin_tag_embed_test_%d.sqlite", nCounter);
	return std::string(szName);
}

std::vector<float> MakeUnitVector(float fX, float fY, float fZ, float fW)
{
	std::vector<float> v;
	v.push_back(fX);
	v.push_back(fY);
	v.push_back(fZ);
	v.push_back(fW);
	float fNormSq = 0.0f;
	for (size_t i = 0; i < v.size(); ++i)
	{
		fNormSq += v[i] * v[i];
	}
	const float fNorm = (fNormSq > 0.0f) ? std::sqrt(fNormSq) : 1.0f;
	for (size_t i = 0; i < v.size(); ++i)
	{
		v[i] /= fNorm;
	}
	return v;
}

void TestCosineSelfSimilarity()
{
	const std::vector<float> a = MakeUnitVector(1.0f, 0.0f, 0.0f, 0.0f);
	ExpectNear(TagEmbeddingMath::CosineSimilarity(a, a), 1.0f, 0.0001f, "self cosine is 1");
}

void TestRankSimilarKeepsNeighbors()
{
	std::vector<TagEmbeddingMath::EmbeddingEntry> catalog;
	{
		TagEmbeddingMath::EmbeddingEntry e;
		e.sName = "vaporwave";
		e.Vector = MakeUnitVector(1.0f, 0.1f, 0.0f, 0.0f);
		catalog.push_back(e);
	}
	{
		TagEmbeddingMath::EmbeddingEntry e;
		e.sName = "aesthetic";
		e.Vector = MakeUnitVector(0.95f, 0.2f, 0.0f, 0.0f);
		catalog.push_back(e);
	}
	{
		TagEmbeddingMath::EmbeddingEntry e;
		e.sName = "cat";
		e.Vector = MakeUnitVector(0.0f, 0.0f, 1.0f, 0.0f);
		catalog.push_back(e);
	}

	const std::vector<float> query = MakeUnitVector(1.0f, 0.1f, 0.0f, 0.0f);
	const std::vector<TagEmbeddingMath::RankedHit> hits = TagEmbeddingMath::RankSimilar(
		query,
		catalog,
		kTagSimilarityDefaultTopK,
		0.50f,
		0.08f);

	ExpectTrue(hits.size() >= 2, "at least vaporwave + aesthetic");
	ExpectTrue(!hits.empty() && hits[0].sName == "vaporwave", "top hit is vaporwave");

	bool bHasAesthetic = false;
	bool bHasCat = false;
	for (size_t i = 0; i < hits.size(); ++i)
	{
		if (hits[i].sName == "aesthetic")
		{
			bHasAesthetic = true;
		}
		if (hits[i].sName == "cat")
		{
			bHasCat = true;
		}
	}
	ExpectTrue(bHasAesthetic, "aesthetic kept as neighbor");
	ExpectTrue(!bHasCat, "unrelated cat filtered out");
}

void TestStoreRoundTripAndModelKeyIsolation()
{
	const std::string sDb = TempDbPath();
	CTagEmbeddingStore store(sDb);
	store.SetActiveModelKey("ViT-B-32|openai|");
	ExpectTrue(store.LoadActiveModelIntoMemory(), "load empty model ok");

	const std::vector<float> vector = MakeUnitVector(0.5f, 0.5f, 0.5f, 0.5f);
	store.PutEmbedding("aesthetic", vector);
	store.ClearMemoryCache();
	ExpectTrue(store.LoadActiveModelIntoMemory(), "reload after put");
	const std::vector<float>* pLoaded = store.GetEmbedding("aesthetic");
	ExpectTrue(NULL != pLoaded, "loaded embedding non-null");
	if (NULL != pLoaded)
	{
		ExpectTrue(pLoaded->size() == vector.size(), "dim matches");
		ExpectNear((*pLoaded)[0], vector[0], 0.0001f, "first component");
	}

	store.SetActiveModelKey("other-model|openai|");
	ExpectTrue(store.LoadActiveModelIntoMemory(), "load other model");
	ExpectTrue(NULL == store.GetEmbedding("aesthetic"), "other model has no aesthetic");

	std::remove(sDb.c_str());
}

void TestStripSimilarityPrefix()
{
	std::string sSigil = std::string(kTagSimilaritySigilUtf8) + "vaporwave";
	ExpectTrue(StripTagSimilarityPrefix(sSigil), "approx prefix detected");
	ExpectTrue(sSigil == "vaporwave", "approx prefix stripped");

	std::string sAscii = "similar:aesthetic";
	ExpectTrue(StripTagSimilarityPrefix(sAscii), "similar: prefix detected");
	ExpectTrue(sAscii == "aesthetic", "similar: prefix stripped");

	std::string sPlain = "cat";
	ExpectTrue(!StripTagSimilarityPrefix(sPlain), "plain tag unchanged");
	ExpectTrue(sPlain == "cat", "plain tag text preserved");

	std::string sCi = "SiMiLaR:synthwave";
	ExpectTrue(StripTagSimilarityPrefix(sCi), "similar: case-insensitive");
	ExpectTrue(sCi == "synthwave", "case-insensitive strip");
}

} /* anonymous namespace */

int RunTagEmbeddingSimilarityTests()
{
	g_nFailures = 0;
	TestCosineSelfSimilarity();
	TestRankSimilarKeepsNeighbors();
	TestStoreRoundTripAndModelKeyIsolation();
	TestStripSimilarityPrefix();
	return g_nFailures;
}
