#ifndef SEARCH_RESULTS_VIEW_CONTROLLER_H
#define SEARCH_RESULTS_VIEW_CONTROLLER_H

#include "ViewController.h"

#include "../Models/ISearchResultsModel.h"

#include <wx/string.h>

class SearchResultsView;
class IModelProvider;

/* ========================================================================= */
/* ===================== SearchResultsViewController ======================= */
/* ========================================================================= */
/* Controller for SearchResultsView. Owns the view's behaviour:

     - Exit intent (Close Search button) -> ViewManager::DeactivateView, so the
       stack pops back to the previous view without the frame tracking state.
     - Result-row activation: each row kind (Tag / Attribute / Entity / File)
       drills into its own read-only detail view, pushed on top of these
       results. OK in the detail view pops back here. */
/* ========================================================================= */
class SearchResultsViewController : public TypedController<SearchResultsView>
{
public:
	using Base = TypedController<SearchResultsView>;
	using Result = ISearchResultsModel::Result;

	explicit SearchResultsViewController(
		SearchResultsView* pSearchResultsView,
		IModelProvider*    pModels);

	void Init() override;

	void HandleExitRequested();
	void HandleQueryChanged(const wxString& sQuery);
	void HandleResultActivated(const Result& rResult);

protected:
	void OnLanguageChanged() override;

private:
	void RunQuery(const wxString& sQuery);
};

#endif
