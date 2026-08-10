#ifndef SEARCH_RESULTS_VIEW_H
#define SEARCH_RESULTS_VIEW_H

/* Standalone panel that lets the user enter a search query (with chips and
   autocomplete) on the right and displays the resolved results - as a
   single flat, clickable list - on the left.

   Layout (vertical header + two-column body):

        +--------------------------------------------------+
        |  [ Close Search ]                                |
        +------------------------+--+----------------------+
        |  Tag: girl             |##|  [ search bar ]      |
        |  Tag: cat              |##|  [ chip ][ chip ]    |
        |  ...                   |##|                      |
        +------------------------+--+----------------------+
              results pane     div         sidebar

   "##" is the rainbow divider. The sidebar uses a chips-enabled
   SearchBarPanel so committed terms are visible as bubbles. Whenever the
   committed query changes, the controller runs the model and calls
   ShowResults to refresh the list pane.

   Each row in the flat list is clickable: the view delegates activation to
   SearchResultsViewController::HandleResultActivated. */

#include "BaseView.h"
#include "../Models/ISearchResultsModel.h"
#include "ViewManager.h" /* ViewArgs (base of SearchResultsArgs) */

#include <wx/panel.h>
#include <wx/string.h>

#include <vector>

/** Forward Declarations */
class wxButton;
class wxListBox;
class SearchBarPanel; /* defined in SearchWidgets.h */
class SearchResultsViewController; /* owned controller; GetController() in .cpp */
class IModelProvider;

/* Activation payload for this view: the committed query string to run. Passed
   through ViewManager::RequestView and consumed in Activate(). */
struct SearchResultsArgs : public ViewArgs
{
	wxString query;
};

class SearchResultsView : public TypedView<SearchResultsViewController>
{
public:
	using Base = TypedView<SearchResultsViewController>;

	using Result = ISearchResultsModel::Result;

	explicit SearchResultsView(wxWindow* pParent);

	/* Shown via ViewManager. Reads the query from a SearchResultsArgs payload
	   (if supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Programmatically set the search query (chips-mode, so each whitespace-
	   separated token becomes its own chip) and notify the controller. */
	void SetQuery(const wxString& sQuery);

	/* Re-notify the controller with the current query (e.g. after the catalog
	   changed externally). */
	void RefreshResults();

	/* Render the supplied result rows into the list pane. */
	void ShowResults(const std::vector<Result>& rResults);

	void UpdateLabels() override;

	/* Direct access to the embedded search bar - useful when the embedder
	   wants to focus the input or hook additional callbacks. */
	SearchBarPanel* GetSearchBar() const { return m_pSearchBar; }

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void NotifyQueryChanged(const wxString& sFullQuery);
	void ApplyQueryToSearchBar(const wxString& sQuery);

	void OnQueryCommitted(const wxString& sFullQuery);
	void OnResultSelected(wxCommandEvent& rEvent);
	void OnExitClicked(wxCommandEvent& rEvent);

	wxButton*             m_pExitBtn;
	SearchBarPanel*       m_pSearchBar;

	wxListBox*            m_pResultsList;
	std::vector<Result>   m_results; /* parallel to m_pResultsList rows */
};

#endif
