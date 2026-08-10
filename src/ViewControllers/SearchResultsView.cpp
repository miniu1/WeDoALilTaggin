#include "SearchResultsView.h"

#include "SearchResultsViewController.h"
#include "SearchWidgets.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/listbox.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/wx.h>

SearchResultsView::SearchResultsView(wxWindow* pParent)
	: Base(pParent, AppView::SearchResults),
	  m_pExitBtn(NULL),
	  m_pSearchBar(NULL),
	  m_pResultsList(NULL)
{
}

void SearchResultsView::BuildWidgets()
{
	/* ---------------- Left column: results pane ---------------- */
	wxPanel* const pResultsPane = new wxPanel(this, wxID_ANY);
	wxBoxSizer* const pResultsSizer = new wxBoxSizer(wxVERTICAL);
	pResultsPane->SetSizer(pResultsSizer);

	m_pResultsList = new wxListBox(pResultsPane, wxID_ANY,
		wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_SINGLE);
	pResultsSizer->Add(m_pResultsList, 1, wxEXPAND | wxALL, UI_PANEL_MARGIN_PX);

	/* wxEVT_LISTBOX fires on both mouse click and keyboard selection
	   change, so a single binding covers both interaction styles. */
	m_pResultsList->Bind(wxEVT_LISTBOX,
		&SearchResultsView::OnResultSelected, this);
	/* Also fire on double-click so users with the discoverable "double
	   click to activate" muscle memory still trigger the callback. */
	m_pResultsList->Bind(wxEVT_LISTBOX_DCLICK,
		&SearchResultsView::OnResultSelected, this);

	/* ---------------- Middle: rainbow divider ---------------- */
	RainbowDivider* const pDivider = new RainbowDivider(this);

	/* ---------------- Right column: search sidebar ---------------- */
	wxPanel* const pSidebar = new wxPanel(this, wxID_ANY);
	wxBoxSizer* const pSidebarSizer = new wxBoxSizer(wxVERTICAL);
	pSidebar->SetSizer(pSidebarSizer);

	m_pSearchBar = new SearchBarPanel(pSidebar, /*bEnableChips=*/true);
	pSidebarSizer->Add(m_pSearchBar, 0, wxEXPAND | wxALL, UI_PANEL_MARGIN_PX);

	m_pSearchBar->SetOnQueryCommitted(
		[this](const wxString& sFullQuery) {
			OnQueryCommitted(sFullQuery);
		}
	);
	/* Keep the results in sync with live typing (uncommitted text) too,
	   so the user sees something update as they type even before they
	   press Enter to commit a chip. */
	m_pSearchBar->GetSearchCtrl()->Bind(wxEVT_TEXT,
		[this](wxCommandEvent& rEvent) {
			rEvent.Skip();
			NotifyQueryChanged(m_pSearchBar->GetFullQuery());
		}
	);

	m_pExitBtn = new wxButton(this, wxID_ANY, wxEmptyString);
	m_pExitBtn->Bind(wxEVT_BUTTON, &SearchResultsView::OnExitClicked, this);

	/* ---------------- Body: results | divider | sidebar ---------------- */
	wxBoxSizer* const pBody = new wxBoxSizer(wxHORIZONTAL);
	pBody->Add(pResultsPane, 3, wxEXPAND | wxALL, UI_PANEL_MARGIN_PX);
	pBody->Add(pDivider,     0, wxEXPAND | wxLEFT | wxRIGHT, UI_FORM_MARGIN_PX);
	pBody->Add(pSidebar,     1, wxEXPAND | wxALL, UI_PANEL_MARGIN_PX);

	/* ---------------- Outer vertical: close button, then body ---------------- */
	// TODO: remove this and leave it to the ViewLayout to manage.
	wxBoxSizer* const pOuter = new wxBoxSizer(wxVERTICAL);
	pOuter->Add(m_pExitBtn, 0, wxALIGN_LEFT | wxALL, UI_PANEL_MARGIN_PX);
	pOuter->Add(pBody,      1, wxEXPAND);
	SetSizer(pOuter);

}

ViewController* SearchResultsView::CreateViewController(IModelProvider* pModels)
{
	return new SearchResultsViewController(this, pModels);
}

void SearchResultsView::Activate(const ViewArgs* pArgs)
{
	/* Adopt the query carried by the request (if any) before showing. */
	const SearchResultsArgs* const pSearchArgs =
		dynamic_cast<const SearchResultsArgs*>(pArgs);
	if (NULL != pSearchArgs)
	{
		SetQuery(pSearchArgs->query);
	}
	BaseView::Activate(pArgs);
}

void SearchResultsView::SetQuery(const wxString& sQuery)
{
	if (NULL == m_pSearchBar)
	{
		return;
	}

	ApplyQueryToSearchBar(sQuery);
	NotifyQueryChanged(m_pSearchBar->GetFullQuery());
}

void SearchResultsView::RefreshResults()
{
	if (NULL == m_pSearchBar)
	{
		return;
	}
	NotifyQueryChanged(m_pSearchBar->GetFullQuery());
}

void SearchResultsView::ShowResults(const std::vector<Result>& rResults)
{
	m_results = rResults;

	if (NULL == m_pResultsList)
	{
		return;
	}

	auto kindLabel = [this](ISearchResultsModel::ResultKind kind) -> wxString {
		switch (kind)
		{
		case ISearchResultsModel::ResultKind::Tag:
			return GetString(STRING_ID::STR_KIND_TAG);
		case ISearchResultsModel::ResultKind::Attribute:
			return GetString(STRING_ID::STR_KIND_ATTRIBUTE);
		case ISearchResultsModel::ResultKind::Entity:
			return GetString(STRING_ID::STR_KIND_ENTITY);
		case ISearchResultsModel::ResultKind::File:
			return GetString(STRING_ID::STR_KIND_FILE);
		}
		return wxEmptyString;
	};

	m_pResultsList->Clear();
	for (size_t i = 0; i < m_results.size(); ++i)
	{
		const Result& r = m_results[i];
		wxString sLabel = wxString::Format(
			GetString(STRING_ID::STR_SEARCH_RESULT_FMT),
			kindLabel(r.kind),
			wxString::FromUTF8(r.sLabel.c_str())
		);
		if (r.kind == ISearchResultsModel::ResultKind::File && !r.sMatchViaName.empty())
		{
			sLabel += wxString::Format(
				GetString(STRING_ID::STR_SEARCH_RESULT_VIA_FMT),
				kindLabel(r.matchViaKind),
				wxString::FromUTF8(r.sMatchViaName.c_str()));
		}
		m_pResultsList->Append(sLabel);
	}
}

void SearchResultsView::UpdateLabels()
{
	if (NULL != m_pExitBtn)
	{
		m_pExitBtn->SetLabel(GetString(STRING_ID::STR_SEARCH_CLOSE));
	}
	if (NULL != m_pSearchBar)
	{
		m_pSearchBar->UpdateLabels();
	}
	ShowResults(m_results);
}

void SearchResultsView::NotifyQueryChanged(const wxString& sFullQuery)
{
	SearchResultsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleQueryChanged(sFullQuery);
	}
}

void SearchResultsView::ApplyQueryToSearchBar(const wxString& sQuery)
{
	/* Reset the bar then push each whitespace-separated token in as a
	   chip so the user can edit individual terms afterwards. Quoted
	   substrings are preserved as a single chip via the same tokenizer
	   logic SearchEngine uses for parsing. */
	m_pSearchBar->ClearAll();

	wxString sCur;
	bool bInQuotes = false;
	for (size_t i = 0; i < sQuery.size(); ++i)
	{
		const wxChar c = sQuery[i];
		if (c == wxT('"'))
		{
			bInQuotes = !bInQuotes;
			sCur += c;
			continue;
		}
		if (!bInQuotes && (c == wxT(' ') || c == wxT('\t')))
		{
			if (!sCur.IsEmpty())
			{
				m_pSearchBar->AddChipFromToken(sCur);
				sCur.Clear();
			}
			continue;
		}
		sCur += c;
	}
	if (!sCur.IsEmpty())
	{
		m_pSearchBar->AddChipFromToken(sCur);
	}
}

void SearchResultsView::OnQueryCommitted(const wxString& sFullQuery)
{
	NotifyQueryChanged(sFullQuery);
}

void SearchResultsView::OnResultSelected(wxCommandEvent& rEvent)
{
	const int nSel = rEvent.GetSelection();
	if (nSel < 0 || nSel >= static_cast<int>(m_results.size()))
	{
		return;
	}

	SearchResultsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleResultActivated(m_results[nSel]);
	}
}

void SearchResultsView::OnExitClicked(wxCommandEvent& rEvent)
{
	(void)rEvent;
	SearchResultsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleExitRequested();
	}
}
