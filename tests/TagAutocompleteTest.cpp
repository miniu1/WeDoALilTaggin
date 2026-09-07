#include "Models/TagNamePrefixIndex.h"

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

std::vector<std::string> MakeSortedCatalog()
{
	std::vector<std::string> names;
	names.push_back("zebra");
	names.push_back("apple");
	names.push_back("category");
	names.push_back("cat");
	names.push_back("abacus");
	names.push_back("about");
	names.push_back("above");
	TagNamePrefixIndex::SortUnique(names);
	return names;
}

void TestPrefixMatchAndOrder()
{
	const std::vector<std::string> catalog = MakeSortedCatalog();
	const std::vector<std::string> matches =
		TagNamePrefixIndex::NamesMatchingPrefix(catalog, "ab", 20);

	ExpectEqSize(matches.size(), 3, "ab prefix yields three tags");
	if (3 == matches.size())
	{
		ExpectEqString(matches[0], "abacus", "first ab match");
		ExpectEqString(matches[1], "about", "second ab match");
		ExpectEqString(matches[2], "above", "third ab match");
	}
}

void TestMaxResultsClamp()
{
	const std::vector<std::string> catalog = MakeSortedCatalog();
	const std::vector<std::string> matches =
		TagNamePrefixIndex::NamesMatchingPrefix(catalog, "ab", 2);

	ExpectEqSize(matches.size(), 2, "max results clamps to 2");
	if (2 == matches.size())
	{
		ExpectEqString(matches[0], "abacus", "clamped first");
		ExpectEqString(matches[1], "about", "clamped second");
	}
}

void TestCaseInsensitivePrefix()
{
	const std::vector<std::string> catalog = MakeSortedCatalog();
	const std::vector<std::string> matches =
		TagNamePrefixIndex::NamesMatchingPrefix(catalog, "Cat", 20);

	ExpectEqSize(matches.size(), 2, "Cat matches cat and category");
	if (2 == matches.size())
	{
		ExpectEqString(matches[0], "cat", "CI first match preserves casing");
		ExpectEqString(matches[1], "category", "CI second match");
	}
}

void TestEmptyPrefixReturnsCappedHead()
{
	const std::vector<std::string> catalog = MakeSortedCatalog();
	const std::vector<std::string> matches =
		TagNamePrefixIndex::NamesMatchingPrefix(catalog, "", 3);

	ExpectEqSize(matches.size(), 3, "empty prefix returns capped head");
	if (3 == matches.size())
	{
		ExpectEqString(matches[0], "abacus", "empty prefix first");
		ExpectEqString(matches[1], "about", "empty prefix second");
		ExpectEqString(matches[2], "above", "empty prefix third");
	}
}

void TestNoMatchAndZeroMax()
{
	const std::vector<std::string> catalog = MakeSortedCatalog();
	const std::vector<std::string> none =
		TagNamePrefixIndex::NamesMatchingPrefix(catalog, "qqq", 20);
	ExpectEqSize(none.size(), 0, "unknown prefix yields empty");

	const std::vector<std::string> zeroMax =
		TagNamePrefixIndex::NamesMatchingPrefix(catalog, "ab", 0);
	ExpectEqSize(zeroMax.size(), 0, "zero max yields empty");
}

void TestSortUniqueRemovesExactDuplicates()
{
	std::vector<std::string> names;
	names.push_back("dog");
	names.push_back("cat");
	names.push_back("dog");
	TagNamePrefixIndex::SortUnique(names);

	ExpectEqSize(names.size(), 2, "exact duplicates removed");
	ExpectTrue(
		TagNamePrefixIndex::AsciiLessCI(names[0], names[1])
			|| names[0] == names[1],
		"sorted after unique");
}

void TestSortUniqueRemovesCaseInsensitiveDuplicates()
{
	std::vector<std::string> names;
	names.push_back("Dog");
	names.push_back("dog");
	names.push_back("DOG");
	TagNamePrefixIndex::SortUnique(names);

	ExpectEqSize(names.size(), 1, "CI duplicates collapse to one");
}

void TestDirtyRebuildSimulation()
{
	std::vector<std::string> names;
	names.push_back("alpha");
	names.push_back("beta");
	TagNamePrefixIndex::SortUnique(names);

	std::vector<std::string> before =
		TagNamePrefixIndex::NamesMatchingPrefix(names, "g", 20);
	ExpectEqSize(before.size(), 0, "gamma absent before rebuild");

	names.push_back("gamma");
	TagNamePrefixIndex::SortUnique(names);

	std::vector<std::string> after =
		TagNamePrefixIndex::NamesMatchingPrefix(names, "g", 20);
	ExpectEqSize(after.size(), 1, "gamma present after rebuild");
	if (1 == after.size())
	{
		ExpectEqString(after[0], "gamma", "rebuilt gamma match");
	}
}

void TestMergeUnionAndDedupe()
{
	std::vector<std::string> catalog;
	catalog.push_back("solo");
	catalog.push_back("Cat");
	TagNamePrefixIndex::SortUnique(catalog);

	std::vector<std::string> dd;
	dd.push_back("cat");
	dd.push_back("category");
	dd.push_back("dog");
	TagNamePrefixIndex::SortUnique(dd);

	const std::vector<std::string> merged =
		TagNamePrefixIndex::MergeNamesMatchingPrefix(catalog, dd, "c", 20);

	ExpectEqSize(merged.size(), 2, "merge yields cat + category once");
	if (2 == merged.size())
	{
		ExpectEqString(merged[0], "Cat", "prefer catalog casing on dedupe");
		ExpectEqString(merged[1], "category", "dd-only category included");
	}

	const std::vector<std::string> ddOnly =
		TagNamePrefixIndex::MergeNamesMatchingPrefix(catalog, dd, "d", 20);
	ExpectEqSize(ddOnly.size(), 1, "dd-only dog match");
	if (1 == ddOnly.size())
	{
		ExpectEqString(ddOnly[0], "dog", "dd-only dog value");
	}
}

void TestFindNameEqualCI()
{
	std::vector<std::string> names;
	names.push_back("1Girl");
	names.push_back("solo");
	names.push_back("smile");
	TagNamePrefixIndex::SortUnique(names);

	ExpectTrue(
		TagNamePrefixIndex::FindNameEqualCI(names, "1girl"),
		"CI exact match finds 1Girl");
	ExpectTrue(
		TagNamePrefixIndex::FindNameEqualCI(names, "1Girl"),
		"same casing still matches");
	ExpectTrue(
		!TagNamePrefixIndex::FindNameEqualCI(names, "1gi"),
		"prefix is not an exact match");
	ExpectTrue(
		!TagNamePrefixIndex::FindNameEqualCI(names, ""),
		"empty name never matches");
	ExpectTrue(
		!TagNamePrefixIndex::FindNameEqualCI(names, "missing"),
		"unknown name is not found");

	std::vector<std::string> emptyNames;
	ExpectTrue(
		!TagNamePrefixIndex::FindNameEqualCI(emptyNames, "solo"),
		"empty catalog never matches");
}

void TestMergeRespectsMaxResults()
{
	std::vector<std::string> catalog;
	catalog.push_back("aa");
	catalog.push_back("ac");
	TagNamePrefixIndex::SortUnique(catalog);

	std::vector<std::string> dd;
	dd.push_back("ab");
	dd.push_back("ad");
	TagNamePrefixIndex::SortUnique(dd);

	const std::vector<std::string> merged =
		TagNamePrefixIndex::MergeNamesMatchingPrefix(catalog, dd, "a", 3);

	ExpectEqSize(merged.size(), 3, "merge clamps to max");
	if (3 == merged.size())
	{
		ExpectEqString(merged[0], "aa", "merge clamp 0");
		ExpectEqString(merged[1], "ab", "merge clamp 1");
		ExpectEqString(merged[2], "ac", "merge clamp 2");
	}
}

} /* anonymous namespace */

int RunTagAutocompleteTests()
{
	g_nFailures = 0;
	TestPrefixMatchAndOrder();
	TestMaxResultsClamp();
	TestCaseInsensitivePrefix();
	TestEmptyPrefixReturnsCappedHead();
	TestNoMatchAndZeroMax();
	TestSortUniqueRemovesExactDuplicates();
	TestSortUniqueRemovesCaseInsensitiveDuplicates();
	TestDirtyRebuildSimulation();
	TestMergeUnionAndDedupe();
	TestFindNameEqualCI();
	TestMergeRespectsMaxResults();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "TagAutocompleteTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("TagAutocompleteTest: all tests passed\n");
	}
	return g_nFailures;
}
