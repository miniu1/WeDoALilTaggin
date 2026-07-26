#ifndef AI_INTERROGATION_TYPES_H
#define AI_INTERROGATION_TYPES_H

#include <functional>
#include <string>
#include <vector>

/* Provider-neutral interrogation DTOs (no DeepDanbooru / CLIP includes). */

enum class EInterrogationSource
{
	Primary,
	Secondary
};

/* Role of a registered IAiModelBackend under CAiManager. */
enum class EAiBackendRole
{
	Primary,
	Secondary
};

/* Which registered model backend(s) should drop cached vocabulary. */
enum class EAiVocabularyInvalidateTarget
{
	All,
	Primary,
	Secondary
};

inline EInterrogationSource InterrogationSourceFromRole(EAiBackendRole eRole)
{
	EInterrogationSource eRet = EInterrogationSource::Primary;
	if (EAiBackendRole::Secondary == eRole)
	{
		eRet = EInterrogationSource::Secondary;
	}
	return eRet;
}

inline EAiBackendRole RoleFromInterrogationSource(EInterrogationSource eSource)
{
	EAiBackendRole eRet = EAiBackendRole::Primary;
	if (EInterrogationSource::Secondary == eSource)
	{
		eRet = EAiBackendRole::Secondary;
	}
	return eRet;
}

struct CTagSuggestion
{
	std::string            sTag;
	float                  fScore;
	EInterrogationSource   eSource;
};

struct CInterrogateImageResult
{
	std::vector<CTagSuggestion> suggestions;
	std::vector<CTagSuggestion> belowThresholdDebug;
	float                       fDebugThreshold; /* 0 = no debug panel */
};

using CAiInterrogateCallback =
	std::function<void(const CInterrogateImageResult&)>;

/* Storage/feedback still use "danbooru" / "clip" strings. */
inline EInterrogationSource InterrogationSourceFromString(const std::string& sSource)
{
	EInterrogationSource eRet = EInterrogationSource::Primary;
	if (sSource == "clip" || sSource == "manual")
	{
		eRet = EInterrogationSource::Secondary;
	}
	return eRet;
}

inline std::string InterrogationSourceToString(EInterrogationSource eSource)
{
	std::string sRet = "danbooru";
	if (EInterrogationSource::Secondary == eSource)
	{
		sRet = "clip";
	}
	return sRet;
}

#endif
