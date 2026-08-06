#include "Ai/AiThreadSafety.h"

#include <cstdio>
#include <thread>

namespace {

int g_nFailures = 0;

void ExpectTrue(bool bValue, const char* pszMessage)
{
	if (!bValue)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void TestManagersMutexIsRecursive()
{
	AiThreadSafety::Lock outer;
	{
		AiThreadSafety::Lock inner;
	}
	ExpectTrue(true, "nested AiThreadSafety::Lock must not deadlock");
}

void TestManagersMutexSerializesWriters()
{
	const int knIterations = 2000;
	int nCounter = 0;

	auto fnWorker = [&nCounter, knIterations]()
	{
		for (int i = 0; i < knIterations; ++i)
		{
			AiThreadSafety::Lock guard;
			const int nValue = nCounter;
			nCounter = nValue + 1;
		}
	};

	std::thread threadA(fnWorker);
	std::thread threadB(fnWorker);
	threadA.join();
	threadB.join();

	ExpectTrue(
		nCounter == (knIterations * 2),
		"ManagersMutex must serialize concurrent increments");
}

} /* anonymous namespace */

int RunAiThreadSafetyTests()
{
	g_nFailures = 0;
	TestManagersMutexIsRecursive();
	TestManagersMutexSerializesWriters();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "AiThreadSafetyTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("AiThreadSafetyTest: all tests passed\n");
	}
	return g_nFailures;
}
