#ifndef MEDIA_FILE_TYPE_H
#define MEDIA_FILE_TYPE_H

#include <cstddef>
#include <functional>
#include <set>
#include <string>

/* ========================================================================= */
/* ============================= MediaFileType ============================= */
/* ========================================================================= */
/* Extension-based media classification. A single table (kMediaKinds in the
   .cpp) drives classification and the Add File dialog filter, so adding a new
   kind (e.g. Video) is one enum value plus one table row.
   No wxWidgets / localization dependency: callers supply display labels. */
/* ========================================================================= */

enum class EMediaKind
{
	Unknown,
	Image,
	Audio,
	Video,
	Document
};

struct CMediaKindInfo
{
	EMediaKind         eKind;
	const char*        pszLabelKey;    /* localization key for the dialog group label */
	const char* const* ppszExtensions; /* lower-case, no dot, NULL-terminated         */
};

namespace MediaFileType
{
	/* Classify a path by its extension (case-insensitive). Paths with no
	   extension, or an extension not in the table, are EMediaKind::Unknown. */
	EMediaKind ClassifyMediaPath(const std::string& sPath);

	/* Lower-cased extension of the path's final component without the dot,
	   or empty when there is none (dot-prefixed names count as none). */
	std::string ExtensionOf(const std::string& sPath);

	size_t                MediaKindCount();
	const CMediaKindInfo& MediaKindInfoAt(size_t nIndex);

	/* Returns NULL when eKind has no table row (e.g. Unknown). */
	const CMediaKindInfo* FindMediaKindInfo(EMediaKind eKind);

	/* Media-kind filter rule: an empty active set shows every kind,
	   otherwise only kinds in the set pass. */
	bool KindPassesFilter(const std::set<EMediaKind>& rActiveKinds, EMediaKind eKind);

	/* Semicolon-joined "*.ext" patterns for one kind (empty if no row). */
	std::string WildcardPatternsFor(EMediaKind eKind);

	using LabelLookupFn = std::function<std::string(const char* pszLabelKey)>;

	/* wxFileDialog-style wildcard: "All supported", one group per table row,
	   then "All files". Labels come from fnLabel (UTF-8). */
	std::string BuildAddFileWildcard(
		const std::string&   sAllSupportedLabel,
		const std::string&   sAllFilesLabel,
		const LabelLookupFn& fnLabel);
}

#endif
