#include "AiModelStatus.h"

#include <cstdio>

namespace {

int g_nFailures = 0;

void ExpectEqAction(
	EAiModelStatusApplyAction eActual,
	EAiModelStatusApplyAction eExpected,
	const char*               pszMessage)
{
	if (eActual != eExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %d, got %d)\n",
			pszMessage,
			static_cast<int>(eExpected),
			static_cast<int>(eActual));
	}
}

void TestDecideAiModelStatusApply()
{
	ExpectEqAction(
		DecideAiModelStatusApply(1u, 1u, false),
		EAiModelStatusApplyAction::ApplyReport,
		"matching generation applies report");

	ExpectEqAction(
		DecideAiModelStatusApply(1u, 2u, false),
		EAiModelStatusApplyAction::Ignore,
		"stale generation is ignored");

	ExpectEqAction(
		DecideAiModelStatusApply(1u, 2u, true),
		EAiModelStatusApplyAction::RefreshAgain,
		"queued refresh wins over stale generation");

	ExpectEqAction(
		DecideAiModelStatusApply(3u, 3u, true),
		EAiModelStatusApplyAction::RefreshAgain,
		"queued refresh wins even when generation matches");
}

} /* anonymous namespace */

int RunAiModelStatusTests()
{
	g_nFailures = 0;
	TestDecideAiModelStatusApply();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "AiModelStatusTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("AiModelStatusTest: all tests passed\n");
	}
	return g_nFailures;
}
