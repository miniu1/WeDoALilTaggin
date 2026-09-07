#ifndef TAG_NAME_PREFIX_INDEX_H
#define TAG_NAME_PREFIX_INDEX_H

#include <cstddef>
#include <string>
#include <vector>

/* ========================================================================= */
/* =========================== TagNamePrefixIndex ========================== */
/* ========================================================================= */
/* Sorted tag-name helpers for autocomplete. Matching is ASCII
   case-insensitive (aligned with SearchEngine / Windows autocomplete). */
/* ========================================================================= */
namespace TagNamePrefixIndex
{

static const size_t kTagAutocompleteMaxResults = 20;

std::string ToLowerAscii(const std::string& sIn);

/* Case-insensitive lexicographic order for ASCII. */
bool AsciiLessCI(const std::string& sLeft, const std::string& sRight);

bool StartsWithCI(const std::string& sHay, const std::string& sPrefix);

bool AsciiEqualCI(const std::string& sLeft, const std::string& sRight);

/* rSortedNames must already be sorted with AsciiLessCI. True when sName
   matches an entry (ASCII case-insensitive). Empty sName never matches. */
bool FindNameEqualCI(
	const std::vector<std::string>& rSortedNames,
	const std::string&              sName);

/* Sort in place using AsciiLessCI and drop case-insensitive duplicates
   (keeps the first casing encountered after the sort). */
void SortUnique(std::vector<std::string>& rNames);

/* rSortedNames must already be sorted with AsciiLessCI. Returns up to
   unMaxResults names whose prefix matches sPrefix (case-insensitive).
   Empty prefix returns the first unMaxResults names. */
std::vector<std::string> NamesMatchingPrefix(
	const std::vector<std::string>& rSortedNames,
	const std::string&              sPrefix,
	size_t                          unMaxResults = kTagAutocompleteMaxResults);

/* Merge two already-sorted, already-filtered match lists with
   case-insensitive dedupe. Prefer left casing on conflict. */
std::vector<std::string> MergeMatchedNameLists(
	const std::vector<std::string>& rLeftMatches,
	const std::vector<std::string>& rRightMatches,
	size_t                          unMaxResults = kTagAutocompleteMaxResults);

/* Prefix-match each sorted source, then merge via MergeMatchedNameLists. */
std::vector<std::string> MergeNamesMatchingPrefix(
	const std::vector<std::string>& rSortedLeft,
	const std::vector<std::string>& rSortedRight,
	const std::string&              sPrefix,
	size_t                          unMaxResults = kTagAutocompleteMaxResults);

} /* namespace TagNamePrefixIndex */

#endif
