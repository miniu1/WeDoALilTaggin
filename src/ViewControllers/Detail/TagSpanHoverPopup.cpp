#include "TagSpanHoverPopup.h"

#include "Localization.h"
#include "Theme.h"
#include "UiLayout.h"

#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/settings.h>

#include <algorithm>

namespace {

const int kMaxPopupRangeLines = 8;

} /* anonymous namespace */

TagSpanHoverPopup::TagSpanHoverPopup(wxWindow* pParent)
	: wxPopupWindow(pParent, wxBORDER_SIMPLE),
	  m_pTitle(NULL),
	  m_pMiniTimeline(NULL),
	  m_pRangeSizer(NULL),
	  m_pBody(NULL)
{
	m_pBody = new wxPanel(this, wxID_ANY);
	m_pBody->SetBackgroundColour(Theme::instance().Get(ColorRole::PanelBg));

	m_pTitle = new wxStaticText(m_pBody, wxID_ANY, wxString());
	wxFont titleFont = m_pTitle->GetFont();
	titleFont.MakeBold();
	m_pTitle->SetFont(titleFont);
	m_pTitle->SetForegroundColour(Theme::instance().Get(ColorRole::Text));

	m_pMiniTimeline = new TemporalTimelineView(m_pBody);
	m_pMiniTimeline->SetMinSize(wxSize(
		UI_TAG_SPAN_POPUP_WIDTH_PX - (2 * UI_TAG_SPAN_POPUP_PAD_PX),
		UI_TEMPORAL_TIMELINE_HEIGHT_PX));

	m_pRangeSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* const pBodySizer = new wxBoxSizer(wxVERTICAL);
	pBodySizer->Add(m_pTitle, 0, wxEXPAND | wxBOTTOM, UI_TAG_SPAN_POPUP_GAP_PX);
	pBodySizer->Add(m_pMiniTimeline, 0, wxEXPAND | wxBOTTOM, UI_TAG_SPAN_POPUP_GAP_PX);
	pBodySizer->Add(m_pRangeSizer, 0, wxEXPAND);
	m_pBody->SetSizer(pBodySizer);

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	pRoot->Add(m_pBody, 1, wxEXPAND | wxALL, UI_TAG_SPAN_POPUP_PAD_PX);
	SetSizer(pRoot);
}

void TagSpanHoverPopup::RebuildRangeLabels(const std::vector<wxString>& rRangeLabels)
{
	if (NULL == m_pRangeSizer)
	{
		return;
	}

	m_pRangeSizer->Clear(true);

	const size_t unCount = std::min(
		rRangeLabels.size(),
		static_cast<size_t>(kMaxPopupRangeLines));
	for (size_t i = 0; i < unCount; ++i)
	{
		wxStaticText* const pLine = new wxStaticText(
			m_pBody,
			wxID_ANY,
			rRangeLabels[i]);
		pLine->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		m_pRangeSizer->Add(pLine, 0, wxEXPAND | wxTOP, (0 == i) ? 0 : 2);
	}

	if (rRangeLabels.size() > unCount)
	{
		wxStaticText* const pMore = new wxStaticText(
			m_pBody,
			wxID_ANY,
			wxString::Format(wxT("+%zu"), rRangeLabels.size() - unCount));
		pMore->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		m_pRangeSizer->Add(pMore, 0, wxEXPAND | wxTOP, 2);
	}
}

void TagSpanHoverPopup::SetContent(
	const wxString& sTitle,
	int64_t nDurationMs,
	bool bDurationKnown,
	const std::vector<CTimelineSpanVisual>& rSpans,
	const std::vector<wxString>& rRangeLabels)
{
	if (NULL != m_pTitle)
	{
		m_pTitle->SetLabel(sTitle);
	}
	if (NULL != m_pMiniTimeline)
	{
		m_pMiniTimeline->SetDurationKnown(bDurationKnown);
		m_pMiniTimeline->SetDurationMs(nDurationMs);
		m_pMiniTimeline->SetSpans(rSpans);
	}
	RebuildRangeLabels(rRangeLabels);

	if (NULL != m_pBody)
	{
		m_pBody->Layout();
		m_pBody->Fit();
	}
	Layout();
	Fit();
}

void TagSpanHoverPopup::ShowNear(const wxRect& rcScreenAnchor)
{
	const wxSize sz = GetBestSize();
	SetSize(sz);

	int nX = rcScreenAnchor.GetLeft();
	int nY = rcScreenAnchor.GetBottom() + UI_TAG_SPAN_POPUP_GAP_PX;

	const int nDisplayW = wxSystemSettings::GetMetric(wxSYS_SCREEN_X);
	const int nDisplayH = wxSystemSettings::GetMetric(wxSYS_SCREEN_Y);
	if ((nX + sz.x) > nDisplayW)
	{
		nX = std::max(0, nDisplayW - sz.x);
	}
	if ((nY + sz.y) > nDisplayH)
	{
		nY = std::max(0, rcScreenAnchor.GetTop() - sz.y - UI_TAG_SPAN_POPUP_GAP_PX);
	}

	Position(wxPoint(nX, nY), wxSize(0, 0));
	Show();
}

void TagSpanHoverPopup::Dismiss()
{
	if (IsShown())
	{
		Hide();
	}
}
