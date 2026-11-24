#include "LibraryView.h"

#include "FilterIconButton.h"
#include "LibraryViewController.h"
#include "SearchWidgets.h" /* SearchBarPanel */
#include "UiIds.h"
#include "UiLayout.h"
#include <wx/button.h>
#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/menu.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/wx.h>

LibraryView::LibraryView(wxWindow* pParent)
	: Base(pParent, AppView::Library),
	  m_pKindLabel(NULL),
	  m_pSortLabel(NULL),
	  m_pKindChoice(NULL),
	  m_pSortChoice(NULL),
	  m_pSortDirBtn(NULL),
	  m_bAscending(true),
	  m_pFilterIcon(NULL),
	  m_pInlineSearch(NULL),
	  m_bInlineSearchVisible(false),
	  m_pItemsList(NULL),
	  m_pPrevBtn(NULL),
	  m_pPageCounter(NULL),
	  m_pNextBtn(NULL),
	  m_pViewDetailsBtn(NULL),
	  m_pEditBtn(NULL),
	  m_pDeleteBtn(NULL),
	  m_pDeleteAllBtn(NULL)
{
}

void LibraryView::BuildWidgets()
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	BuildToolbar(pRoot);

	/* ---------------- Item list ---------------- */
	m_pItemsList = new wxListBox(this, wxID_ANY,
		wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_SINGLE);
	pRoot->Add(m_pItemsList, 1, wxEXPAND | wxALL, UI_PANEL_MARGIN_PX);
	m_pItemsList->Bind(wxEVT_LISTBOX_DCLICK, &LibraryView::OnItemActivated, this);
	m_pItemsList->Bind(wxEVT_CONTEXT_MENU, &LibraryView::OnItemContextMenu, this);
	m_pItemsList->Bind(wxEVT_RIGHT_UP, [this](wxMouseEvent& rEvent) {
		if (NULL == m_pItemsList)
		{
			return;
		}
		wxContextMenuEvent ctxEvent(
			wxEVT_CONTEXT_MENU,
			m_pItemsList->GetId(),
			m_pItemsList->ClientToScreen(rEvent.GetPosition()));
		ctxEvent.SetEventObject(m_pItemsList);
		OnItemContextMenu(ctxEvent);
	});

	/* ---------------- Paging footer ---------------- */
	wxBoxSizer* const pPaging = new wxBoxSizer(wxHORIZONTAL);
	m_pPrevBtn     = new wxButton(this, wxID_ANY, wxEmptyString);
	m_pPageCounter = new wxStaticText(this, wxID_ANY, wxEmptyString);
	m_pNextBtn     = new wxButton(this, wxID_ANY, wxEmptyString);
	m_pPrevBtn->Bind(wxEVT_BUTTON, &LibraryView::OnPrevClicked, this);
	m_pNextBtn->Bind(wxEVT_BUTTON, &LibraryView::OnNextClicked, this);
	pPaging->Add(m_pPrevBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	pPaging->AddStretchSpacer(1);
	pPaging->Add(m_pPageCounter, 0, wxALIGN_CENTER_VERTICAL);
	pPaging->AddStretchSpacer(1);
	pPaging->Add(m_pNextBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, UI_FORM_MARGIN_PX);
	pRoot->Add(pPaging, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_PANEL_MARGIN_PX);

	/* ---------------- Action row ---------------- */
	wxBoxSizer* const pActions = new wxBoxSizer(wxHORIZONTAL);
	m_pViewDetailsBtn = new wxButton(this, wxID_ANY, wxEmptyString);
	m_pEditBtn        = new wxButton(this, wxID_ANY, wxEmptyString);
	m_pDeleteBtn      = new wxButton(this, wxID_ANY, wxEmptyString);
	m_pViewDetailsBtn->Bind(wxEVT_BUTTON, &LibraryView::OnViewDetailsClicked, this);
	m_pEditBtn->Bind(wxEVT_BUTTON, &LibraryView::OnEditClicked, this);
	m_pDeleteBtn->Bind(wxEVT_BUTTON, &LibraryView::OnDeleteClicked, this);
	pActions->Add(m_pViewDetailsBtn, 0, wxRIGHT, UI_LIBRARY_ACTIONS_GAP_PX);
	pActions->Add(m_pEditBtn,        0, wxRIGHT, UI_LIBRARY_ACTIONS_GAP_PX);
	pActions->Add(m_pDeleteBtn,      0, wxRIGHT, UI_LIBRARY_ACTIONS_GAP_PX);
	m_pDeleteAllBtn = new wxButton(this, GUI_ID_LIBRARY_DELETE_ALL, wxEmptyString);
	m_pDeleteAllBtn->Bind(wxEVT_BUTTON, &LibraryView::OnDeleteAllClicked, this);
	pActions->Add(m_pDeleteAllBtn, 0);
	pRoot->Add(pActions, 0, wxALIGN_LEFT | wxLEFT | wxRIGHT | wxBOTTOM, UI_LIBRARY_ACTIONS_GAP_PX);

	SetSizer(pRoot);
	Layout();
}

ViewController* LibraryView::CreateViewController(IModelProvider* pModels)
{
	return new LibraryViewController(this, pModels);
}

void LibraryView::BuildToolbar(wxSizer* pRoot)
{
	wxBoxSizer* const pToolbar = new wxBoxSizer(wxHORIZONTAL);

	m_pKindLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pToolbar->Add(m_pKindLabel, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, UI_PANEL_MARGIN_PX);
	m_pKindChoice = new wxChoice(this, wxID_ANY);
	m_pKindChoice->Append(wxEmptyString);
	m_pKindChoice->Append(wxEmptyString);
	m_pKindChoice->Append(wxEmptyString);
	m_pKindChoice->Append(wxEmptyString);
	m_pKindChoice->Append(wxEmptyString);
	m_pKindChoice->SetSelection(KIND_INDEX_ALL);
	m_pKindChoice->Bind(wxEVT_CHOICE, &LibraryView::OnKindChoice, this);
	pToolbar->Add(m_pKindChoice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_SECTION_GAP_PX);

	m_pSortLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pToolbar->Add(m_pSortLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_PANEL_MARGIN_PX);
	m_pSortChoice = new wxChoice(this, wxID_ANY);
	m_pSortChoice->Append(wxEmptyString);
	m_pSortChoice->Append(wxEmptyString);
	m_pSortChoice->SetSelection(SORT_INDEX_NAME);
	m_pSortChoice->Bind(wxEVT_CHOICE, &LibraryView::OnSortChoice, this);
	pToolbar->Add(m_pSortChoice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_LIBRARY_ACTIONS_GAP_PX);

	m_pSortDirBtn = new wxButton(this, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	m_pSortDirBtn->Bind(wxEVT_BUTTON, &LibraryView::OnSortDirClicked, this);
	pToolbar->Add(m_pSortDirBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_SECTION_GAP_PX);

	pToolbar->AddStretchSpacer(1);

	m_pFilterIcon = new FilterIconButton(this, GUI_ID_LIBRARY_FILTER);
	m_pFilterIcon->Bind(wxEVT_BUTTON, &LibraryView::OnFilterIconClicked, this);
	pToolbar->Add(m_pFilterIcon, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_PANEL_MARGIN_PX);

	pRoot->Add(pToolbar, 0, wxEXPAND | wxTOP | wxLEFT | wxRIGHT, UI_PANEL_MARGIN_PX);

	/* Inline filter bar - hidden until the filter icon reveals it (mirrors
	   the FilesPanel filter affordance). Plain input, no chips. */
	m_pInlineSearch = new SearchBarPanel(this, /*bEnableChips=*/false);
	m_pInlineSearch->SetOnQueryCommitted(
		[this](const wxString& sQuery) {
			LibraryViewController* const pController = GetController();
			if (NULL != pController)
			{
				pController->HandleFilterChanged(sQuery);
			}
		}
	);
	/* Live filtering as the user types (the search bar re-emits wxEVT_TEXT on
	   the inner control for every change). */
	m_pInlineSearch->GetSearchCtrl()->Bind(wxEVT_TEXT,
		[this](wxCommandEvent& rEvent) {
			rEvent.Skip();
			LibraryViewController* const pController = GetController();
			if (NULL != pController)
			{
				pController->HandleFilterChanged(m_pInlineSearch->GetFullQuery());
			}
		}
	);
	pRoot->Add(m_pInlineSearch, 0, wxEXPAND | wxLEFT | wxRIGHT, UI_PANEL_MARGIN_PX);
	m_pInlineSearch->Hide();
}

void LibraryView::UpdateLabels()
{
	if (NULL != m_pKindLabel)
	{
		m_pKindLabel->SetLabel(GetString(STRING_ID::STR_LIBRARY_KIND_LABEL));
	}
	if (NULL != m_pSortLabel)
	{
		m_pSortLabel->SetLabel(GetString(STRING_ID::STR_LIBRARY_SORT_LABEL));
	}

	if (NULL != m_pKindChoice)
	{
		const int nKindSel = m_pKindChoice->GetSelection();
		m_pKindChoice->Clear();
		m_pKindChoice->Append(GetString(STRING_ID::STR_LIBRARY_KIND_ALL));
		m_pKindChoice->Append(GetString(STRING_ID::STR_LIBRARY_KIND_TAGS));
		m_pKindChoice->Append(GetString(STRING_ID::STR_LIBRARY_KIND_ATTRIBUTES));
		m_pKindChoice->Append(GetString(STRING_ID::STR_LIBRARY_KIND_ENTITIES));
		m_pKindChoice->Append(GetString(STRING_ID::STR_LIBRARY_KIND_FILES));
		if (nKindSel >= 0 && nKindSel < static_cast<int>(m_pKindChoice->GetCount()))
		{
			m_pKindChoice->SetSelection(nKindSel);
		}
	}

	if (NULL != m_pSortChoice)
	{
		const int nSortSel = m_pSortChoice->GetSelection();
		m_pSortChoice->Clear();
		m_pSortChoice->Append(GetString(STRING_ID::STR_LIBRARY_SORT_NAME));
		m_pSortChoice->Append(GetString(STRING_ID::STR_LIBRARY_SORT_DATE_ADDED));
		if (nSortSel >= 0 && nSortSel < static_cast<int>(m_pSortChoice->GetCount()))
		{
			m_pSortChoice->SetSelection(nSortSel);
		}
	}

	if (NULL != m_pSortDirBtn)
	{
		m_pSortDirBtn->SetLabel(m_bAscending
			? GetString(STRING_ID::STR_LIBRARY_SORT_ASC)
			: GetString(STRING_ID::STR_LIBRARY_SORT_DESC));
	}

	if (NULL != m_pPrevBtn)
	{
		m_pPrevBtn->SetLabel(GetString(STRING_ID::STR_LIBRARY_PREV));
	}
	if (NULL != m_pNextBtn)
	{
		m_pNextBtn->SetLabel(GetString(STRING_ID::STR_LIBRARY_NEXT));
	}
	if (NULL != m_pViewDetailsBtn)
	{
		m_pViewDetailsBtn->SetLabel(GetString(STRING_ID::STR_LIBRARY_VIEW_DETAILS));
	}
	if (NULL != m_pEditBtn)
	{
		m_pEditBtn->SetLabel(GetString(STRING_ID::STR_LIBRARY_EDIT));
	}
	if (NULL != m_pDeleteBtn)
	{
		m_pDeleteBtn->SetLabel(GetString(STRING_ID::STR_LIBRARY_DELETE));
	}
	if (NULL != m_pDeleteAllBtn)
	{
		m_pDeleteAllBtn->SetLabel(GetString(STRING_ID::STR_LIBRARY_DELETE_ALL));
	}
	if (NULL != m_pFilterIcon)
	{
		m_pFilterIcon->SetToolTip(GetString(STRING_ID::STR_LIBRARY_FILTER_TOOLTIP));
	}
	if (NULL != m_pInlineSearch)
	{
		m_pInlineSearch->UpdateLabels();
	}
}

void LibraryView::Activate(const ViewArgs* pArgs)
{
	/* Pull a fresh page from the model in case the catalog changed while we
	   were hidden. The controller owns the model; ask it to repopulate. */
	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->RefreshView();
	}
	BaseView::Activate(pArgs);
}

void LibraryView::ShowItems(const std::vector<wxString>& rLabels)
{
	if (NULL == m_pItemsList)
	{
		return;
	}
	m_pItemsList->Clear();
	for (size_t i = 0; i < rLabels.size(); ++i)
	{
		m_pItemsList->Append(rLabels[i]);
	}
}

void LibraryView::SetPageStatus(const wxString& sStatus, bool bHasPrev, bool bHasNext)
{
	if (NULL != m_pPageCounter)
	{
		m_pPageCounter->SetLabel(sStatus);
	}
	if (NULL != m_pPrevBtn)
	{
		m_pPrevBtn->Enable(bHasPrev);
	}
	if (NULL != m_pNextBtn)
	{
		m_pNextBtn->Enable(bHasNext);
	}
	Layout();
}

int LibraryView::GetSelectedIndex() const
{
	return (NULL != m_pItemsList) ? m_pItemsList->GetSelection() : wxNOT_FOUND;
}

void LibraryView::ToggleInlineSearch()
{
	if (NULL == m_pInlineSearch)
	{
		return;
	}
	m_bInlineSearchVisible = !m_bInlineSearchVisible;
	m_pInlineSearch->Show(m_bInlineSearchVisible);
	if (m_bInlineSearchVisible)
	{
		m_pInlineSearch->GetSearchCtrl()->SetFocus();
	}
	Layout();
}

void LibraryView::FireRowAction(RowAction eAction)
{
	const int nSel = GetSelectedIndex();
	if (nSel == wxNOT_FOUND)
	{
		wxLogStatus("%s", GetString(STRING_ID::STR_LIBRARY_SELECT_ITEM_FIRST));
		return;
	}

	LibraryViewController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}

	if (ROW_ACTION_VIEW_DETAILS == eAction)
	{
		pController->HandleViewDetails(nSel);
	}
	else if (ROW_ACTION_EDIT == eAction)
	{
		pController->HandleEdit(nSel);
	}
	else if (ROW_ACTION_DELETE == eAction)
	{
		pController->HandleDelete(nSel);
	}
	else
	{
		/* Unknown row action - ignore. */
	}
}

void LibraryView::OnKindChoice(wxCommandEvent& rEvent)
{
	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleKindChanged(rEvent.GetSelection());
	}
}

void LibraryView::OnSortChoice(wxCommandEvent& rEvent)
{
	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleSortChanged(rEvent.GetSelection());
	}
}

void LibraryView::OnSortDirClicked(wxCommandEvent& /*rEvent*/)
{
	m_bAscending = !m_bAscending;
	if (NULL != m_pSortDirBtn)
	{
		m_pSortDirBtn->SetLabel(m_bAscending
			? GetString(STRING_ID::STR_LIBRARY_SORT_ASC)
			: GetString(STRING_ID::STR_LIBRARY_SORT_DESC));
	}

	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleSortDirToggled(m_bAscending);
	}
}

void LibraryView::OnFilterIconClicked(wxCommandEvent& /*rEvent*/)
{
	ToggleInlineSearch();
}

void LibraryView::OnPrevClicked(wxCommandEvent& /*rEvent*/)
{
	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandlePrevPage();
	}
}

void LibraryView::OnNextClicked(wxCommandEvent& /*rEvent*/)
{
	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleNextPage();
	}
}

void LibraryView::OnViewDetailsClicked(wxCommandEvent& /*rEvent*/)
{
	FireRowAction(ROW_ACTION_VIEW_DETAILS);
}

void LibraryView::OnEditClicked(wxCommandEvent& /*rEvent*/)
{
	FireRowAction(ROW_ACTION_EDIT);
}

void LibraryView::OnDeleteClicked(wxCommandEvent& /*rEvent*/)
{
	FireRowAction(ROW_ACTION_DELETE);
}

void LibraryView::OnDeleteAllClicked(wxCommandEvent& /*rEvent*/)
{
	LibraryViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleDeleteAll();
	}
}

void LibraryView::OnItemActivated(wxCommandEvent& /*rEvent*/)
{
	/* Double-click is the discoverable shortcut for "View Details". */
	FireRowAction(ROW_ACTION_VIEW_DETAILS);
}

void LibraryView::OnItemContextMenu(wxContextMenuEvent& rEvent)
{
	const int nRow = GetSelectedIndex();
	LibraryViewController* const pController = GetController();
	if (wxNOT_FOUND == nRow || NULL == pController)
	{
		return;
	}
	if (!pController->IsInterrogateEnabledForRow(nRow))
	{
		return;
	}

	wxMenu menu;
	menu.Append(GUI_ID_CONTEXT_INTERROGATE, GetString(STRING_ID::STR_CONTEXT_INTERROGATE));
	menu.Enable(GUI_ID_CONTEXT_INTERROGATE, pController->CanInterrogateRow(nRow));

	const int nChoice = GetPopupMenuSelectionFromUser(
		menu,
		ScreenToClient(rEvent.GetPosition()));
	if (GUI_ID_CONTEXT_INTERROGATE == nChoice)
	{
		pController->HandleInterrogate(nRow);
	}
}
