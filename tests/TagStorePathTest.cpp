#include "TagStorePath.h"

#include <cstdio>
#include <string>

namespace
{

int g_nFailures = 0;

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void TestOverrideWins()
{
	const std::string sPath = ResolveTagStoreDatabasePath(
		"C:\\tmp\\override.db",
		"C:\\exe",
		"C:\\env\\env.db");
	ExpectTrue(sPath == "C:\\tmp\\override.db", "explicit override wins over env and exe dir");
}

void TestEnvironmentWinsWithoutOverride()
{
	const std::string sPath = ResolveTagStoreDatabasePath(
		NULL,
		"C:\\exe",
		"D:\\env\\tags.db");
	ExpectTrue(sPath == "D:\\env\\tags.db", "environment value wins when override is empty");
}

void TestFallbackFilename()
{
	const std::string sPath = ResolveTagStoreDatabasePath(NULL, NULL, NULL);
	ExpectTrue(
		sPath == TAG_STORE_DEFAULT_FILENAME,
		"fallback is Tags.db when no override, env, or existing file beside exe");
}

} /* anonymous namespace */

int RunTagStorePathTests()
{
	g_nFailures = 0;
	TestOverrideWins();
	TestEnvironmentWinsWithoutOverride();
	TestFallbackFilename();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "TagStorePathTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("TagStorePathTest: all tests passed\n");
	}
	return g_nFailures;
}
