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
	Secondary,
	/* Registered but not the active Primary/Secondary for interrogate merge. */
	Inactive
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

/* Geometry of the model input canvas and the letterboxed content inside it. */
struct CSpatialMeta
{
	unsigned int unModelWidth;
	unsigned int unModelHeight;
	unsigned int unContentX;
	unsigned int unContentY;
	unsigned int unContentWidth;
	unsigned int unContentHeight;

	CSpatialMeta()
		: unModelWidth(0),
		  unModelHeight(0),
		  unContentX(0),
		  unContentY(0),
		  unContentWidth(0),
		  unContentHeight(0)
	{
	}

	bool IsValid() const
	{
		return (unModelWidth > 0) && (unModelHeight > 0)
			&& (unContentWidth > 0) && (unContentHeight > 0);
	}
};

/* Coarse intensity grid in model space (row-major, values in [0,1]). */
struct CSpatialHeatmap
{
	unsigned int       unWidth;
	unsigned int       unHeight;
	std::vector<float> Heatmap;
	CSpatialMeta       Meta;

	CSpatialHeatmap()
		: unWidth(0),
		  unHeight(0)
	{
	}

	bool HasData() const
	{
		const size_t nExpected =
			static_cast<size_t>(unWidth) * static_cast<size_t>(unHeight);
		return (unWidth > 0) && (unHeight > 0) && (Heatmap.size() == nExpected);
	}
};

struct CTagSuggestion
{
	std::string            sTag;
	float                  fScore;
	EInterrogationSource   eSource;
	CSpatialHeatmap        Heatmap;
};

struct CTagLocalization
{
	std::string     sTag;
	float           fModelScore;
	CSpatialHeatmap Heatmap;

	CTagLocalization()
		: fModelScore(0.0f)
	{
	}
};

struct CLocalizeTagsResult
{
	std::vector<CTagLocalization> Localizations;
	CSpatialMeta                  Meta;
};

struct CInterrogateImageResult
{
	std::vector<CTagSuggestion> suggestions;
	std::vector<CTagSuggestion> belowThresholdDebug;
	float                       fDebugThreshold; /* 0 = no debug panel */
};

using CAiInterrogateCallback =
	std::function<void(const CInterrogateImageResult&)>;

using CAiLocalizeTagsCallback =
	std::function<void(const CLocalizeTagsResult&)>;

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
