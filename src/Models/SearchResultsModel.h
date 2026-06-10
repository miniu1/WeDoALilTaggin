#ifndef SEARCH_RESULTS_MODEL_H
#define SEARCH_RESULTS_MODEL_H

#include "File.h"

#include <wx/string.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* ========================== SearchResultsModel =========================== */
/* ========================================================================= */
/* View-model for the search-results view. Owns the committed query string
   and the computed result rows; delegates discovery to SearchEngine::FindAll. */
/* ========================================================================= */
class SearchResultsModel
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
	};

	void SetQuery(const wxString& sQuery) { m_sQuery = sQuery; }
	const wxString& Query() const { return m_sQuery; }

	/* Re-run the current query against the catalog via SearchEngine::FindAll
	   and rebuild m_results. */
	void Run();

	const std::vector<Result>& Results() const { return m_results; }

private:
	wxString              m_sQuery;
	std::vector<Result>   m_results;
};

#endif
