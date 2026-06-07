#ifndef SEARCH_RESULTS_VIEW_CONTROLLER_H
#define SEARCH_RESULTS_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "File.h" /* PFile */

#include <functional>

class SearchResultsView;

/* ========================================================================= */
/* ===================== SearchResultsViewController ======================= */
/* ========================================================================= */
/* Controller for SearchResultsView. Owns the view's behaviour:

     - Exit intent (Close Search button) -> ViewManager::DeactivateView, so the
       stack pops back to the previous view without the frame tracking state.
     - Result-row activation: Tag rows drill into the single-tag detail view
       (pushed on the stack); File rows pop this view and then hand the file to
       the embedder via OnFileActivated so it can jump to it in the catalog.

   The catalog "jump to file" is cross-view orchestration, so it stays with the
   embedder (TagginFrame) through the OnFileActivated callback rather than the
   controller reaching into the catalog directly. */
/* ========================================================================= */
class SearchResultsViewController : public TypedController<SearchResultsView>
{
public:
	using Base = TypedController<SearchResultsView>;

	/* Fired after the results view self-deactivates on a File row click, so
	   the embedder can select pFile in the catalog. Never called with NULL. */
	using OnFileActivatedCb = std::function<void(PFile)>;

	explicit SearchResultsViewController(SearchResultsView* pSearchResultsView);

	void Init() override;

	/* Register the embedder's cross-view file-jump handler (see above). */
	void SetOnFileActivated(OnFileActivatedCb fn) { m_fnOnFileActivated = std::move(fn); }

private:
	OnFileActivatedCb m_fnOnFileActivated;
};

#endif
