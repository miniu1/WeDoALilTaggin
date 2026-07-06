#ifndef LIBRARY_VIEW_H
#define LIBRARY_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* AppView, ViewArgs */

#include <wx/string.h>

#include <functional>
#include <vector>

/** Forward Declarations */
class wxButton;
class wxChoice;
class wxListBox;
class wxStaticText;
class FilterIconButton;        /* defined in FilterIconButton.h */
class SearchBarPanel;          /* defined in SearchWidgets.h    */
class LibraryViewController;   /* owned controller; GetController() in .cpp */
class IModelProvider;

/* ========================================================================= */
/* =============================== LibraryView ============================= */
/* ========================================================================= */
/* Passive browser view onto everything in the catalog. Layout:

        +-----------------------------------------------------------+
        | Kind [All v]  Sort [Name v]  [Asc]            [filter()]  |  toolbar
        | [ inline filter search bar ............................ ] |  (revealed)
        +-----------------------------------------------------------+
        | item                                                      |
        | item                                          (wxListBox) |
        | ...                                                       |
        +-----------------------------------------------------------+
        | [< Prev]            Page 1 / N            [Next >]        |
        +-----------------------------------------------------------+
        | [ View Details ]   [ Edit... ]   [ Delete... ]            |
        +-----------------------------------------------------------+

   The view owns no application logic: every meaningful gesture is surfaced to
   the LibraryViewController through a callback, and the controller pushes the
   visible rows back via ShowItems / SetPageStatus. Choice/sort indices are UI
   ordinals (see the *_INDEX enums); the controller maps them onto the model's
   own enums so the view stays unaware of LibraryModel. */
/* ========================================================================= */
class LibraryView : public TypedView<LibraryViewController>
{
public:
	using Base = TypedView<LibraryViewController>;

	/* Ordinals for the Kind choice, in the order added to the wxChoice. */
	enum KindIndex
	{
		KIND_INDEX_ALL = 0,
		KIND_INDEX_TAGS,
		KIND_INDEX_ATTRIBUTES,
		KIND_INDEX_ENTITIES,
		KIND_INDEX_FILES
	};

	/* Ordinals for the Sort choice, in the order added to the wxChoice. */
	enum SortIndex
	{
		SORT_INDEX_NAME = 0,
		SORT_INDEX_DATE_ADDED
	};

	using SimpleCb = std::function<void()>;
	using IndexCb  = std::function<void(int /*choiceOrdinal*/)>;
	using QueryCb  = std::function<void(const wxString&)>;
	using BoolCb   = std::function<void(bool /*ascending*/)>;
	using RowCb    = std::function<void(int /*rowIndex*/)>;
	using RowPredicate = std::function<bool(int /*rowIndex*/)>;

	explicit LibraryView(wxWindow* pParent);

	/* Shown via ViewManager. Asks the controller to refresh from the model so
	   the list reflects any catalog changes made while the view was hidden. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Replace the visible rows with rLabels (one string per item on the
	   current page). Clears the current selection. */
	void ShowItems(const std::vector<wxString>& rLabels);

	/* Update the paging footer: status text (e.g. "Page 1 / 3") and whether
	   the Prev / Next buttons should be enabled. */
	void SetPageStatus(const wxString& sStatus, bool bHasPrev, bool bHasNext);

	/* The selected row index within the current page, or wxNOT_FOUND. */
	int GetSelectedIndex() const;

	void UpdateLabels() override;

	/* ---- Callback registration (installed by the controller's Init). ---- */
	void SetOnKindChanged(IndexCb fn)    { m_fnOnKindChanged = std::move(fn); }
	void SetOnSortChanged(IndexCb fn)    { m_fnOnSortChanged = std::move(fn); }
	void SetOnSortDirToggled(BoolCb fn)  { m_fnOnSortDir     = std::move(fn); }
	void SetOnFilterChanged(QueryCb fn)  { m_fnOnFilter      = std::move(fn); }
	void SetOnPrevPage(SimpleCb fn)      { m_fnOnPrevPage    = std::move(fn); }
	void SetOnNextPage(SimpleCb fn)      { m_fnOnNextPage    = std::move(fn); }
	void SetOnViewDetails(RowCb fn)      { m_fnOnViewDetails = std::move(fn); }
	void SetOnEdit(RowCb fn)             { m_fnOnEdit        = std::move(fn); }
	void SetOnDelete(RowCb fn)           { m_fnOnDelete      = std::move(fn); }
	void SetOnDeleteAll(SimpleCb fn)     { m_fnOnDeleteAll   = std::move(fn); }
	void SetOnInterrogate(RowCb fn)      { m_fnOnInterrogate = std::move(fn); }
	void SetInterrogateEnabledForRow(RowPredicate fn)
	{
		m_fnInterrogateEnabled = std::move(fn);
	}

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void BuildToolbar(wxSizer* pRoot);
	void ToggleInlineSearch();

	/* Fire a row-action callback for the current selection (no-op without a
	   selection so the action buttons are inert when nothing is picked). */
	void FireRowAction(const RowCb& fn);

	void OnKindChoice(wxCommandEvent& rEvent);
	void OnSortChoice(wxCommandEvent& rEvent);
	void OnSortDirClicked(wxCommandEvent& rEvent);
	void OnFilterIconClicked(wxCommandEvent& rEvent);
	void OnPrevClicked(wxCommandEvent& rEvent);
	void OnNextClicked(wxCommandEvent& rEvent);
	void OnViewDetailsClicked(wxCommandEvent& rEvent);
	void OnEditClicked(wxCommandEvent& rEvent);
	void OnDeleteClicked(wxCommandEvent& rEvent);
	void OnDeleteAllClicked(wxCommandEvent& rEvent);
	void OnItemActivated(wxCommandEvent& rEvent);
	void OnItemContextMenu(wxContextMenuEvent& rEvent);

	wxStaticText*     m_pKindLabel;
	wxStaticText*     m_pSortLabel;
	wxChoice*         m_pKindChoice;
	wxChoice*         m_pSortChoice;
	wxButton*         m_pSortDirBtn;
	bool              m_bAscending;
	FilterIconButton* m_pFilterIcon;
	SearchBarPanel*   m_pInlineSearch;
	bool              m_bInlineSearchVisible;

	wxListBox*        m_pItemsList;

	wxButton*         m_pPrevBtn;
	wxStaticText*     m_pPageCounter;
	wxButton*         m_pNextBtn;

	wxButton*         m_pViewDetailsBtn;
	wxButton*         m_pEditBtn;
	wxButton*         m_pDeleteBtn;
	wxButton*         m_pDeleteAllBtn;

	IndexCb  m_fnOnKindChanged;
	IndexCb  m_fnOnSortChanged;
	BoolCb   m_fnOnSortDir;
	QueryCb  m_fnOnFilter;
	SimpleCb m_fnOnPrevPage;
	SimpleCb m_fnOnNextPage;
	RowCb    m_fnOnViewDetails;
	RowCb    m_fnOnEdit;
	RowCb    m_fnOnDelete;
	SimpleCb m_fnOnDeleteAll;
	RowCb    m_fnOnInterrogate;
	RowPredicate m_fnInterrogateEnabled;
};

#endif
