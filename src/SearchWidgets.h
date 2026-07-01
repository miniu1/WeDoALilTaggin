#ifndef SEARCH_WIDGETS_H
#define SEARCH_WIDGETS_H

/* Reusable search-related widgets extracted from Ui.cpp so they can be
   embedded in any container (the main TagginFrame, the FilesPanel filter,
   the dedicated SearchResultsView, ...).

   All four classes are header-only because every member function is defined
   inside the class body (so they're implicitly inline) and none of them use
   wxWidgets' DECLARE_EVENT_TABLE macro - all bindings are done via Bind(). */

#include <wx/wx.h>
#include <wx/srchctrl.h>
#include <wx/popupwin.h>
#include <wx/listbox.h>
#include <wx/wrapsizer.h>
#include <wx/dcbuffer.h>
#include <wx/settings.h>
#include <wx/image.h>

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "BaseView.h"
#include "Theme.h"
#include "SearchEngine.h"
#include "UiIds.h"
#include "UiLayout.h"

/* ========================================================================= */
/* ============================== SearchChip =============================== */
/* ========================================================================= */
/* A single committed search term shown as a small pill in the chip strip.
   Holds the verbatim token (e.g. "tag:girl") used by the parser, and paints
   itself as a rounded, lightly-tinted rectangle with a small "x" close
   button. */
class SearchChip : public BaseView
{
public:
	SearchChip(wxWindow* pParent, const wxString& sToken)
		: BaseView(pParent), m_sToken(sToken)
	{
		// TODO: Need to consider very large strings
		SetBackgroundStyle(wxBG_STYLE_PAINT);

		m_pLabel = new wxStaticText(this, wxID_ANY, sToken);
		m_pLabel->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		m_pClose = new wxButton(this, wxID_ANY, wxT("x"), wxDefaultPosition,
			wxSize(UI_CHIP_CLOSE_SIZE_PX, UI_CHIP_CLOSE_SIZE_PX), wxBU_EXACTFIT | wxBORDER_NONE);
		wxFont f = m_pClose->GetFont();
		f.MakeBold();
		m_pClose->SetFont(f);

		wxBoxSizer* pSizer = new wxBoxSizer(wxHORIZONTAL);
		pSizer->Add(m_pLabel, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, UI_FORM_MARGIN_PX);
		pSizer->Add(m_pClose, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, UI_FORM_INPUT_BUTTON_GAP_PX);
		SetSizer(pSizer);

		Bind(wxEVT_PAINT, &SearchChip::OnPaint, this);
	}

	const wxString& GetToken()       const { return m_sToken; }
	wxButton*       GetCloseButton() const { return m_pClose; }

private:
	void OnPaint(wxPaintEvent&)
	{
		wxAutoBufferedPaintDC dc(this);
		const Theme& theme = Theme::instance();
		const wxColour bgWindow = theme.Get(ColorRole::WindowBg);
		dc.SetBackground(wxBrush(bgWindow));
		dc.Clear();

		const wxRect r = GetClientRect();
		const wxColour fill = theme.Get(ColorRole::ChipFill);
		const wxColour border = theme.Get(ColorRole::ChipBorder);
		dc.SetBrush(wxBrush(fill));
		dc.SetPen(wxPen(border));
		dc.DrawRoundedRectangle(r, UI_CHIP_CORNER_RADIUS_PX);
	}

	wxString      m_sToken;
	wxStaticText* m_pLabel;
	wxButton*     m_pClose;
};

/* ========================================================================= */
/* ============================ SuggestionPopup ============================ */
/* ========================================================================= */
/* Frameless dropdown anchored to the search bar that shows autocomplete
   suggestions grouped by kind (Tags / Attributes / Entities / Files). Each
   group has its own wxListBox so the user can click a row to commit the
   selection as a chip on the search bar. */
class SuggestionPopup : public wxPopupTransientWindow
{
public:
	using CommitCallback = std::function<void(const wxString& /*token*/)>;
	/* Optional: when set, clicking a row in the *Tags* group routes the
	   picked tag here instead of committing it as a search token/chip. Lets
	   an embedder (the global search bar) treat a tag pick as "open this
	   tag" rather than "filter by this tag". Non-tag groups are unaffected. */
	using OnTagActivatedCallback = std::function<void(PTag /*pTag*/)>;

	SuggestionPopup(wxWindow* pParent, CommitCallback fnCommit)
		: wxPopupTransientWindow(pParent, wxBORDER_SIMPLE),
		  m_fnCommit(std::move(fnCommit))
	{
		SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

		m_pSizer = new wxBoxSizer(wxVERTICAL);

		BuildGroup(wxEmptyString, m_pTagsHeader,       m_pTagsList);
		BuildGroup(wxEmptyString, m_pAttrsHeader,      m_pAttrsList);
		BuildGroup(wxEmptyString, m_pEntitiesHeader,   m_pEntitiesList);
		BuildGroup(wxEmptyString, m_pFilesHeader,      m_pFilesList);

		SetSizer(m_pSizer);
	}

	void UpdateGroupLabels(const wxString& sTags,
	                       const wxString& sAttrs,
	                       const wxString& sEntities,
	                       const wxString& sFiles)
	{
		if (NULL != m_pTagsHeader)
		{
			m_pTagsHeader->SetLabel(sTags + wxT(":"));
		}
		if (NULL != m_pAttrsHeader)
		{
			m_pAttrsHeader->SetLabel(sAttrs + wxT(":"));
		}
		if (NULL != m_pEntitiesHeader)
		{
			m_pEntitiesHeader->SetLabel(sEntities + wxT(":"));
		}
		if (NULL != m_pFilesHeader)
		{
			m_pFilesHeader->SetLabel(sFiles + wxT(":"));
		}
	}

	void SetOnTagActivated(OnTagActivatedCallback fn)
	{
		m_fnTagActivated = std::move(fn);
	}

	bool Populate(const std::vector<SearchEngine::Suggestion>& rSuggestions)
	{
		ClearHighlight();
		m_pTagsList->Clear();
		m_pAttrsList->Clear();
		m_pEntitiesList->Clear();
		m_pFilesList->Clear();
		m_TagTokens.clear();
		m_TagPtrs.clear();
		m_AttrTokens.clear();
		m_EntityTokens.clear();
		m_FileTokens.clear();

		/* The list rows show s.sLabel (e.g. "cat.png" for files), but we
		   commit s.sToken when the user picks a row. For most suggestion
		   kinds the two are identical; files differ - basename is shown,
		   stem is committed - so MatchesFile/FindAll can keep matching
		   against the stem. Empty tokens fall back to the label. */
		for (size_t i = 0; i < rSuggestions.size(); ++i)
		{
			const SearchEngine::Suggestion& s = rSuggestions[i];
			const wxString sLabel = wxString::FromUTF8(s.sLabel.c_str());
			const std::string& sToken = s.sToken.empty() ? s.sLabel : s.sToken;
			switch (s.kind)
			{
			case SearchEngine::SuggestionKind::Tag:
				m_pTagsList->Append(sLabel);
				m_TagTokens.push_back(sToken);
				m_TagPtrs.push_back(s.pTag);
				break;
			case SearchEngine::SuggestionKind::Attribute:
				m_pAttrsList->Append(sLabel);
				m_AttrTokens.push_back(sToken);
				break;
			case SearchEngine::SuggestionKind::Entity:
				m_pEntitiesList->Append(sLabel);
				m_EntityTokens.push_back(sToken);
				break;
			case SearchEngine::SuggestionKind::FileName:
				m_pFilesList->Append(sLabel);
				m_FileTokens.push_back(sToken);
				break;
			}
		}

		ShowGroupIfNonEmpty(m_pTagsHeader,     m_pTagsList);
		ShowGroupIfNonEmpty(m_pAttrsHeader,    m_pAttrsList);
		ShowGroupIfNonEmpty(m_pEntitiesHeader, m_pEntitiesList);
		ShowGroupIfNonEmpty(m_pFilesHeader,    m_pFilesList);

		GetSizer()->Layout();
		Fit();

		return !rSuggestions.empty();
	}

	/* Move the keyboard highlight by `nDir` (-1 for up, +1 for down) across
	   the visible groups. If nothing is highlighted yet, the first press of
	   Down picks the first item and the first press of Up picks the last.
	   The highlight wraps at the ends. */
	void MoveHighlight(int nDir)
	{
		const std::vector<wxListBox*> vis = GetVisibleLists();
		if (vis.empty())
		{
			return;
		}
		int nTotal = 0;
		for (size_t i = 0; i < vis.size(); ++i)
		{
			nTotal += static_cast<int>(vis[i]->GetCount());
		}
		if (nTotal <= 0)
		{
			return;
		}

		int nAbs = -1;
		if (m_nCurListIdx >= 0 && m_nCurListIdx < static_cast<int>(vis.size()))
		{
			nAbs = 0;
			for (int i = 0; i < m_nCurListIdx; ++i)
			{
				nAbs += static_cast<int>(vis[i]->GetCount());
			}
			nAbs += m_nCurItemIdx;
		}

		int nNewAbs;
		if (nAbs < 0)
		{
			nNewAbs = (nDir > 0) ? 0 : (nTotal - 1);
		}
		else
		{
			nNewAbs = nAbs + nDir;
			if (nNewAbs < 0)        nNewAbs = nTotal - 1;
			if (nNewAbs >= nTotal)  nNewAbs = 0;
		}

		ClearHighlight();
		int nRem = nNewAbs;
		for (size_t i = 0; i < vis.size(); ++i)
		{
			const int nCnt = static_cast<int>(vis[i]->GetCount());
			if (nRem < nCnt)
			{
				vis[i]->SetSelection(nRem);
				vis[i]->EnsureVisible(nRem);
				m_nCurListIdx = static_cast<int>(i);
				m_nCurItemIdx = nRem;
				break;
			}
			nRem -= nCnt;
		}
	}

	bool CommitHighlighted()
	{
		const std::vector<wxListBox*> vis = GetVisibleLists();
		if (m_nCurListIdx < 0 || m_nCurListIdx >= static_cast<int>(vis.size()))
		{
			return false;
		}
		wxListBox* const pList = vis[m_nCurListIdx];
		if (NULL == pList || m_nCurItemIdx < 0
			|| m_nCurItemIdx >= static_cast<int>(pList->GetCount()))
		{
			return false;
		}
		CommitFromList(pList, m_nCurItemIdx);
		return true;
	}

private:
	void BuildGroup(const wxString& sTitle, wxStaticText*& pHeader, wxListBox*& pList)
	{
		pHeader = new wxStaticText(this, wxID_ANY, sTitle + wxT(":"));
		pHeader->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		wxFont hf = pHeader->GetFont();
		hf.MakeBold();
		pHeader->SetFont(hf);

		pList = new wxListBox(this, wxID_ANY, wxDefaultPosition, wxSize(-1, UI_SEARCH_SUGGESTION_LIST_HEIGHT_PX));

		m_pSizer->Add(pHeader, 0, wxLEFT | wxRIGHT | wxTOP, UI_PANEL_MARGIN_PX);
		m_pSizer->Add(pList,   0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_PANEL_MARGIN_PX);

		pList->Bind(wxEVT_LEFT_DOWN, &SuggestionPopup::OnListLeftDown, this);
	}

	void ShowGroupIfNonEmpty(wxStaticText* pHeader, wxListBox* pList)
	{
		const bool bShow = pList->GetCount() > 0;
		pHeader->Show(bShow);
		pList->Show(bShow);
	}

	std::vector<wxListBox*> GetVisibleLists() const
	{
		std::vector<wxListBox*> v;
		if (m_pTagsList->GetCount()     > 0u) v.push_back(m_pTagsList);
		if (m_pAttrsList->GetCount()    > 0u) v.push_back(m_pAttrsList);
		if (m_pEntitiesList->GetCount() > 0u) v.push_back(m_pEntitiesList);
		if (m_pFilesList->GetCount()    > 0u) v.push_back(m_pFilesList);
		return v;
	}

	void ClearHighlight()
	{
		m_pTagsList->SetSelection(wxNOT_FOUND);
		m_pAttrsList->SetSelection(wxNOT_FOUND);
		m_pEntitiesList->SetSelection(wxNOT_FOUND);
		m_pFilesList->SetSelection(wxNOT_FOUND);
		m_nCurListIdx = -1;
		m_nCurItemIdx = -1;
	}

	void CommitFromList(wxListBox* pList, int nIdx)
	{
		if (NULL == pList || nIdx < 0)
		{
			return;
		}

		/* A tag pick is special when an embedder asked to handle tags: route
		   the underlying Tag to the callback ("open this tag") instead of
		   committing a search token. Falls through to normal commit when no
		   callback is installed or the tag pointer is missing. */
		if (pList == m_pTagsList && m_fnTagActivated
			&& (size_t)nIdx < m_TagPtrs.size() && NULL != m_TagPtrs[nIdx])
		{
			m_fnTagActivated(m_TagPtrs[nIdx]);
			Dismiss();
			return;
		}

		/* Use the parallel token vector rather than the listbox text -
		   what's displayed (sLabel) and what we commit (sToken) can
		   diverge for file suggestions (basename vs stem). */
		const std::vector<std::string>* pTokens = NULL;
		wxString sNs;
		if      (pList == m_pTagsList)     { sNs = wxT("tag:");    pTokens = &m_TagTokens;    }
		else if (pList == m_pAttrsList)    { sNs = wxT("attr:");   pTokens = &m_AttrTokens;   }
		else if (pList == m_pEntitiesList) { sNs = wxT("entity:"); pTokens = &m_EntityTokens; }
		else if (pList == m_pFilesList)    { sNs = wxT("file:");   pTokens = &m_FileTokens;   }

		wxString sToken;
		if (NULL != pTokens && (size_t)nIdx < pTokens->size())
		{
			sToken = wxString::FromUTF8((*pTokens)[nIdx].c_str());
		}
		else
		{
			sToken = pList->GetString(nIdx);
		}

		if (m_fnCommit)
		{
			m_fnCommit(sNs + sToken);
		}
		Dismiss();
	}

	void OnListLeftDown(wxMouseEvent& rEvent)
	{
		wxListBox* const pList = wxDynamicCast(rEvent.GetEventObject(), wxListBox);
		if (NULL == pList)
		{
			rEvent.Skip();
			return;
		}
		const int nIdx = pList->HitTest(rEvent.GetPosition());
		if (nIdx == wxNOT_FOUND)
		{
			rEvent.Skip();
			return;
		}
		CommitFromList(pList, nIdx);
	}

	CommitCallback         m_fnCommit;
	// TODO: perhaps this could be made more generic for attributes and entities as well
	OnTagActivatedCallback m_fnTagActivated;
	wxBoxSizer*    m_pSizer;
	wxStaticText* m_pTagsHeader;     wxListBox* m_pTagsList;
	wxStaticText* m_pAttrsHeader;    wxListBox* m_pAttrsList;
	wxStaticText* m_pEntitiesHeader; wxListBox* m_pEntitiesList;
	wxStaticText* m_pFilesHeader;    wxListBox* m_pFilesList;

	int m_nCurListIdx = -1;
	int m_nCurItemIdx = -1;

	/* Parallel to the wxListBox rows: holds the canonical token to commit
	   when the user picks a row. May differ from the displayed string for
	   file suggestions (display = basename, token = stem). */
	std::vector<std::string> m_TagTokens;
	std::vector<std::string> m_AttrTokens;
	std::vector<std::string> m_EntityTokens;
	std::vector<std::string> m_FileTokens;

	/* Parallel to m_pTagsList rows: the underlying Tag for each tag row, used
	   when m_fnTagActivated routes a tag pick to the embedder. */
	std::vector<PTag>        m_TagPtrs;
};

/* ========================================================================= */
/* ============================ SearchBarPanel ============================= */
/* ========================================================================= */
/* A reusable search bar widget. By default it contains:
     - a text input where the user types the next term
     - a wrapping row of committed search "chips" (one per term)

   When chips are enabled (the default), pressing Enter or selecting an
   autocomplete suggestion converts the typed token into a removable chip
   and the full query is the concatenation of every chip's token. When
   chips are disabled (pass false to the ctor), the bar behaves like a
   plain search input: the chip row is never built, autocomplete picks
   replace the in-progress token in the input, and GetFullQuery() returns
   the raw text content. */
class SearchBarPanel : public BaseView
{
public:
	explicit SearchBarPanel(wxWindow* pParent, bool bEnableChips = true)
		: BaseView(pParent),
		  m_bChipsEnabled(bEnableChips),
		  m_pChipsPanel(NULL),
		  m_pChipsSizer(NULL),
		  m_pSuggestionPopup(NULL)
	{
		if (m_bChipsEnabled)
		{
			m_pChipsPanel = new wxPanel(this, wxID_ANY);
			m_pChipsSizer = new wxWrapSizer(wxHORIZONTAL);
			m_pChipsPanel->SetSizer(m_pChipsSizer);
		}

		m_pSearchCtrl = new wxSearchCtrl(
			this,
			wxID_ANY,
			wxEmptyString,
			wxDefaultPosition,
			wxDefaultSize,
			wxTE_PROCESS_ENTER
		);
		m_pSearchCtrl->ShowSearchButton(true);
		m_pSearchCtrl->ShowCancelButton(true);
		m_pSearchCtrl->SetDescriptiveText(wxEmptyString);

		wxBoxSizer* pOuter = new wxBoxSizer(wxVERTICAL);
		const wxSize equalPanelMinSize(-1, -1);
		m_pSearchCtrl->SetMinSize(equalPanelMinSize);
		pOuter->Add(m_pSearchCtrl, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_PANEL_MARGIN_PX);
		if (m_bChipsEnabled)
		{
			m_pChipsPanel->SetMinSize(equalPanelMinSize);
			pOuter->Add(m_pChipsPanel, 0, wxEXPAND | wxALL, UI_PANEL_MARGIN_PX);
			m_pChipsPanel->Hide();
		}

		SetSizer(pOuter);

		SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

		m_pSearchCtrl->Bind(wxEVT_TEXT,          &SearchBarPanel::OnSearchText,         this);
		m_pSearchCtrl->Bind(wxEVT_TEXT_ENTER,    &SearchBarPanel::OnSearchEnter,        this);
		m_pSearchCtrl->Bind(wxEVT_SEARCH,        &SearchBarPanel::OnSearchButton,       this);
		m_pSearchCtrl->Bind(wxEVT_SEARCH_CANCEL, &SearchBarPanel::OnSearchCancelButton, this);
		m_pSearchCtrl->Bind(wxEVT_KILL_FOCUS,    &SearchBarPanel::OnSearchKillFocus,    this);
		m_pSearchCtrl->Bind(wxEVT_SET_FOCUS,     &SearchBarPanel::OnSearchSetFocus,     this);
		m_pSearchCtrl->Bind(wxEVT_CHAR_HOOK,     &SearchBarPanel::OnSearchCharHook,     this);
		m_pSearchCtrl->Bind(wxEVT_LEFT_UP,       &SearchBarPanel::OnSearchLeftUp,       this);
	}

	wxSearchCtrl* GetSearchCtrl() const { return m_pSearchCtrl; }

	void UpdateLabels() override
	{
		if (NULL != m_pSearchCtrl)
		{
			m_pSearchCtrl->SetDescriptiveText(
				GetString(STRING_ID::STR_SEARCH_DESCRIPTIVE));
		}
		if (NULL != m_pSuggestionPopup)
		{
			m_pSuggestionPopup->UpdateGroupLabels(
				GetString(STRING_ID::STR_SUGGEST_TAGS),
				GetString(STRING_ID::STR_SUGGEST_ATTRIBUTES),
				GetString(STRING_ID::STR_SUGGEST_ENTITIES),
				GetString(STRING_ID::STR_SUGGEST_FILES));
		}
	}

	wxString GetQuery() const { return m_pSearchCtrl->GetValue(); }

	wxString GetFullQuery() const
	{
		if (!m_bChipsEnabled)
		{
			return m_pSearchCtrl->GetValue();
		}
		wxString sOut;
		for (size_t i = 0; i < m_chips.size(); ++i)
		{
			if (!sOut.IsEmpty()) sOut += wxT(' ');
			sOut += m_chips[i]->GetToken();
		}
		return sOut;
	}

	void ClearAll()
	{
		if (m_bChipsEnabled)
		{
			for (size_t i = 0; i < m_chips.size(); ++i)
			{
				m_pChipsSizer->Detach(m_chips[i]);
				m_chips[i]->Destroy();
			}
			m_chips.clear();
			m_pChipsPanel->Hide();
			LayoutChipRow();
		}
		m_pSearchCtrl->ChangeValue(wxEmptyString);
		NotifyQueryChanged();
	}

	/* Fires whenever the effective query *changes* (a chip is added or
	   removed, or the bar is cleared). Suited to live filtering. */
	using OnQueryCommittedCb = std::function<void(const wxString&)>;
	void SetOnQueryCommitted(OnQueryCommittedCb fn)
	{
		m_fnOnQueryCommitted = std::move(fn);
	}

	/* Fires on an explicit submit gesture (Enter or the search button).
	   This is the "message" the bar emits to request that something act on
	   the full query - e.g. the global bar asks the ViewManager to switch
	   to the results view. Distinct from OnQueryCommitted so a bar can be
	   used purely for submit-on-Enter without reacting to every change. */
	using OnSubmitCb = std::function<void(const wxString&)>;
	void SetOnSubmit(OnSubmitCb fn)
	{
		m_fnOnSubmit = std::move(fn);
	}

	/* Fires when the cancel ([x]) button is pressed. The bar has already
	   cleared itself by the time this runs. */
	using OnCancelCb = std::function<void()>;
	void SetOnCancel(OnCancelCb fn)
	{
		m_fnOnCancel = std::move(fn);
	}

	/* When set, picking a tag in the suggestion popup forwards the underlying
	   Tag here instead of committing it as a chip / inserting it into the
	   input. Used by the global bar to open a tag detail view on click. */
	using OnTagActivatedCb = std::function<void(PTag)>;
	void SetOnTagActivated(OnTagActivatedCb fn)
	{
		m_fnOnTagActivated = std::move(fn);
		if (NULL != m_pSuggestionPopup)
		{
			m_pSuggestionPopup->SetOnTagActivated(m_fnOnTagActivated);
		}
	}

	void AddChipFromToken(const wxString& sToken)
	{
		if (!m_bChipsEnabled)
		{
			return;
		}
		wxString sTrimmed = sToken;
		sTrimmed.Trim(true).Trim(false);
		if (sTrimmed.IsEmpty())
		{
			return;
		}

		SearchChip* const pChip = new SearchChip(m_pChipsPanel, sTrimmed);
		pChip->GetCloseButton()->Bind(wxEVT_BUTTON, &SearchBarPanel::OnChipCloseClicked, this);
		m_chips.push_back(pChip);
		m_pChipsSizer->Add(pChip, 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
		m_pChipsPanel->Show();
		LayoutChipRow();
		NotifyQueryChanged();
	}

private:
	wxString GetCurrentToken() const
	{
		const wxString sCur = m_pSearchCtrl->GetValue();
		const int nSpace = sCur.Find(wxT(' '), true);
		if (nSpace == wxNOT_FOUND)
		{
			return sCur;
		}
		return sCur.Mid(nSpace + 1);
	}

	void NotifyQueryChanged()
	{
		const wxString sFullQuery = GetFullQuery();
		wxCommandEvent evt(wxEVT_TEXT, m_pSearchCtrl->GetId());
		evt.SetEventObject(m_pSearchCtrl);
		evt.SetString(sFullQuery);
		m_pSearchCtrl->GetEventHandler()->ProcessEvent(evt);

		if (m_fnOnQueryCommitted)
		{
			m_fnOnQueryCommitted(sFullQuery);
		}
	}

	void RemoveChip(SearchChip* pChip)
	{
		const auto it = std::find(m_chips.begin(), m_chips.end(), pChip);
		if (it == m_chips.end())
		{
			return;
		}
		m_chips.erase(it);
		m_pChipsSizer->Detach(pChip);
		pChip->Destroy();
		if (m_chips.empty())
		{
			m_pChipsPanel->Hide();
		}
		LayoutChipRow();
		NotifyQueryChanged();
	}

	/* Re-flow this bar and every ancestor sizer when the chip row appears,
	   grows, or shrinks - otherwise parents keep the pre-chip height until a
	   window resize (e.g. FilesPanel toolbar stuck at search-ctrl-only). */
	void LayoutChipRow()
	{
		Layout();
		for (wxWindow* p = GetParent(); p != NULL; p = p->GetParent())
		{
			p->Layout();
		}
	}

	void OnChipCloseClicked(wxCommandEvent& rEvent)
	{
		wxButton* const pBtn = wxDynamicCast(rEvent.GetEventObject(), wxButton);
		if (NULL == pBtn)
		{
			return;
		}
		SearchChip* const pChip = dynamic_cast<SearchChip*>(pBtn->GetParent());
		if (NULL == pChip)
		{
			return;
		}
		RemoveChip(pChip);
	}

	void OnSearchEnter(wxCommandEvent& rEvent)
	{
		(void)rEvent;
		Submit();
	}

	void OnSearchButton(wxCommandEvent& rEvent)
	{
		(void)rEvent;
		Submit();
	}

	void OnSearchCancelButton(wxCommandEvent& rEvent)
	{
		(void)rEvent;
		ClearAll();
		if (m_fnOnCancel)
		{
			m_fnOnCancel();
		}
	}

	/* Single logical "submit" of the bar's contents. Owns popup dismissal
	   and (when chips are enabled) committing the in-progress token, then
	   emits the OnSubmit message with the full query. */
	void Submit()
	{
		/* A single Enter press makes wxSearchCtrl emit BOTH wxEVT_TEXT_ENTER
		   and wxEVT_SEARCH; collapse the pair into one submit. The flag is
		   cleared on the next event-loop turn, after both have dispatched. */
		if (m_bSubmitting)
		{
			return;
		}
		m_bSubmitting = true;
		CallAfter([this]() { m_bSubmitting = false; });

		const wxString sTok = GetCurrentToken();
		if (m_bChipsEnabled && !sTok.IsEmpty())
		{
			AddChipFromToken(sTok);
			m_pSearchCtrl->ChangeValue(wxEmptyString);
		}

		if (NULL != m_pSuggestionPopup)
		{
			m_pSuggestionPopup->Dismiss();
		}

		if (m_fnOnSubmit)
		{
			m_fnOnSubmit(GetFullQuery());
		}
	}

	void OnSearchText(wxCommandEvent& rEvent)
	{
		rEvent.Skip();
		ShowSuggestionPopupForCurrentToken();
	}

	void ShowSuggestionPopupForCurrentToken()
	{
		const wxString sTok = GetCurrentToken();
		if (sTok.IsEmpty())
		{
			if (NULL != m_pSuggestionPopup)
			{
				m_pSuggestionPopup->Dismiss();
			}
			return;
		}

		const std::vector<SearchEngine::Suggestion> rS =
			SearchEngine::Suggest(sTok, UI_SEARCH_SUGGEST_MAX_RESULTS);
		if (rS.empty())
		{
			if (NULL != m_pSuggestionPopup)
			{
				m_pSuggestionPopup->Dismiss();
			}
			return;
		}

		if (NULL == m_pSuggestionPopup)
		{
			m_pSuggestionPopup = new SuggestionPopup(this,
				[this](const wxString& sToken) {
					if (m_bChipsEnabled)
					{
						AddChipFromToken(sToken);
						m_pSearchCtrl->ChangeValue(wxEmptyString);
					}
					else
					{
						const wxString sCur = m_pSearchCtrl->GetValue();
						const int nSpace = sCur.Find(wxT(' '), true);
						const wxString sPrefix =
							(nSpace == wxNOT_FOUND) ? wxString()
							                        : sCur.Mid(0, nSpace + 1);
						m_pSearchCtrl->ChangeValue(sPrefix + sToken);
						m_pSearchCtrl->SetInsertionPointEnd();
					}
					m_pSearchCtrl->SetFocus();
				}
			);
		}
		/* (Re)install the tag-activation hook each time so a callback set
		   before the popup was lazily created still takes effect. */
		m_pSuggestionPopup->SetOnTagActivated(m_fnOnTagActivated);
		m_pSuggestionPopup->Populate(rS);

		const wxPoint ptOrigin = m_pSearchCtrl->ClientToScreen(
			wxPoint(0, m_pSearchCtrl->GetSize().GetHeight())
		);
		const wxSize szCtrl = m_pSearchCtrl->GetSize();
		wxSize szPop = m_pSuggestionPopup->GetSize();
		if (szPop.GetWidth() < szCtrl.GetWidth())
		{
			szPop.SetWidth(szCtrl.GetWidth());
			m_pSuggestionPopup->SetSize(szPop);
		}
		m_pSuggestionPopup->Position(ptOrigin, wxSize(0, 0));
		m_pSuggestionPopup->Popup();
	}

	void OnSearchKillFocus(wxFocusEvent& rEvent)
	{
		rEvent.Skip();
	}

	void OnSearchSetFocus(wxFocusEvent& rEvent)
	{
		rEvent.Skip();
		CallAfter([this]() {
			ShowSuggestionPopupForCurrentToken();
		});
	}

	void OnSearchLeftUp(wxMouseEvent& rEvent)
	{
		rEvent.Skip();
		if (NULL != m_pSuggestionPopup && m_pSuggestionPopup->IsShown())
		{
			return;
		}
		ShowSuggestionPopupForCurrentToken();
	}

	void OnSearchCharHook(wxKeyEvent& rEvent)
	{
		const int nCode = rEvent.GetKeyCode();
		const bool bPopupUp = (NULL != m_pSuggestionPopup) && m_pSuggestionPopup->IsShown();

		if (bPopupUp)
		{
			if (WXK_DOWN == nCode)
			{
				m_pSuggestionPopup->MoveHighlight(+1);
				return;
			}
			if (WXK_UP == nCode)
			{
				m_pSuggestionPopup->MoveHighlight(-1);
				return;
			}
			if (WXK_RETURN == nCode || WXK_NUMPAD_ENTER == nCode)
			{
				if (m_pSuggestionPopup->CommitHighlighted())
				{
					return;
				}
			}
			else if (WXK_ESCAPE == nCode)
			{
				m_pSuggestionPopup->Dismiss();
				return;
			}
		}

		rEvent.Skip();
	}

	bool                     m_bChipsEnabled;
	wxSearchCtrl*            m_pSearchCtrl;
	wxPanel*                 m_pChipsPanel;
	wxWrapSizer*             m_pChipsSizer;
	std::vector<SearchChip*> m_chips;
	SuggestionPopup*         m_pSuggestionPopup;
	OnQueryCommittedCb       m_fnOnQueryCommitted;
	OnSubmitCb               m_fnOnSubmit;
	OnCancelCb               m_fnOnCancel;
	OnTagActivatedCb         m_fnOnTagActivated;
	/* Guards against the duplicate submit gesture described in Submit(). */
	bool                     m_bSubmitting = false;
};

/* ========================================================================= */
/* ============================ RainbowDivider ============================= */
/* ========================================================================= */
/* Thin vertical strip that paints a top-to-bottom rainbow gradient (HSV
   hue sweep). Used as a divider between paired panels. */
class RainbowDivider : public BaseView
{
public:
	RainbowDivider(wxWindow* pParent, int nThicknessPx = 2)
		: BaseView(pParent, AppView::None, wxID_ANY, wxDefaultPosition, wxSize(nThicknessPx, -1))
	{
		SetMinSize(wxSize(nThicknessPx, -1));
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		Bind(wxEVT_PAINT, &RainbowDivider::OnPaint, this);
	}

private:
	void OnPaint(wxPaintEvent&)
	{
		wxPaintDC dc(this);
		const wxSize size = GetClientSize();
		const int    nH   = size.GetHeight();
		const int    nW   = size.GetWidth();
		if (nH <= 0 || nW <= 0)
		{
			return;
		}

		for (int y = 0; y < nH; y++)
		{
			const double dHue = static_cast<double>(y) / static_cast<double>(nH);
			const wxImage::HSVValue hsv(dHue, 1.0, 1.0);
			const wxImage::RGBValue rgb = wxImage::HSVtoRGB(hsv);
			dc.SetPen(wxPen(wxColour(rgb.red, rgb.green, rgb.blue)));
			dc.DrawLine(0, y, nW, y);
		}
	}
};

#endif
