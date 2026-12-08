#include "Media/OpenWithDefaultApp.h"

#include <cstdio>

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

void TestRejectsEmptyPath()
{
	ExpectTrue(!OpenWithDefaultApp::Open(""), "empty path fails");
}

} /* anonymous namespace */

int RunOpenWithDefaultAppTests()
{
	g_nFailures = 0;
	TestRejectsEmptyPath();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "OpenWithDefaultAppTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("OpenWithDefaultAppTest: all passed\n");
	}
	return g_nFailures;
}
