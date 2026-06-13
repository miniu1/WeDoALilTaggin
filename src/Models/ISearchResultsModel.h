#ifndef I_SEARCH_RESULTS_MODEL_H
#define I_SEARCH_RESULTS_MODEL_H

#include "File.h"

#include <wx/string.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* ========================== ISearchResultsModel ========================== */
/* ========================================================================= */
/* Abstract view-model contract for the search-results view. The shared row
   types (ResultKind / Result) live on the interface so the view and its
   controller can reference them without depending on the concrete
   SearchResultsModel. */
/* ========================================================================= */
class ISearchResultsModel
{
public:
	enum class ResultKind { Tag, Attribute, Entity, File };

	/* Plain-data record for one row in the results list. Exactly one of the
	   four pointers is non-NULL; the others stay NULL. */
	struct Result
	{
		ResultKind  kind;
		std::string sLabel;
		PTag        pTag;
		PAttr       pAttr;
		PEntity     pEntity;
		PFile       pFile;
		/* For File rows: when the file matched via an associated tag/attr/entity
		   rather than its filename, these describe the primary reason. */
		ResultKind  matchViaKind;
		std::string sMatchViaName;
	};

	virtual ~ISearchResultsModel() {}

	virtual void SetQuery(const wxString& sQuery) = 0;
	virtual const wxString& Query() const = 0;

	/* Re-run the current query against the catalog and rebuild the results. */
	virtual void Run() = 0;

	virtual const std::vector<Result>& Results() const = 0;
};

#endif
