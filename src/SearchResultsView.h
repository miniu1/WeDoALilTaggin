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
   committed query changes, the results pane is recomputed via
   SearchEngine::ParseQuery and SearchEngine::MatchesFile.

   Each row in the flat list is clickable: SetOnResultActivated() lets the
   embedder hook arbitrary behavior (navigate to the file, drill down on a
   tag, etc.). */

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of SearchResultsArgs) */
#include "File.h"        /* PTag, PAttr, PEntity, PFile */

#include <wx/panel.h>
#include <wx/string.h>

#include <functional>
#include <string>
#include <vector>

/** Forward Declarations */
class wxButton;
class wxListBox;
class SearchBarPanel;                /* defined in SearchWidgets.h */
class SearchResultsViewController;   /* owned controller (BaseView) */

/* Activation payload for this view: the committed query string to run. Passed
   through ViewManager::RequestView and consumed in Activate(). */
struct SearchResultsArgs : public ViewArgs
{
	wxString query;
};

class SearchResultsView : public BaseView
{
public:
	enum class ResultKind { Tag, Attribute, Entity, File };

	/* Plain-data record for one row in the results list. Exactly one of
	   the four pointers is non-NULL; the others stay NULL. */
	struct Result
	{
		ResultKind  kind;
		std::string sLabel;
		PTag        pTag;
		PAttr       pAttr;
		PEntity     pEntity;
		PFile       pFile;
	};

	using OnResultActivatedCb = std::function<void(const Result&)>;
	using OnExitRequestedCb   = std::function<void()>;

	explicit SearchResultsView(wxWindow* pParent);

	AppView GetAppViewId() const { return AppView::SearchResults; }

	/* Shown via ViewManager. Reads the query from a SearchResultsArgs payload
	   (if supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Programmatically set the search query (chips-mode, so each whitespace-
	   separated token becomes its own chip) and recompute the results. */
	void SetQuery(const wxString& sQuery);

	/* Re-run the current query against the TagManager catalog. Call this
	   after the catalog changes externally (e.g. a file was added or
	   removed) so the displayed results stay in sync. */
	void RefreshResults();

	/* Direct access to the embedded search bar - useful when the embedder
	   wants to focus the input or hook additional callbacks. */
	SearchBarPanel* GetSearchBar() const { return m_pSearchBar; }

	/* Typed access to this view's owned controller (NULL if none). Lets the
	   embedder wire cross-view callbacks (e.g. SetOnFileActivated) without
	   down-casting BaseView::GetController itself. */
	SearchResultsViewController* GetResultsController() const;

	/* Callback fired whenever the user activates a row in the results
	   list (single click or keyboard selection). The Result reference is
	   only valid for the duration of the callback - copy it if you need
	   to keep it. */
	void SetOnResultActivated(OnResultActivatedCb fn) { m_fnOnActivated = std::move(fn); }

	/* Fired when the user clicks the close button at the top of this
	   panel. The embedder (e.g. TagginFrame) should clear the global
	   search bar and hide this view. */
	void SetOnExitRequested(OnExitRequestedCb fn) { m_fnOnExit = std::move(fn); }

private:
	void OnQueryCommitted(const wxString& sFullQuery);
	void Recompute(const wxString& sFullQuery);

	void OnResultSelected(wxCommandEvent& rEvent);
	void OnExitClicked(wxCommandEvent& rEvent);

	wxButton*             m_pExitBtn;
	SearchBarPanel*       m_pSearchBar;

	wxListBox*            m_pResultsList;
	std::vector<Result>   m_results; /* parallel to m_pResultsList rows */

	OnResultActivatedCb   m_fnOnActivated;
	OnExitRequestedCb     m_fnOnExit;
};

#endif
