#include "TagNamePrefixIndex.h"

#include <algorithm>
#include <cctype>

namespace TagNamePrefixIndex
{

std::string ToLowerAscii(const std::string& sIn)
{
	std::string s = sIn;
	for (size_t i = 0; i < s.size(); ++i)
	{
		s[i] = static_cast<char>(
			std::tolower(static_cast<unsigned char>(s[i])));
	}
	return s;
}

bool AsciiLessCI(const std::string& sLeft, const std::string& sRight)
{
	const size_t unLeftLen  = sLeft.size();
	const size_t unRightLen = sRight.size();
	const size_t unMinLen =
		(unLeftLen < unRightLen) ? unLeftLen : unRightLen;

	bool bLess = false;
	bool bDone = false;

	for (size_t i = 0; i < unMinLen; ++i)
	{
		const char cLeft = static_cast<char>(
			std::tolower(static_cast<unsigned char>(sLeft[i])));
		const char cRight = static_cast<char>(
			std::tolower(static_cast<unsigned char>(sRight[i])));
		if (cLeft < cRight)
		{
			bLess = true;
			bDone = true;
			break;
		}
		else if (cLeft > cRight)
		{
			bLess = false;
			bDone = true;
			break;
		}
	}

	if (!bDone)
	{
		bLess = (unLeftLen < unRightLen);
	}

	return bLess;
}

bool StartsWithCI(const std::string& sHay, const std::string& sPrefix)
{
	bool bStartsWith = true;

	if (sPrefix.size() > sHay.size())
	{
		bStartsWith = false;
	}
	else
	{
		for (size_t i = 0; i < sPrefix.size(); ++i)
		{
			const char cHay = static_cast<char>(
				std::tolower(static_cast<unsigned char>(sHay[i])));
			const char cPrefix = static_cast<char>(
				std::tolower(static_cast<unsigned char>(sPrefix[i])));
			if (cHay != cPrefix)
			{
				bStartsWith = false;
				break;
			}
		}
	}

	return bStartsWith;
}

bool AsciiEqualCI(const std::string& sLeft, const std::string& sRight)
{
	return !AsciiLessCI(sLeft, sRight) && !AsciiLessCI(sRight, sLeft);
}

bool FindNameEqualCI(
	const std::vector<std::string>& rSortedNames,
	const std::string&              sName)
{
	bool bFound = false;

	if (sName.empty() || rSortedNames.empty())
	{
	}
	else
	{
		const std::vector<std::string>::const_iterator it = std::lower_bound(
			rSortedNames.begin(),
			rSortedNames.end(),
			sName,
			AsciiLessCI);
		if (it != rSortedNames.end() && AsciiEqualCI(*it, sName))
		{
			bFound = true;
		}
	}

	return bFound;
}

void SortUnique(std::vector<std::string>& rNames)
{
	std::sort(rNames.begin(), rNames.end(), AsciiLessCI);
	rNames.erase(
		std::unique(rNames.begin(), rNames.end(), AsciiEqualCI),
		rNames.end());
}

std::vector<std::string> NamesMatchingPrefix(
	const std::vector<std::string>& rSortedNames,
	const std::string&              sPrefix,
	size_t                          unMaxResults)
{
	std::vector<std::string> matches;

	if (0 == unMaxResults)
	{
	}
	else if (rSortedNames.empty())
	{
	}
	else if (sPrefix.empty())
	{
		const size_t unCount =
			(rSortedNames.size() < unMaxResults) ? rSortedNames.size()
							     : unMaxResults;
		matches.assign(rSortedNames.begin(), rSortedNames.begin() + static_cast<std::ptrdiff_t>(unCount));
	}
	else
	{
		const std::vector<std::string>::const_iterator itBegin =
			std::lower_bound(
				rSortedNames.begin(),
				rSortedNames.end(),
				sPrefix,
				AsciiLessCI);

		for (std::vector<std::string>::const_iterator it = itBegin;
			 it != rSortedNames.end() && matches.size() < unMaxResults;
			 ++it)
		{
			if (!StartsWithCI(*it, sPrefix))
			{
				break;
			}
			matches.push_back(*it);
		}
	}

	return matches;
}

std::vector<std::string> MergeMatchedNameLists(
	const std::vector<std::string>& rLeftMatches,
	const std::vector<std::string>& rRightMatches,
	size_t                          unMaxResults)
{
	std::vector<std::string> merged;

	if (0 == unMaxResults)
	{
	}
	else
	{
		size_t unLeft  = 0;
		size_t unRight = 0;
		while (merged.size() < unMaxResults
			&& (unLeft < rLeftMatches.size() || unRight < rRightMatches.size()))
		{
			if (unLeft >= rLeftMatches.size())
			{
				merged.push_back(rRightMatches[unRight]);
				++unRight;
			}
			else if (unRight >= rRightMatches.size())
			{
				merged.push_back(rLeftMatches[unLeft]);
				++unLeft;
			}
			else if (AsciiEqualCI(rLeftMatches[unLeft], rRightMatches[unRight]))
			{
				merged.push_back(rLeftMatches[unLeft]);
				++unLeft;
				++unRight;
			}
			else if (AsciiLessCI(rLeftMatches[unLeft], rRightMatches[unRight]))
			{
				merged.push_back(rLeftMatches[unLeft]);
				++unLeft;
			}
			else
			{
				merged.push_back(rRightMatches[unRight]);
				++unRight;
			}
		}
	}

	return merged;
}

std::vector<std::string> MergeNamesMatchingPrefix(
	const std::vector<std::string>& rSortedLeft,
	const std::vector<std::string>& rSortedRight,
	const std::string&              sPrefix,
	size_t                          unMaxResults)
{
	return MergeMatchedNameLists(
		NamesMatchingPrefix(rSortedLeft, sPrefix, unMaxResults),
		NamesMatchingPrefix(rSortedRight, sPrefix, unMaxResults),
		unMaxResults);
}

} /* namespace TagNamePrefixIndex */
