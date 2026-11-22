#ifndef AI_TAG_SIMILARITY_TOKEN_H
#define AI_TAG_SIMILARITY_TOKEN_H

#include "Ai/TagSimilarityConstants.h"

#include <cctype>
#include <cstring>
#include <string>

/* Peel UTF-8 U+2248 or ASCII similar: from the front of a search identifier. */
inline bool StripTagSimilarityPrefix(std::string& sIdent)
{
	bool bRet = false;
	if (sIdent.size() >= kTagSimilaritySigilUtf8Len
		&& 0 == std::memcmp(
			sIdent.data(), kTagSimilaritySigilUtf8, kTagSimilaritySigilUtf8Len))
	{
		sIdent = sIdent.substr(kTagSimilaritySigilUtf8Len);
		bRet = true;
	}
	else
	{
		const size_t unPrefixLen = std::strlen(kTagSimilarityPrefix);
		if (sIdent.size() >= unPrefixLen)
		{
			bool bMatch = true;
			for (size_t i = 0; i < unPrefixLen; ++i)
			{
				const char cA = static_cast<char>(
					std::tolower(static_cast<unsigned char>(sIdent[i])));
				const char cB = static_cast<char>(
					std::tolower(static_cast<unsigned char>(kTagSimilarityPrefix[i])));
				if (cA != cB)
				{
					bMatch = false;
					break;
				}
			}
			if (bMatch)
			{
				sIdent = sIdent.substr(unPrefixLen);
				bRet = true;
			}
		}
	}
	return bRet;
}

#endif
