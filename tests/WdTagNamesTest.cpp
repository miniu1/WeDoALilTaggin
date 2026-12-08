#include "Ai/WdSuggestionJson.h"
#include "Ai/WdTagNames.h"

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

void ExpectEqStr(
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

void ExpectEqInt(int nActual, int nExpected, const char* pszMessage)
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

void TestNormalize()
{
	ExpectEqStr(WdTagNames::Normalize("1girl"), "1girl", "underscore unchanged");
	ExpectEqStr(
		WdTagNames::Normalize("long hair"),
		"long_hair",
		"spaces to underscores");
	ExpectEqStr(WdTagNames::Normalize("  "), "", "whitespace only");
}

void TestParseSuggestionsJson()
{
	const std::string sJson =
		"{\"suggestions\":["
		"{\"tag\":\"1girl\",\"score\":0.91},"
		"{\"tag\":\"long hair\",\"score\":0.77}"
		"]}";
	std::vector<CTagSuggestion> suggestions;
	std::string sError;
	ExpectTrue(
		Wd::ParseSuggestionsJson(sJson, &suggestions, &sError),
		"parse ok");
	ExpectEqInt(static_cast<int>(suggestions.size()), 2, "two suggestions");
	if (2 == suggestions.size())
	{
		ExpectEqStr(suggestions[0].sTag, "1girl", "first tag");
		ExpectEqStr(suggestions[1].sTag, "long_hair", "normalized second tag");
		ExpectTrue(
			EInterrogationSource::Primary == suggestions[0].eSource,
			"primary source");
	}

	const std::string sErrJson =
		"{\"error\":\"boom\",\"suggestions\":[]}";
	suggestions.clear();
	sError.clear();
	ExpectTrue(
		Wd::ParseSuggestionsJson(sErrJson, &suggestions, &sError),
		"parse error payload");
	ExpectEqStr(sError, "boom", "error string");
	ExpectEqInt(static_cast<int>(suggestions.size()), 0, "empty suggestions");
}

} /* anonymous namespace */

int RunWdTagNamesTests()
{
	g_nFailures = 0;
	TestNormalize();
	TestParseSuggestionsJson();
	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "WdTagNamesTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("WdTagNamesTest: all tests passed\n");
	}
	return g_nFailures;
}
