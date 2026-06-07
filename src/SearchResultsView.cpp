#define _CRT_SECURE_NO_WARNINGS
#include "SearchResultsView.h"

#include "Attribute.h"
#include "Entity.h"
#include "File.h"
#include "Tag.h"

#include "SearchEngine.h"
#include "SearchResultsViewController.h"
#include "SearchWidgets.h"
#include "TagManager.h"

#include <wx/button.h>
#include <wx/listbox.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/wx.h>

#include <string>
#include <vector>

namespace {

/* Match SearchEngine.cpp's logic: an Entity has no name field of its own,
   so we treat the first contained tag's name as its display name. */
std::string EntityDisplayName(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return std::string();
	}
	const std::vector<PTag>& rT = pEntity->getTags();
	if (!rT.empty() && NULL != rT[0])
	{
		return rT[0]->getName();
	}
	return std::string();
}

const char* KindLabel(SearchResultsView::ResultKind kind)
{
	switch (kind)
	{
	case SearchResultsView::ResultKind::Tag:       return "Tag";
	case SearchResultsView::ResultKind::Attribute: return "Attribute";
	case SearchResultsView::ResultKind::Entity:    return "Entity";
	case SearchResultsView::ResultKind::File:      return "File";
	}
	return "";
}

} /* anonymous namespace */

SearchResultsView::SearchResultsView(wxWindow* pParent)
	: BaseView(pParent, wxID_ANY),
	  m_pExitBtn(NULL),
	  m_pSearchBar(NULL),
	  m_pResultsList(NULL)
{
	/* Match the surrounding window background so the divider's padding
	   does not show a contrasting strip. */
	SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));

	/* ---------------- Left column: results pane ---------------- */
	wxPanel* const pResultsPane = new wxPanel(this, wxID_ANY);
	wxBoxSizer* const pResultsSizer = new wxBoxSizer(wxVERTICAL);
	pResultsPane->SetSizer(pResultsSizer);

	m_pResultsList = new wxListBox(pResultsPane, wxID_ANY,
		wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_SINGLE);
	pResultsSizer->Add(m_pResultsList, 1, wxEXPAND | wxALL, 4);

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
	pSidebarSizer->Add(m_pSearchBar, 0, wxEXPAND | wxALL, 4);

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
			OnQueryCommitted(m_pSearchBar->GetFullQuery());
		}
	);

	m_pExitBtn = new wxButton(this, wxID_ANY, wxT("\u2715 Close Search"));
	m_pExitBtn->Bind(wxEVT_BUTTON, &SearchResultsView::OnExitClicked, this);

	/* ---------------- Body: results | divider | sidebar ---------------- */
	wxBoxSizer* const pBody = new wxBoxSizer(wxHORIZONTAL);
	pBody->Add(pResultsPane, 3, wxEXPAND | wxALL, 4);
	pBody->Add(pDivider,     0, wxEXPAND | wxLEFT | wxRIGHT, 8);
	pBody->Add(pSidebar,     1, wxEXPAND | wxALL, 4);

	/* ---------------- Outer vertical: close button, then body ---------------- */
	// TODO: remove this and leave it to the ViewLayout to manage.
	wxBoxSizer* const pOuter = new wxBoxSizer(wxVERTICAL);
	pOuter->Add(m_pExitBtn, 0, wxALIGN_LEFT | wxALL, 4);
	pOuter->Add(pBody,      1, wxEXPAND);
	SetSizer(pOuter);

	/* Initial paint with empty results. */
	Recompute(wxString());

	SearchResultsViewController* const pController =
		new SearchResultsViewController(this);
	SetController(pController);
	pController->Init();
}

SearchResultsViewController* SearchResultsView::GetResultsController() const
{
	return static_cast<SearchResultsViewController*>(GetController());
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

	Recompute(m_pSearchBar->GetFullQuery());
}

void SearchResultsView::RefreshResults()
{
	if (NULL == m_pSearchBar)
	{
		return;
	}
	Recompute(m_pSearchBar->GetFullQuery());
}

void SearchResultsView::OnQueryCommitted(const wxString& sFullQuery)
{
	Recompute(sFullQuery);
}

void SearchResultsView::OnResultSelected(wxCommandEvent& rEvent)
{
	const int nSel = rEvent.GetSelection();
	if (nSel < 0 || nSel >= static_cast<int>(m_results.size()))
	{
		return;
	}
	if (m_fnOnActivated)
	{
		m_fnOnActivated(m_results[nSel]);
	}
}

void SearchResultsView::OnExitClicked(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (m_fnOnExit)
	{
		m_fnOnExit();
	}
}

void SearchResultsView::Recompute(const wxString& sFullQuery)
{
	m_pResultsList->Clear();
	m_results.clear();

	if (sFullQuery.IsEmpty())
	{
		return;
	}

	/* FindAll, not ParseQuery: ParseQuery resolves each auto-namespaced
	   token into one bucket and stops, which makes it unsuitable for a
	   "show me everything related to this query" view. FindAll instead
	   surfaces every catalog item whose name matches any token, plus
	   every file that matches by name or association. */
	const SearchEngine::FindAllResult all = SearchEngine::FindAll(sFullQuery);

	/* Append one row + its underlying record. The visible label is
	   "<Kind>: <name>" so a single flat list still tells the user what
	   kind of thing each result is. */
	auto Push = [this](ResultKind kind, const std::string& sName,
		PTag pTag, PAttr pAttr, PEntity pEntity, PFile pFile)
	{
		if (sName.empty()) return;

		Result r;
		r.kind    = kind;
		r.sLabel  = sName;
		r.pTag    = pTag;
		r.pAttr   = pAttr;
		r.pEntity = pEntity;
		r.pFile   = pFile;
		m_results.push_back(r);

		const wxString sLabel = wxString::Format(wxT("%s: %s"),
			KindLabel(kind),
			wxString::FromUTF8(sName.c_str())
		);
		m_pResultsList->Append(sLabel);
	};

	for (size_t i = 0; i < all.tags.size(); ++i)
	{
		if (NULL == all.tags[i]) continue;
		Push(ResultKind::Tag, all.tags[i]->getName(),
			all.tags[i], NULL, NULL, NULL);
	}

	for (size_t i = 0; i < all.attrs.size(); ++i)
	{
		if (NULL == all.attrs[i]) continue;
		PTag pName = all.attrs[i]->getName();
		if (NULL == pName) continue;
		Push(ResultKind::Attribute, pName->getName(),
			NULL, all.attrs[i], NULL, NULL);
	}

	for (size_t i = 0; i < all.entities.size(); ++i)
	{
		Push(ResultKind::Entity, EntityDisplayName(all.entities[i]),
			NULL, NULL, all.entities[i], NULL);
	}

	for (size_t i = 0; i < all.files.size(); ++i)
	{
		if (NULL == all.files[i]) continue;
		/* Display the basename (with extension) so the user can tell
		   apart files that share a stem ("cat.png" vs "cat.jpg"). */
		Push(ResultKind::File, all.files[i]->GetBaseName(),
			NULL, NULL, NULL, all.files[i]);
	}
}
