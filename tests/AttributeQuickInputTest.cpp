#include "AttributeQuickInput.h"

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

void TestTrim()
{
	ExpectEqString(
		AttributeQuickInputParse::Trim("  hair_color  "),
		"hair_color",
		"trim surrounding spaces");
	ExpectEqString(
		AttributeQuickInputParse::Trim("\tblue\r\n"),
		"blue",
		"trim tabs and newlines");
	ExpectEqString(
		AttributeQuickInputParse::Trim("   "),
		"",
		"all whitespace trims to empty");
}

void TestParseCompactNameValue()
{
	AttributeQuickInput parsed;

	ExpectTrue(
		AttributeQuickInputParse::Parse("hair_color: blue", parsed),
		"parse hair_color: blue");
	ExpectEqString(parsed.sName, "hair_color", "compact name");
	ExpectEqSize(parsed.values.size(), 1, "one value");
	if (1 == parsed.values.size())
	{
		ExpectEqString(parsed.values[0], "blue", "compact value");
	}
	ExpectTrue(
		AttributeQuickInputParse::IsComplete(parsed),
		"hair_color: blue is complete");
	ExpectTrue(
		!AttributeQuickInputParse::HasNameWithoutValues(parsed),
		"complete input does not open the value form");
}

void TestParseWhitespaceAroundColon()
{
	AttributeQuickInput parsed;

	ExpectTrue(
		AttributeQuickInputParse::Parse("  hair_color : blue  ", parsed),
		"parse spaced colon");
	ExpectEqString(parsed.sName, "hair_color", "spaced name");
	ExpectEqSize(parsed.values.size(), 1, "spaced one value");
	if (1 == parsed.values.size())
	{
		ExpectEqString(parsed.values[0], "blue", "spaced value");
	}

	ExpectTrue(
		AttributeQuickInputParse::Parse("hair_color:blue", parsed),
		"parse no-space colon");
	ExpectEqString(parsed.sName, "hair_color", "tight name");
	ExpectEqSize(parsed.values.size(), 1, "tight one value");
	if (1 == parsed.values.size())
	{
		ExpectEqString(parsed.values[0], "blue", "tight value");
	}
}

void TestParseNameOnly()
{
	AttributeQuickInput parsed;

	ExpectTrue(
		AttributeQuickInputParse::Parse("hair_color", parsed),
		"parse name only");
	ExpectEqString(parsed.sName, "hair_color", "name-only name");
	ExpectEqSize(parsed.values.size(), 0, "name-only has no values");
	ExpectTrue(
		!AttributeQuickInputParse::IsComplete(parsed),
		"name only is incomplete");
	ExpectTrue(
		AttributeQuickInputParse::HasNameWithoutValues(parsed),
		"hair_color opens the value form");

	ExpectTrue(
		AttributeQuickInputParse::Parse("hair_color:", parsed),
		"parse name with empty value");
	ExpectEqString(parsed.sName, "hair_color", "empty-value name");
	ExpectEqSize(parsed.values.size(), 0, "empty value yields no values");
	ExpectTrue(
		!AttributeQuickInputParse::IsComplete(parsed),
		"empty value is incomplete");
	ExpectTrue(
		AttributeQuickInputParse::HasNameWithoutValues(parsed),
		"hair_color: opens the value form");

	ExpectTrue(
		AttributeQuickInputParse::Parse("hair_color:   ", parsed),
		"parse name with whitespace after colon");
	ExpectEqString(parsed.sName, "hair_color", "whitespace-after-colon name");
	ExpectEqSize(parsed.values.size(), 0, "whitespace after colon is not a value");
	ExpectTrue(
		AttributeQuickInputParse::HasNameWithoutValues(parsed),
		"hair_color:   opens the value form");

	ExpectTrue(
		AttributeQuickInputParse::Parse("hair_color:\t", parsed),
		"parse name with tab after colon");
	ExpectEqSize(parsed.values.size(), 0, "tab after colon is not a value");
	ExpectTrue(
		AttributeQuickInputParse::HasNameWithoutValues(parsed),
		"hair_color:\\t opens the value form");
}

void TestParseRejectsEmptyName()
{
	AttributeQuickInput parsed;

	ExpectTrue(
		!AttributeQuickInputParse::Parse("", parsed),
		"empty string fails");
	ExpectTrue(
		!AttributeQuickInputParse::Parse("   ", parsed),
		"whitespace-only fails");
	ExpectTrue(
		!AttributeQuickInputParse::Parse(": blue", parsed),
		"value without name fails");
}

void TestParseCommaSeparatedValues()
{
	AttributeQuickInput parsed;

	ExpectTrue(
		AttributeQuickInputParse::Parse("eyes: green, blue", parsed),
		"parse comma list");
	ExpectEqString(parsed.sName, "eyes", "comma-list name");
	ExpectEqSize(parsed.values.size(), 2, "two values");
	if (2 == parsed.values.size())
	{
		ExpectEqString(parsed.values[0], "green", "first comma value");
		ExpectEqString(parsed.values[1], "blue", "second comma value");
	}

	ExpectTrue(
		AttributeQuickInputParse::Parse("eyes: green,,  blue", parsed),
		"skip empty comma tokens");
	ExpectEqSize(parsed.values.size(), 2, "empty tokens skipped");
}

void TestParseColonInValue()
{
	AttributeQuickInput parsed;

	ExpectTrue(
		AttributeQuickInputParse::Parse("url: http://example.com", parsed),
		"parse colon in value");
	ExpectEqString(parsed.sName, "url", "url name");
	ExpectEqSize(parsed.values.size(), 1, "url one value");
	if (1 == parsed.values.size())
	{
		ExpectEqString(
			parsed.values[0],
			"http://example.com",
			"value keeps extra colons");
	}
}

void TestMatches()
{
	AttributeQuickInput parsed;
	AttributeQuickInputParse::Parse("hair_color: blue", parsed);

	std::vector<std::string> matching;
	matching.push_back("blue");
	ExpectTrue(
		AttributeQuickInputParse::Matches(parsed, "hair_color", matching),
		"matches same name and value");

	std::vector<std::string> wrongValue;
	wrongValue.push_back("green");
	ExpectTrue(
		!AttributeQuickInputParse::Matches(parsed, "hair_color", wrongValue),
		"rejects different value");

	ExpectTrue(
		!AttributeQuickInputParse::Matches(parsed, "eye_color", matching),
		"rejects different name");

	std::vector<std::string> extra;
	extra.push_back("blue");
	extra.push_back("green");
	ExpectTrue(
		!AttributeQuickInputParse::Matches(parsed, "hair_color", extra),
		"rejects extra values");
}

} /* anonymous namespace */

int RunAttributeQuickInputTests()
{
	g_nFailures = 0;
	TestTrim();
	TestParseCompactNameValue();
	TestParseWhitespaceAroundColon();
	TestParseNameOnly();
	TestParseRejectsEmptyName();
	TestParseCommaSeparatedValues();
	TestParseColonInValue();
	TestMatches();
	return g_nFailures;
}
