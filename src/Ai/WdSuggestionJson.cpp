#include "Ai/WdSuggestionJson.h"

#include "Ai/WdTagNames.h"

#include <cctype>
#include <cstdlib>

namespace {

float ParseJsonNumber(const std::string& sText, size_t nPos, size_t* pnEnd)
{
	if (NULL != pnEnd)
	{
		*pnEnd = nPos;
	}
	char* pEnd = NULL;
	const double dValue = strtod(sText.c_str() + nPos, &pEnd);
	if (NULL == pEnd || pEnd == sText.c_str() + nPos)
	{
		return 0.0f;
	}
	if (NULL != pnEnd)
	{
		*pnEnd = static_cast<size_t>(pEnd - sText.c_str());
	}
	return static_cast<float>(dValue);
}

std::string ParseJsonString(const std::string& sText, size_t nPos, size_t* pnEnd)
{
	if (NULL != pnEnd)
	{
		*pnEnd = nPos;
	}
	while (nPos < sText.size() && isspace(static_cast<unsigned char>(sText[nPos])))
	{
		++nPos;
	}
	if (nPos >= sText.size() || '"' != sText[nPos])
	{
		return std::string();
	}
	++nPos;
	std::string sOut;
	while (nPos < sText.size())
	{
		const char c = sText[nPos];
		if ('"' == c)
		{
			if (NULL != pnEnd)
			{
				*pnEnd = nPos + 1;
			}
			return sOut;
		}
		if ('\\' == c && nPos + 1 < sText.size())
		{
			++nPos;
			sOut += sText[nPos];
		}
		else
		{
			sOut += c;
		}
		++nPos;
	}
	return std::string();
}

} /* anonymous namespace */

namespace Wd
{

bool ParseSuggestionsJson(
	const std::string&            sJson,
	std::vector<CTagSuggestion>* pOut,
	std::string*                  psError)
{
	if (NULL == pOut)
	{
		return false;
	}
	pOut->clear();

	const size_t nErrKey = sJson.find("\"error\"");
	if (std::string::npos != nErrKey)
	{
		size_t nEnd = 0;
		const size_t nColon = sJson.find(':', nErrKey);
		if (std::string::npos != nColon)
		{
			const std::string sErr = ParseJsonString(sJson, nColon + 1, &nEnd);
			if (NULL != psError && !sErr.empty())
			{
				*psError = sErr;
			}
		}
	}

	const size_t nArrKey = sJson.find("\"suggestions\"");
	if (std::string::npos == nArrKey)
	{
		return false;
	}
	size_t nPos = sJson.find('[', nArrKey);
	if (std::string::npos == nPos)
	{
		return false;
	}
	++nPos;

	while (nPos < sJson.size())
	{
		while (nPos < sJson.size()
			&& (isspace(static_cast<unsigned char>(sJson[nPos])) || ',' == sJson[nPos]))
		{
			++nPos;
		}
		if (nPos >= sJson.size() || ']' == sJson[nPos])
		{
			break;
		}
		if ('{' != sJson[nPos])
		{
			break;
		}

		CTagSuggestion item;
		item.eSource = EInterrogationSource::Primary;
		item.fScore  = 0.0f;

		const size_t nTagKey = sJson.find("\"tag\"", nPos);
		if (std::string::npos != nTagKey)
		{
			size_t nEnd = 0;
			const size_t nColon = sJson.find(':', nTagKey);
			if (std::string::npos != nColon)
			{
				item.sTag = WdTagNames::Normalize(ParseJsonString(sJson, nColon + 1, &nEnd));
			}
		}

		const size_t nScoreKey = sJson.find("\"score\"", nPos);
		if (std::string::npos != nScoreKey)
		{
			size_t nEnd = 0;
			const size_t nColon = sJson.find(':', nScoreKey);
			if (std::string::npos != nColon)
			{
				item.fScore = ParseJsonNumber(sJson, nColon + 1, &nEnd);
			}
		}

		const size_t nObjEnd = sJson.find('}', nPos);
		if (!item.sTag.empty())
		{
			pOut->push_back(item);
		}
		if (std::string::npos == nObjEnd)
		{
			break;
		}
		nPos = nObjEnd + 1;
	}

	return true;
}

} /* namespace Wd */
