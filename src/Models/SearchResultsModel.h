#ifndef SEARCH_RESULTS_MODEL_H
#define SEARCH_RESULTS_MODEL_H

#include "ISearchResultsModel.h"

#include "File.h"

#include <wx/string.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* ========================== SearchResultsModel =========================== */
/* ========================================================================= */
/* View-model for the search-results view. Owns the committed query string
   and the computed result rows; delegates discovery to SearchEngine::FindAll.
   Implements ISearchResultsModel (which owns the ResultKind / Result types)
   so the view and controller depend only on the interface. */
/* ========================================================================= */
class SearchResultsModel : public ISearchResultsModel
{
public:
	void SetQuery(const wxString& sQuery) override { m_sQuery = sQuery; }
	const wxString& Query() const override { return m_sQuery; }

	/* Re-run the current query against the catalog via SearchEngine::FindAll
	   and rebuild m_results. */
	void Run() override;

	const std::vector<Result>& Results() const override { return m_results; }

private:
	wxString              m_sQuery;
	std::vector<Result>   m_results;
};

#endif
