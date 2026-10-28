#include "Ai/SpatialCamJson.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace SpatialCamJson
{

namespace {

void SkipWs(const std::string& s, size_t& nPos)
{
	while (nPos < s.size() && std::isspace(static_cast<unsigned char>(s[nPos])))
	{
		++nPos;
	}
}

bool MatchLiteral(const std::string& s, size_t& nPos, const char* pszLit)
{
	SkipWs(s, nPos);
	const size_t nLen = std::strlen(pszLit);
	if (nPos + nLen > s.size())
	{
		return false;
	}
	if (0 != s.compare(nPos, nLen, pszLit))
	{
		return false;
	}
	nPos += nLen;
	return true;
}

bool ParseJsonString(const std::string& s, size_t& nPos, std::string& sOut)
{
	bool bOk = false;
	SkipWs(s, nPos);
	if (nPos < s.size() && '"' == s[nPos])
	{
		++nPos;
		sOut.clear();
		while (nPos < s.size())
		{
			const char c = s[nPos++];
			if ('\\' == c && nPos < s.size())
			{
				sOut.push_back(s[nPos++]);
			}
			else if ('"' == c)
			{
				bOk = true;
				break;
			}
			else
			{
				sOut.push_back(c);
			}
		}
	}
	return bOk;
}

bool ParseJsonNumber(const std::string& s, size_t& nPos, double& dOut)
{
	SkipWs(s, nPos);
	char* pEnd = NULL;
	dOut = std::strtod(s.c_str() + nPos, &pEnd);
	if (pEnd == s.c_str() + nPos)
	{
		return false;
	}
	nPos = static_cast<size_t>(pEnd - s.c_str());
	return true;
}

bool FindKey(const std::string& s, size_t nFrom, const char* pszKey, size_t& nValuePos)
{
	const std::string sNeedle = std::string("\"") + pszKey + "\"";
	const size_t nAt = s.find(sNeedle, nFrom);
	if (std::string::npos == nAt)
	{
		return false;
	}
	nValuePos = nAt + sNeedle.size();
	SkipWs(s, nValuePos);
	if (nValuePos >= s.size() || ':' != s[nValuePos])
	{
		return false;
	}
	++nValuePos;
	SkipWs(s, nValuePos);
	return true;
}

bool ParseUintField(
	const std::string& sObject,
	const char*        pszKey,
	unsigned int&      unOut)
{
	size_t nPos = 0;
	double dVal = 0.0;
	bool bOk = false;
	if (FindKey(sObject, 0, pszKey, nPos) && ParseJsonNumber(sObject, nPos, dVal))
	{
		if (dVal >= 0.0)
		{
			unOut = static_cast<unsigned int>(dVal);
			bOk = true;
		}
	}
	return bOk;
}

bool ExtractObjectSlice(
	const std::string& s,
	size_t             nStart,
	std::string&       sObject,
	size_t&            nEnd)
{
	SkipWs(s, nStart);
	if (nStart >= s.size() || '{' != s[nStart])
	{
		return false;
	}
	int nDepth = 0;
	size_t i = nStart;
	for (; i < s.size(); ++i)
	{
		if ('{' == s[i])
		{
			++nDepth;
		}
		else if ('}' == s[i])
		{
			--nDepth;
			if (0 == nDepth)
			{
				sObject = s.substr(nStart, i - nStart + 1);
				nEnd = i + 1;
				return true;
			}
		}
	}
	return false;
}

bool ParseFloatArray(const std::string& s, size_t& nPos, std::vector<float>& rOut)
{
	rOut.clear();
	if (!MatchLiteral(s, nPos, "["))
	{
		return false;
	}
	SkipWs(s, nPos);
	if (MatchLiteral(s, nPos, "]"))
	{
		return true;
	}
	for (;;)
	{
		double dVal = 0.0;
		if (!ParseJsonNumber(s, nPos, dVal))
		{
			return false;
		}
		rOut.push_back(static_cast<float>(dVal));
		SkipWs(s, nPos);
		if (nPos < s.size() && ',' == s[nPos])
		{
			++nPos;
			continue;
		}
		break;
	}
	return MatchLiteral(s, nPos, "]");
}

bool ParseSpatialObject(const std::string& sSpatial, CSpatialHeatmap& rOut)
{
	unsigned int unW = 0;
	unsigned int unH = 0;
	if (!ParseUintField(sSpatial, "width", unW) || !ParseUintField(sSpatial, "height", unH))
	{
		return false;
	}
	size_t nPos = 0;
	if (!FindKey(sSpatial, 0, "values", nPos))
	{
		return false;
	}
	std::vector<float> values;
	if (!ParseFloatArray(sSpatial, nPos, values))
	{
		return false;
	}
	rOut.unWidth = unW;
	rOut.unHeight = unH;
	rOut.Heatmap.swap(values);
	return rOut.HasData();
}

bool ParseSpatialMeta(const std::string& sJson, CSpatialMeta& rMeta)
{
	size_t nPos = 0;
	if (!FindKey(sJson, 0, "spatial_meta", nPos))
	{
		return false;
	}
	std::string sObj;
	size_t nEnd = 0;
	if (!ExtractObjectSlice(sJson, nPos, sObj, nEnd))
	{
		return false;
	}
	ParseUintField(sObj, "model_width", rMeta.unModelWidth);
	ParseUintField(sObj, "model_height", rMeta.unModelHeight);
	ParseUintField(sObj, "content_x", rMeta.unContentX);
	ParseUintField(sObj, "content_y", rMeta.unContentY);
	ParseUintField(sObj, "content_width", rMeta.unContentWidth);
	ParseUintField(sObj, "content_height", rMeta.unContentHeight);
	return rMeta.IsValid();
}

bool ParseSuggestionObject(
	const std::string&              sObj,
	const CSpatialMeta&             rMeta,
	DeepDanbooruTagSuggestion&      rOut)
{
	size_t nPos = 0;
	std::string sTag;
	if (!FindKey(sObj, 0, "tag", nPos) || !ParseJsonString(sObj, nPos, sTag) || sTag.empty())
	{
		return false;
	}
	double dScore = 0.0;
	nPos = 0;
	if (!FindKey(sObj, 0, "score", nPos) || !ParseJsonNumber(sObj, nPos, dScore))
	{
		return false;
	}
	rOut.sTag = sTag;
	rOut.fScore = static_cast<float>(dScore);
	rOut.sSource = "danbooru";
	rOut.Heatmap = CSpatialHeatmap();

	nPos = 0;
	if (FindKey(sObj, 0, "spatial", nPos))
	{
		std::string sSpatial;
		size_t nEnd = 0;
		if (ExtractObjectSlice(sObj, nPos, sSpatial, nEnd)
			&& ParseSpatialObject(sSpatial, rOut.Heatmap))
		{
			rOut.Heatmap.Meta = rMeta;
		}
	}
	return true;
}

bool ParseArrayOfObjects(
	const std::string& sJson,
	const char*        pszArrayKey,
	const CSpatialMeta& rMeta,
	std::vector<DeepDanbooruTagSuggestion>& rOut)
{
	rOut.clear();
	size_t nPos = 0;
	if (!FindKey(sJson, 0, pszArrayKey, nPos))
	{
		return false;
	}
	if (!MatchLiteral(sJson, nPos, "["))
	{
		return false;
	}
	SkipWs(sJson, nPos);
	if (MatchLiteral(sJson, nPos, "]"))
	{
		return true;
	}
	for (;;)
	{
		std::string sObj;
		size_t nEnd = 0;
		if (!ExtractObjectSlice(sJson, nPos, sObj, nEnd))
		{
			return false;
		}
		DeepDanbooruTagSuggestion item;
		if (ParseSuggestionObject(sObj, rMeta, item))
		{
			rOut.push_back(item);
		}
		nPos = nEnd;
		SkipWs(sJson, nPos);
		if (nPos < sJson.size() && ',' == sJson[nPos])
		{
			++nPos;
			continue;
		}
		break;
	}
	return MatchLiteral(sJson, nPos, "]");
}

} /* anonymous namespace */

bool HeatmapHasData(const CSpatialHeatmap& rHeatmap)
{
	return rHeatmap.HasData();
}

bool ParseEvaluateJson(
	const std::string&                      sJson,
	std::vector<DeepDanbooruTagSuggestion>& rOutSuggestions,
	CSpatialMeta*                           pOutMeta)
{
	CSpatialMeta meta;
	ParseSpatialMeta(sJson, meta);
	if (NULL != pOutMeta)
	{
		*pOutMeta = meta;
	}
	return ParseArrayOfObjects(sJson, "suggestions", meta, rOutSuggestions);
}

bool ParseLocalizeJson(const std::string& sJson, CLocalizeTagsResult& rOut)
{
	rOut = CLocalizeTagsResult();
	ParseSpatialMeta(sJson, rOut.Meta);

	std::vector<DeepDanbooruTagSuggestion> items;
	if (!ParseArrayOfObjects(sJson, "localizations", rOut.Meta, items))
	{
		return false;
	}
	rOut.Localizations.reserve(items.size());
	for (size_t i = 0; i < items.size(); ++i)
	{
		CTagLocalization loc;
		loc.sTag = items[i].sTag;
		loc.fModelScore = items[i].fScore;
		loc.Heatmap = items[i].Heatmap;
		rOut.Localizations.push_back(loc);
	}
	return true;
}

} /* namespace SpatialCamJson */
