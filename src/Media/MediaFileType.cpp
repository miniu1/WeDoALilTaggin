#include "Media/MediaFileType.h"

#include <cctype>

namespace {

const char* const kImageExtensions[] = {
	"png", "jpg", "jpeg", "jpe", "jfif", "bmp", "gif", "tif", "tiff", "webp",
	"ico", "tga", "pcx", "pnm", "ppm", "pgm", "pbm", "xpm", "iff",
	NULL
};

const char* const kAudioExtensions[] = {
	"mp3", "flac", "m4a", "aac", "ogg", "opus", "wav", "wma", "aif", "aiff",
	"ape", "wv",
	NULL
};

const char* const kVideoExtensions[] = {
	"mp4", "m4v", "mkv", "webm", "avi", "mov", "wmv", "mpg", "mpeg", "m2ts",
	"ts", "flv",
	NULL
};

/* Text and office-style documents. No renderer in v1 — catalog uses the
   document placeholder glyph until PDF/Word thumbs land. */
const char* const kDocumentExtensions[] = {
	"txt", "md", "markdown", "rtf", "pdf",
	"doc", "docx", "odt", "ods", "odp",
	"csv", "tsv", "log", "json", "xml",
	"html", "htm", "tex", "epub",
	"ppt", "pptx", "xls", "xlsx",
	NULL
};

const CMediaKindInfo kMediaKinds[] = {
	{ EMediaKind::Image,    "STR_MEDIA_KIND_IMAGES",    kImageExtensions },
	{ EMediaKind::Audio,    "STR_MEDIA_KIND_AUDIO",     kAudioExtensions },
	{ EMediaKind::Video,    "STR_MEDIA_KIND_VIDEO",     kVideoExtensions },
	{ EMediaKind::Document, "STR_MEDIA_KIND_DOCUMENTS", kDocumentExtensions },
};

const size_t kMediaKindCount = sizeof(kMediaKinds) / sizeof(kMediaKinds[0]);

const char kExtensionDot      = '.';
const char kWildcardSeparator = '|';
const char kPatternSeparator  = ';';
const char* const kPatternPrefix  = "*.";
const char* const kAllFilesPattern = "*.*";

bool IsPathSeparator(char cChar)
{
	return ('\\' == cChar) || ('/' == cChar);
}

void AppendGroup(
	std::string&       rOut,
	const std::string& sLabel,
	const std::string& sPatterns)
{
	if (!rOut.empty())
	{
		rOut += kWildcardSeparator;
	}
	rOut += sLabel;
	rOut += kWildcardSeparator;
	rOut += sPatterns;
}

} /* anonymous namespace */

namespace MediaFileType
{

std::string ExtensionOf(const std::string& sPath)
{
	std::string sExt;

	size_t nNameStart = 0;
	for (size_t i = sPath.size(); i > 0; --i)
	{
		if (IsPathSeparator(sPath[i - 1]))
		{
			nNameStart = i;
			break;
		}
	}

	const size_t nDot = sPath.rfind(kExtensionDot);
	if ((std::string::npos != nDot) && (nDot > nNameStart) && (nDot + 1 < sPath.size()))
	{
		sExt = sPath.substr(nDot + 1);
		for (size_t i = 0; i < sExt.size(); ++i)
		{
			sExt[i] = static_cast<char>(
				std::tolower(static_cast<unsigned char>(sExt[i])));
		}
	}

	return sExt;
}

EMediaKind ClassifyMediaPath(const std::string& sPath)
{
	EMediaKind eKind = EMediaKind::Unknown;

	const std::string sExt = ExtensionOf(sPath);
	if (!sExt.empty())
	{
		for (size_t k = 0; (k < kMediaKindCount) && (EMediaKind::Unknown == eKind); ++k)
		{
			for (const char* const* pp = kMediaKinds[k].ppszExtensions; NULL != *pp; ++pp)
			{
				if (sExt == *pp)
				{
					eKind = kMediaKinds[k].eKind;
					break;
				}
			}
		}
	}

	return eKind;
}

size_t MediaKindCount()
{
	return kMediaKindCount;
}

const CMediaKindInfo& MediaKindInfoAt(size_t nIndex)
{
	return kMediaKinds[(nIndex < kMediaKindCount) ? nIndex : 0];
}

const CMediaKindInfo* FindMediaKindInfo(EMediaKind eKind)
{
	const CMediaKindInfo* pInfo = NULL;
	for (size_t k = 0; k < kMediaKindCount; ++k)
	{
		if (kMediaKinds[k].eKind == eKind)
		{
			pInfo = &kMediaKinds[k];
			break;
		}
	}
	return pInfo;
}

bool KindPassesFilter(const std::set<EMediaKind>& rActiveKinds, EMediaKind eKind)
{
	return rActiveKinds.empty() || (rActiveKinds.count(eKind) > 0);
}

std::string WildcardPatternsFor(EMediaKind eKind)
{
	std::string sPatterns;
	const CMediaKindInfo* const pInfo = FindMediaKindInfo(eKind);
	if (NULL != pInfo)
	{
		for (const char* const* pp = pInfo->ppszExtensions; NULL != *pp; ++pp)
		{
			if (!sPatterns.empty())
			{
				sPatterns += kPatternSeparator;
			}
			sPatterns += kPatternPrefix;
			sPatterns += *pp;
		}
	}
	return sPatterns;
}

std::string BuildAddFileWildcard(
	const std::string&   sAllSupportedLabel,
	const std::string&   sAllFilesLabel,
	const LabelLookupFn& fnLabel)
{
	std::string sAllSupported;
	for (size_t k = 0; k < kMediaKindCount; ++k)
	{
		const std::string sPatterns = WildcardPatternsFor(kMediaKinds[k].eKind);
		if (!sPatterns.empty())
		{
			if (!sAllSupported.empty())
			{
				sAllSupported += kPatternSeparator;
			}
			sAllSupported += sPatterns;
		}
	}

	std::string sWildcard;
	AppendGroup(sWildcard, sAllSupportedLabel, sAllSupported);
	for (size_t k = 0; k < kMediaKindCount; ++k)
	{
		const std::string sLabel = fnLabel
			? fnLabel(kMediaKinds[k].pszLabelKey)
			: std::string(kMediaKinds[k].pszLabelKey);
		AppendGroup(sWildcard, sLabel, WildcardPatternsFor(kMediaKinds[k].eKind));
	}
	AppendGroup(sWildcard, sAllFilesLabel, kAllFilesPattern);

	return sWildcard;
}

} /* namespace MediaFileType */
