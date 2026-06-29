#include "ClipProfiles.h"

#include "Util.h"

#include <fstream>
#include <sstream>

namespace
{

bool ExtractJsonNumberAfterKey(
	const std::string& sContent,
	const char*        pszKey,
	double*            pdOut)
{
	if (NULL == pdOut || NULL == pszKey)
	{
		return false;
	}
	const std::string sNeedle = std::string("\"") + pszKey + "\"";
	const size_t nKeyPos = sContent.find(sNeedle);
	if (std::string::npos == nKeyPos)
	{
		return false;
	}
	size_t nPos = sContent.find(':', nKeyPos + sNeedle.size());
	if (std::string::npos == nPos)
	{
		return false;
	}
	++nPos;
	while (nPos < sContent.size()
		&& (' ' == sContent[nPos] || '\t' == sContent[nPos]
			|| '\r' == sContent[nPos] || '\n' == sContent[nPos]))
	{
		++nPos;
	}
	if (nPos >= sContent.size())
	{
		return false;
	}
	char* pEnd = NULL;
	const double dValue = strtod(sContent.c_str() + nPos, &pEnd);
	if (pEnd == sContent.c_str() + nPos)
	{
		return false;
	}
	*pdOut = dValue;
	return true;
}

std::string ReadFileToString(const std::string& sPath)
{
	std::ifstream in(sPath.c_str());
	if (!in)
	{
		return std::string();
	}
	std::ostringstream ss;
	ss << in.rdbuf();
	return ss.str();
}

std::string ExtractObjectBlock(const std::string& sContent, const std::string& sKey)
{
	const std::string sNeedle = std::string("\"") + sKey + "\"";
	const size_t nKeyPos = sContent.find(sNeedle);
	if (std::string::npos == nKeyPos)
	{
		return std::string();
	}
	size_t nBrace = sContent.find('{', nKeyPos);
	if (std::string::npos == nBrace)
	{
		return std::string();
	}
	int nDepth = 0;
	for (size_t i = nBrace; i < sContent.size(); ++i)
	{
		if ('{' == sContent[i])
		{
			++nDepth;
		}
		else if ('}' == sContent[i])
		{
			--nDepth;
			if (0 == nDepth)
			{
				return sContent.substr(nBrace, i - nBrace + 1);
			}
		}
	}
	return std::string();
}

std::string ExtractJsonStringValue(const std::string& sContent, const char* pszKey)
{
	const std::string sNeedle = std::string("\"") + pszKey + "\"";
	const size_t nKeyPos = sContent.find(sNeedle);
	if (std::string::npos == nKeyPos)
	{
		return std::string();
	}
	size_t nPos = sContent.find(':', nKeyPos + sNeedle.size());
	if (std::string::npos == nPos)
	{
		return std::string();
	}
	++nPos;
	while (nPos < sContent.size()
		&& (' ' == sContent[nPos] || '\t' == sContent[nPos]
			|| '\r' == sContent[nPos] || '\n' == sContent[nPos]))
	{
		++nPos;
	}
	if (nPos >= sContent.size() || '"' != sContent[nPos])
	{
		return std::string();
	}
	++nPos;
	std::string sValue;
	while (nPos < sContent.size() && '"' != sContent[nPos])
	{
		if ('\\' == sContent[nPos] && nPos + 1 < sContent.size())
		{
			++nPos;
		}
		sValue += sContent[nPos];
		++nPos;
	}
	return sValue;
}

void ApplyBlockToProfile(const std::string& sBlock, ClipInterrogationProfile* pProfile)
{
	if (NULL == pProfile || sBlock.empty())
	{
		return;
	}
	double dValue = 0.0;
	if (ExtractJsonNumberAfterKey(sBlock, "prototype_floor", &dValue))
	{
		pProfile->fPrototypeFloor = static_cast<float>(dValue);
	}
	if (ExtractJsonNumberAfterKey(sBlock, "relative_margin", &dValue))
	{
		pProfile->fRelativeMargin = static_cast<float>(dValue);
	}
	if (ExtractJsonNumberAfterKey(sBlock, "ambiguity_spread", &dValue))
	{
		pProfile->fAmbiguitySpread = static_cast<float>(dValue);
	}
	const std::string sDesc = ExtractJsonStringValue(sBlock, "description");
	if (!sDesc.empty())
	{
		pProfile->sDescription = sDesc;
	}
}

} /* anonymous namespace */

std::string ClipProfilesFilePath(const std::string& sScriptsDir)
{
	return JoinPath(sScriptsDir, "profiles.json");
}

ClipInterrogationProfile ResolveClipProfile(
	const std::string& sScriptsDir,
	const std::string& sModelName)
{
	ClipInterrogationProfile profile;
	const std::string sPath = ClipProfilesFilePath(sScriptsDir);
	const std::string sContent = ReadFileToString(sPath);
	if (sContent.empty())
	{
		profile.sProfileName = "builtin";
		profile.sDescription = "profiles.json missing; using hardcoded defaults";
		return profile;
	}

	const std::string sDefaultBlock = ExtractObjectBlock(sContent, "default");
	ApplyBlockToProfile(sDefaultBlock, &profile);

	const std::string sProfilesBlock = ExtractObjectBlock(sContent, "profiles");
	if (!sProfilesBlock.empty() && !sModelName.empty())
	{
		const std::string sModelBlock = ExtractObjectBlock(sProfilesBlock, sModelName);
		if (!sModelBlock.empty())
		{
			ApplyBlockToProfile(sModelBlock, &profile);
			profile.sProfileName = sModelName;
			profile.bLoaded = true;
			return profile;
		}
	}

	profile.sProfileName = "default";
	profile.bLoaded = true;
	return profile;
}
