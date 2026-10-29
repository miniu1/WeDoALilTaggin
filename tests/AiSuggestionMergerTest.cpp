#include "Ai/AiSuggestionMerger.h"
#include "Ai/IAiModelBackend.h"
#include "Ai/InterrogationTypes.h"

#include <cstdio>
#include <cstdlib>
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

void ExpectEq(int nActual, int nExpected, const char* pszMessage)
{
	if (nActual != nExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %d, got %d)\n",
			pszMessage,
			nExpected,
			nActual);
	}
}

void ExpectEqFloat(float fActual, float fExpected, const char* pszMessage)
{
	const float fEps = 0.0001f;
	if (fActual < fExpected - fEps || fActual > fExpected + fEps)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %f, got %f)\n",
			pszMessage,
			static_cast<double>(fExpected),
			static_cast<double>(fActual));
	}
}

class MockModelBackend
	: public IAiModelBackend
	, public IAiModelInterrogationBackend
{
public:
	MockModelBackend(
		EAiBackendRole     eRole,
		const std::string& sId,
		bool               bOwnsAll)
		: m_eRole(eRole),
		  m_sId(sId),
		  m_bOwnsAll(bOwnsAll)
	{
	}

	std::string    Id() const override { return m_sId; }
	EAiBackendRole Role() const override { return m_eRole; }
	bool SupportsMediaKind(EMediaKind eKind) const override
	{
		return EMediaKind::Image == eKind;
	}

	IAiModelInterrogationBackend* Interrogation() override { return this; }
	const IAiModelInterrogationBackend* Interrogation() const override
	{
		return this;
	}
	IAiModelTrainingBackend* Training() override { return NULL; }
	const IAiModelTrainingBackend* Training() const override { return NULL; }
	IAiModelVocabularyBackend* Vocabulary() override { return NULL; }
	const IAiModelVocabularyBackend* Vocabulary() const override { return NULL; }

	CInterrogateImageResult Interrogate(File* /*pFile*/) override
	{
		return m_result;
	}

	CLocalizeTagsResult LocalizeTags(
		File* /*pFile*/,
		const std::vector<std::string>& /*rTagNames*/) override
	{
		return CLocalizeTagsResult();
	}

	bool OwnsTag(const std::string& sTag) const override
	{
		if (m_bOwnsAll)
		{
			return true;
		}
		for (size_t i = 0; i < m_ownedTags.size(); ++i)
		{
			if (m_ownedTags[i] == sTag)
			{
				return true;
			}
		}
		return false;
	}

	void SetResult(const CInterrogateImageResult& rResult) { m_result = rResult; }
	void AddOwnedTag(const std::string& sTag) { m_ownedTags.push_back(sTag); }

private:
	EAiBackendRole           m_eRole;
	std::string              m_sId;
	bool                     m_bOwnsAll;
	std::vector<std::string> m_ownedTags;
	CInterrogateImageResult  m_result;
};

CTagSuggestion MakeSuggestion(
	const std::string&   sTag,
	float                fScore,
	EInterrogationSource eSource)
{
	CTagSuggestion item;
	item.sTag = sTag;
	item.fScore = fScore;
	item.eSource = eSource;
	return item;
}

void TestPrimaryOwnsBaselineSecondaryOwnsCustom()
{
	MockModelBackend primary(EAiBackendRole::Primary, "primary", false);
	primary.AddOwnedTag("1girl");
	MockModelBackend secondary(EAiBackendRole::Secondary, "secondary", false);
	secondary.AddOwnedTag("my_oc");

	CInterrogateImageResult primaryResult;
	primaryResult.suggestions.push_back(
		MakeSuggestion("1girl", 0.9f, EInterrogationSource::Primary));
	primaryResult.suggestions.push_back(
		MakeSuggestion("my_oc", 0.8f, EInterrogationSource::Primary));

	CInterrogateImageResult secondaryResult;
	secondaryResult.suggestions.push_back(
		MakeSuggestion("my_oc", 0.7f, EInterrogationSource::Secondary));
	secondaryResult.suggestions.push_back(
		MakeSuggestion("extra_clip", 0.6f, EInterrogationSource::Secondary));

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);
	backends.push_back(&secondary);

	std::vector<CInterrogateImageResult> results;
	results.push_back(primaryResult);
	results.push_back(secondaryResult);

	const std::vector<CTagSuggestion> merged = MergeTagSuggestions(backends, results);
	ExpectEq(static_cast<int>(merged.size()), 3, "merge keeps owned + secondary-source tags");

	ExpectTrue(merged[0].sTag == "1girl", "highest score first: 1girl");
	ExpectEqFloat(merged[0].fScore, 0.9f, "1girl score");
	ExpectTrue(merged[1].sTag == "my_oc", "my_oc second from secondary");
	ExpectEqFloat(merged[1].fScore, 0.7f, "my_oc uses secondary score");
	ExpectTrue(merged[2].sTag == "extra_clip", "secondary-source tag kept without OwnsTag");
}

void TestHigherScoreWinsOnConflict()
{
	MockModelBackend primary(EAiBackendRole::Primary, "primary", true);
	MockModelBackend secondary(EAiBackendRole::Secondary, "secondary", true);

	CInterrogateImageResult primaryResult;
	primaryResult.suggestions.push_back(
		MakeSuggestion("shared", 0.4f, EInterrogationSource::Primary));
	CInterrogateImageResult secondaryResult;
	secondaryResult.suggestions.push_back(
		MakeSuggestion("shared", 0.95f, EInterrogationSource::Secondary));

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&primary);
	backends.push_back(&secondary);
	std::vector<CInterrogateImageResult> results;
	results.push_back(primaryResult);
	results.push_back(secondaryResult);

	const std::vector<CTagSuggestion> merged = MergeTagSuggestions(backends, results);
	ExpectEq(static_cast<int>(merged.size()), 1, "conflict collapses to one tag");
	ExpectEqFloat(merged[0].fScore, 0.95f, "higher score wins");
	ExpectTrue(
		EInterrogationSource::Secondary == merged[0].eSource,
		"winning entry keeps secondary source");
}

void TestThirdModelParticipatesWithoutMergerEdits()
{
	MockModelBackend a(EAiBackendRole::Primary, "a", true);
	MockModelBackend b(EAiBackendRole::Secondary, "b", true);
	MockModelBackend c(EAiBackendRole::Secondary, "c", true);

	CInterrogateImageResult ra;
	ra.suggestions.push_back(MakeSuggestion("a_tag", 0.5f, EInterrogationSource::Primary));
	CInterrogateImageResult rb;
	rb.suggestions.push_back(MakeSuggestion("b_tag", 0.6f, EInterrogationSource::Secondary));
	CInterrogateImageResult rc;
	rc.suggestions.push_back(MakeSuggestion("c_tag", 0.7f, EInterrogationSource::Secondary));

	std::vector<IAiModelBackend*> backends;
	backends.push_back(&a);
	backends.push_back(&b);
	backends.push_back(&c);
	std::vector<CInterrogateImageResult> results;
	results.push_back(ra);
	results.push_back(rb);
	results.push_back(rc);

	const std::vector<CTagSuggestion> merged = MergeTagSuggestions(backends, results);
	ExpectEq(static_cast<int>(merged.size()), 3, "third model suggestions participate");
	ExpectTrue(merged[0].sTag == "c_tag", "c_tag highest");
}

void TestSourceStringRoundTrip()
{
	ExpectTrue(
		EInterrogationSource::Primary
			== InterrogationSourceFromString("danbooru"),
		"danbooru -> Primary");
	ExpectTrue(
		EInterrogationSource::Secondary
			== InterrogationSourceFromString("clip"),
		"clip -> Secondary");
	ExpectTrue(
		InterrogationSourceToString(EInterrogationSource::Primary) == "danbooru",
		"Primary -> danbooru");
	ExpectTrue(
		InterrogationSourceToString(EInterrogationSource::Secondary) == "clip",
		"Secondary -> clip");
	ExpectTrue(
		EAiBackendRole::Secondary
			== RoleFromInterrogationSource(EInterrogationSource::Secondary),
		"Secondary source maps to Secondary role");
}

} /* anonymous namespace */

int RunAiSuggestionMergerTests()
{
	g_nFailures = 0;
	TestPrimaryOwnsBaselineSecondaryOwnsCustom();
	TestHigherScoreWinsOnConflict();
	TestThirdModelParticipatesWithoutMergerEdits();
	TestSourceStringRoundTrip();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "AiSuggestionMergerTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("AiSuggestionMergerTest: all tests passed\n");
	}
	return g_nFailures;
}
