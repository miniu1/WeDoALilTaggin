#include "Ai/IAiModelBackend.h"
#include "Ai/SuggestionVocabularyCache.h"

#include <cstdio>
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

void ExpectEqSize(
	size_t      unActual,
	size_t      unExpected,
	const char* pszMessage)
{
	if (unActual != unExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %zu, got %zu)\n",
			pszMessage,
			unExpected,
			unActual);
	}
}

void ExpectEqString(
	const std::string& sActual,
	const std::string& sExpected,
	const char*        pszMessage)
{
	if (sActual != sExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected '%s', got '%s')\n",
			pszMessage,
			sExpected.c_str(),
			sActual.c_str());
	}
}

class MockVocabBackend
	: public IAiModelBackend
	, public IAiModelVocabularyBackend
{
public:
	explicit MockVocabBackend(const std::string& sId)
		: m_sId(sId)
		, m_unGeneration(0)
		, m_bHasVocabulary(true)
	{
	}

	std::string    Id() const override { return m_sId; }
	EAiBackendRole Role() const override { return EAiBackendRole::Primary; }
	bool SupportsMediaKind(EMediaKind eKind) const override
	{
		return EMediaKind::Image == eKind;
	}

	IAiModelInterrogationBackend* Interrogation() override { return NULL; }
	const IAiModelInterrogationBackend* Interrogation() const override
	{
		return NULL;
	}
	IAiModelTrainingBackend* Training() override { return NULL; }
	const IAiModelTrainingBackend* Training() const override { return NULL; }

	IAiModelVocabularyBackend* Vocabulary() override
	{
		return m_bHasVocabulary ? this : NULL;
	}
	const IAiModelVocabularyBackend* Vocabulary() const override
	{
		return m_bHasVocabulary ? this : NULL;
	}

	const std::vector<std::string>& VocabularyTags() const override
	{
		return m_tags;
	}

	std::string VocabularyCacheKey() const override
	{
		return m_sId + ":g" + std::to_string(m_unGeneration);
	}

	void InvalidateVocabularyCache() override { ++m_unGeneration; }

	void SetTags(const std::vector<std::string>& rTags) { m_tags = rTags; }
	void BumpGeneration() { ++m_unGeneration; }
	void SetHasVocabulary(bool bHas) { m_bHasVocabulary = bHas; }

private:
	std::string              m_sId;
	unsigned int             m_unGeneration;
	bool                     m_bHasVocabulary;
	std::vector<std::string> m_tags;
};

void TestKeyChangeRebuildsUnion()
{
	MockVocabBackend primary("primary");
	primary.SetTags(std::vector<std::string>{ "alpha", "beta" });

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);

	CSuggestionVocabularyCache cache;
	const std::vector<std::string>& rFirst = cache.EnsureFresh(backends);
	ExpectEqSize(rFirst.size(), 2, "initial union size");

	primary.SetTags(std::vector<std::string>{ "alpha", "beta", "gamma" });
	ExpectTrue(
		!cache.NeedsRebuild(backends),
		"same key does not need rebuild before bump");

	primary.BumpGeneration();
	ExpectTrue(cache.NeedsRebuild(backends), "key change needs rebuild");

	const std::vector<std::string>& rSecond = cache.EnsureFresh(backends);
	ExpectEqSize(rSecond.size(), 3, "rebuilt union includes gamma");
	ExpectEqString(rSecond[2], "gamma", "gamma present after rebuild");
}

void TestClearForcesRebuildEvenWithSameKey()
{
	MockVocabBackend primary("primary");
	primary.SetTags(std::vector<std::string>{ "solo" });

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);

	CSuggestionVocabularyCache cache;
	cache.EnsureFresh(backends);
	ExpectEqSize(cache.Tags().size(), 1, "seeded with solo");

	primary.SetTags(std::vector<std::string>{ "solo", "duo" });
	cache.Clear();
	ExpectTrue(cache.NeedsRebuild(backends), "clear leaves empty records");

	const std::vector<std::string>& rTags = cache.EnsureFresh(backends);
	ExpectEqSize(rTags.size(), 2, "rebuild after clear picks new tags");
}

void TestInvalidateStyleGenerationBump()
{
	MockVocabBackend primary("primary");
	primary.SetTags(std::vector<std::string>{ "one" });

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);

	CSuggestionVocabularyCache cache;
	cache.EnsureFresh(backends);

	primary.SetTags(std::vector<std::string>{ "one", "two" });
	primary.InvalidateVocabularyCache();
	ExpectTrue(
		cache.NeedsRebuild(backends),
		"invalidate bump changes key without mtime");

	const std::vector<std::string>& rTags = cache.EnsureFresh(backends);
	ExpectEqSize(rTags.size(), 2, "post-invalidate content refresh");
}

void TestModelSetChangeRebuilds()
{
	MockVocabBackend primary("primary");
	primary.SetTags(std::vector<std::string>{ "a" });
	MockVocabBackend secondary("secondary");
	secondary.SetTags(std::vector<std::string>{ "b" });

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);

	CSuggestionVocabularyCache cache;
	cache.EnsureFresh(backends);
	ExpectEqSize(cache.Tags().size(), 1, "one model");

	backends.push_back(&secondary);
	ExpectTrue(cache.NeedsRebuild(backends), "added model needs rebuild");
	ExpectEqSize(cache.EnsureFresh(backends).size(), 2, "two-model union");
}

void TestNullVocabularySkipped()
{
	MockVocabBackend primary("primary");
	primary.SetTags(std::vector<std::string>{ "kept" });
	MockVocabBackend empty("empty");
	empty.SetTags(std::vector<std::string>{ "ignored" });
	empty.SetHasVocabulary(false);

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);
	backends.push_back(&empty);

	CSuggestionVocabularyCache cache;
	const std::vector<std::string>& rTags = cache.EnsureFresh(backends);
	ExpectEqSize(rTags.size(), 1, "null vocabulary backend skipped");
	ExpectEqString(rTags[0], "kept", "only primary vocab remains");
}

} /* anonymous namespace */

int RunSuggestionVocabularyCacheTests()
{
	g_nFailures = 0;
	TestKeyChangeRebuildsUnion();
	TestClearForcesRebuildEvenWithSameKey();
	TestInvalidateStyleGenerationBump();
	TestModelSetChangeRebuilds();
	TestNullVocabularySkipped();

	if (0 != g_nFailures)
	{
		std::fprintf(
			stderr,
			"SuggestionVocabularyCacheTest: %d failure(s)\n",
			g_nFailures);
	}
	else
	{
		std::printf("SuggestionVocabularyCacheTest: all tests passed\n");
	}
	return g_nFailures;
}
