#include "FakeTagStore.h"

#include <cstdint>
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

void TestFakeStoreSatisfiesITagStore()
{
	CFakeTagStore fake;
	ITagStore*    pStore = &fake;

	pStore->SaveTag(NULL);
	ExpectEqInt(fake.m_nSaveTagCalls, 1, "SaveTag dispatched through ITagStore");

	CTagStoreData storeData;
	pStore->LoadAll(storeData);
	ExpectEqInt(fake.m_nLoadAllCalls, 1, "LoadAll dispatched with CTagStoreData");
	storeData.ReleaseOwnership();

	ExpectTrue(pStore->DeleteAll(), "DeleteAll reports success");
	ExpectEqInt(fake.m_nDeleteAllCalls, 1, "DeleteAll dispatched through ITagStore");
}

void TestTagStoreDataReleaseOwnership()
{
	CTagStoreData storeData;
	PTag          pSentinel = reinterpret_cast<PTag>(static_cast<uintptr_t>(1));
	storeData.Tags().push_back(pSentinel);

	storeData.ReleaseOwnership();

	ExpectTrue(storeData.Tags().empty(), "ReleaseOwnership clears vectors without deleting pointers");
}

void TestFakeStoreLoadAllUsesSeededTags()
{
	CFakeTagStore fake;
	PTag          pSentinel = reinterpret_cast<PTag>(static_cast<uintptr_t>(2));
	fake.SeedTag(pSentinel);

	CTagStoreData storeData;
	fake.LoadAll(storeData);

	ExpectEqInt(
		static_cast<int>(storeData.Tags().size()),
		1,
		"LoadAll copies seeded tags into CTagStoreData");
	ExpectTrue(storeData.Tags()[0] == pSentinel, "seeded tag pointer is preserved");
	storeData.ReleaseOwnership();
}

void TestFakeStoreDatabasePath()
{
	CFakeTagStore fake;
	fake.SetDatabasePath("mem://catalog");
	ExpectTrue(
		std::string(fake.DatabasePath()) == "mem://catalog",
		"fake store remembers SetDatabasePath");
}

} /* anonymous namespace */

int RunSqliteTagStoreTests()
{
	g_nFailures = 0;
	TestFakeStoreSatisfiesITagStore();
	TestTagStoreDataReleaseOwnership();
	TestFakeStoreLoadAllUsesSeededTags();
	TestFakeStoreDatabasePath();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "SqliteTagStoreTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("SqliteTagStoreTest: all tests passed\n");
	}
	return g_nFailures;
}
