#include "Ai/AiSuggestionMerger.h"
#include "Ai/InterrogationTypes.h"
#include "Ai/ITagSuggestionAiModel.h"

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

class MockSuggestionModel : public ITagSuggestionAiModel
{
public:
	MockSuggestionModel(
		EInterrogationSource eSource,
		const std::string&   sId,
		bool                 bOwnsAll)
		: m_eSource(eSource),
		  m_sId(sId),
		  m_bOwnsAll(bOwnsAll)
	{
	}

	EInterrogationSource Source() const override { return m_eSource; }
	std::string          Id() const override { return m_sId; }

	CInterrogateImageResult Interrogate(File* /*pFile*/) override
	{
		return m_result;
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
	EInterrogationSource    m_eSource;
	std::string             m_sId;
	bool                    m_bOwnsAll;
	std::vector<std::string> m_ownedTags;
	CInterrogateImageResult m_result;
};

CTagSuggestion MakeSuggestion(
	const std::string&     sTag,
	float                  fScore,
	EInterrogationSource   eSource)
{
	CTagSuggestion item;
	item.sTag = sTag;
	item.fScore = fScore;
	item.eSource = eSource;
	return item;
}

void TestPrimaryOwnsBaselineSecondaryOwnsCustom()
{
	MockSuggestionModel primary(EInterrogationSource::Primary, "primary", false);
	primary.AddOwnedTag("1girl");
	MockSuggestionModel secondary(EInterrogationSource::Secondary, "secondary", false);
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

	std::vector<ITagSuggestionAiModel*> models;
	models.push_back(&primary);
	models.push_back(&secondary);

	std::vector<CInterrogateImageResult> results;
	results.push_back(primaryResult);
	results.push_back(secondaryResult);

	const std::vector<CTagSuggestion> merged = MergeTagSuggestions(models, results);
	/* Primary drops my_oc (not OwnsTag); secondary keeps my_oc + extra_clip. */
	ExpectEq(static_cast<int>(merged.size()), 3, "merge keeps owned + secondary-source tags");

	ExpectTrue(merged[0].sTag == "1girl", "highest score first: 1girl");
	ExpectEqFloat(merged[0].fScore, 0.9f, "1girl score");
	ExpectTrue(merged[1].sTag == "my_oc", "my_oc second from secondary");
	ExpectEqFloat(merged[1].fScore, 0.7f, "my_oc uses secondary score");
	ExpectTrue(merged[2].sTag == "extra_clip", "secondary-source tag kept without OwnsTag");
}

void TestHigherScoreWinsOnConflict()
{
	MockSuggestionModel primary(EInterrogationSource::Primary, "primary", true);
	MockSuggestionModel secondary(EInterrogationSource::Secondary, "secondary", true);

	CInterrogateImageResult primaryResult;
	primaryResult.suggestions.push_back(
		MakeSuggestion("shared", 0.4f, EInterrogationSource::Primary));
	CInterrogateImageResult secondaryResult;
	secondaryResult.suggestions.push_back(
		MakeSuggestion("shared", 0.95f, EInterrogationSource::Secondary));

	std::vector<ITagSuggestionAiModel*> models;
	models.push_back(&primary);
	models.push_back(&secondary);
	std::vector<CInterrogateImageResult> results;
	results.push_back(primaryResult);
	results.push_back(secondaryResult);

	const std::vector<CTagSuggestion> merged = MergeTagSuggestions(models, results);
	ExpectEq(static_cast<int>(merged.size()), 1, "conflict collapses to one tag");
	ExpectEqFloat(merged[0].fScore, 0.95f, "higher score wins");
	ExpectTrue(
		EInterrogationSource::Secondary == merged[0].eSource,
		"winning entry keeps secondary source");
}

void TestThirdModelParticipatesWithoutMergerEdits()
{
	MockSuggestionModel a(EInterrogationSource::Primary, "a", true);
	MockSuggestionModel b(EInterrogationSource::Secondary, "b", true);
	MockSuggestionModel c(EInterrogationSource::Secondary, "c", true);

	CInterrogateImageResult ra;
	ra.suggestions.push_back(MakeSuggestion("a_tag", 0.5f, EInterrogationSource::Primary));
	CInterrogateImageResult rb;
	rb.suggestions.push_back(MakeSuggestion("b_tag", 0.6f, EInterrogationSource::Secondary));
	CInterrogateImageResult rc;
	rc.suggestions.push_back(MakeSuggestion("c_tag", 0.7f, EInterrogationSource::Secondary));

	std::vector<ITagSuggestionAiModel*> models;
	models.push_back(&a);
	models.push_back(&b);
	models.push_back(&c);
	std::vector<CInterrogateImageResult> results;
	results.push_back(ra);
	results.push_back(rb);
	results.push_back(rc);

	const std::vector<CTagSuggestion> merged = MergeTagSuggestions(models, results);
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
