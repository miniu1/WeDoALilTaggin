#include "TemporalTimelineView.h"

#include "Localization.h"
#include "TemporalTimeFormat.h"
#include "Theme.h"
#include "UiLayout.h"

#include <wx/dcbuffer.h>

#include <algorithm>

namespace {

const int64_t kFallbackDurationMs = 60000;

} /* anonymous namespace */

TemporalTimelineView::TemporalTimelineView(wxWindow* pParent)
	: wxPanel(pParent, wxID_ANY, wxDefaultPosition,
		wxSize(-1, UI_TEMPORAL_TIMELINE_HEIGHT_PX)),
	  m_nDurationMs(kFallbackDurationMs),
	  m_bDurationKnown(false),
	  m_nHighlightSpanId(TemporalAnnotation::kInvalidSpanId),
	  m_nHoverIndex(-1)
{
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	SetMinSize(wxSize(-1, UI_TEMPORAL_TIMELINE_HEIGHT_PX));

	Bind(wxEVT_PAINT, &TemporalTimelineView::OnPaint, this);
	Bind(wxEVT_MOTION, &TemporalTimelineView::OnMotion, this);
	Bind(wxEVT_LEAVE_WINDOW, &TemporalTimelineView::OnLeave, this);
	Bind(wxEVT_LEFT_UP, &TemporalTimelineView::OnLeftUp, this);
	Bind(wxEVT_RIGHT_UP, &TemporalTimelineView::OnRightUp, this);
}

void TemporalTimelineView::SetDurationMs(int64_t nDurationMs)
{
	m_nDurationMs = (nDurationMs > 0) ? nDurationMs : kFallbackDurationMs;
	Refresh();
}

void TemporalTimelineView::SetDurationKnown(bool bKnown)
{
	m_bDurationKnown = bKnown;
	Refresh();
}

void TemporalTimelineView::SetSpans(const std::vector<CTimelineSpanVisual>& rSpans)
{
	m_Spans = rSpans;
	Refresh();
}

void TemporalTimelineView::SetHighlightedSpanId(int64_t nSpanId)
{
	m_nHighlightSpanId = nSpanId;
	Refresh();
}

wxRect TemporalTimelineView::SpanRect(const CTimelineSpanVisual& rSpan, int nLane) const
{
	const wxSize sz = GetClientSize();
	const int nInnerW = std::max(1, sz.x - (2 * UI_TEMPORAL_TIMELINE_PAD_PX));
	const int64_t nDur = (m_nDurationMs > 0) ? m_nDurationMs : kFallbackDurationMs;
	const double dStart =
		static_cast<double>(std::max<int64_t>(0, rSpan.nStartMs)) / static_cast<double>(nDur);
	const double dEnd =
		static_cast<double>(std::max<int64_t>(rSpan.nStartMs, rSpan.nEndMs))
		/ static_cast<double>(nDur);
	const int nX0 = UI_TEMPORAL_TIMELINE_PAD_PX
		+ static_cast<int>(dStart * static_cast<double>(nInnerW));
	const int nX1 = UI_TEMPORAL_TIMELINE_PAD_PX
		+ static_cast<int>(dEnd * static_cast<double>(nInnerW));
	const int nY = UI_TEMPORAL_TIMELINE_PAD_PX
		+ nLane * (UI_TEMPORAL_TIMELINE_LANE_H_PX + UI_TEMPORAL_TIMELINE_LANE_GAP_PX);
	return wxRect(
		nX0,
		nY,
		std::max(2, nX1 - nX0),
		UI_TEMPORAL_TIMELINE_LANE_H_PX);
}

int TemporalTimelineView::HitTestSpan(int nX, int nY) const
{
	int nHit = -1;
	for (size_t i = 0; i < m_Spans.size(); ++i)
	{
		const int nLane = static_cast<int>(i % 3);
		if (SpanRect(m_Spans[i], nLane).Contains(nX, nY))
		{
			nHit = static_cast<int>(i);
			break;
		}
	}
	return nHit;
}

void TemporalTimelineView::OnPaint(wxPaintEvent& /*rEvent*/)
{
	wxAutoBufferedPaintDC dc(this);
	const wxSize sz = GetClientSize();
	dc.SetBackground(wxBrush(Theme::instance().Get(ColorRole::PanelBg)));
	dc.Clear();

	const wxColour cTrack = Theme::instance().Get(ColorRole::ChipFill);
	const wxColour cText = Theme::instance().Get(ColorRole::Text);
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.SetBrush(wxBrush(cTrack));
	dc.DrawRectangle(
		UI_TEMPORAL_TIMELINE_PAD_PX,
		UI_TEMPORAL_TIMELINE_PAD_PX,
		std::max(1, sz.x - (2 * UI_TEMPORAL_TIMELINE_PAD_PX)),
		UI_TEMPORAL_TIMELINE_LANE_H_PX);

	for (size_t i = 0; i < m_Spans.size(); ++i)
	{
		const int nLane = static_cast<int>(i % 3);
		const wxRect rc = SpanRect(m_Spans[i], nLane);
		wxColour c = m_Spans[i].cFill;
		if ((m_Spans[i].nSpanId == m_nHighlightSpanId)
			|| (static_cast<int>(i) == m_nHoverIndex))
		{
			c = wxColour(
				static_cast<unsigned char>(std::min(255, c.Red() + 40)),
				static_cast<unsigned char>(std::min(255, c.Green() + 40)),
				static_cast<unsigned char>(std::min(255, c.Blue() + 40)));
		}
		dc.SetBrush(wxBrush(c));
		dc.DrawRectangle(rc);
	}

	dc.SetTextForeground(cText);
	wxString sLabel;
	if (!m_bDurationKnown)
	{
		sLabel = Localization::instance().GetString(STRING_ID::STR_TIMELINE_DURATION_UNKNOWN);
	}
	else
	{
		sLabel = wxString::FromUTF8(TemporalTimeFormat::FormatClock(0).c_str())
			+ wxT("  /  ")
			+ wxString::FromUTF8(TemporalTimeFormat::FormatClock(m_nDurationMs).c_str());
	}
	dc.DrawText(
		sLabel,
		UI_TEMPORAL_TIMELINE_PAD_PX,
		sz.y - dc.GetCharHeight() - 2);
}

void TemporalTimelineView::OnMotion(wxMouseEvent& rEvent)
{
	const int nHit = HitTestSpan(rEvent.GetX(), rEvent.GetY());
	if (nHit != m_nHoverIndex)
	{
		if ((m_nHoverIndex >= 0) && (m_nHoverIndex < static_cast<int>(m_Spans.size()))
			&& m_fnHover)
		{
			m_fnHover(m_Spans[static_cast<size_t>(m_nHoverIndex)].nSpanId, false);
		}
		m_nHoverIndex = nHit;
		if ((m_nHoverIndex >= 0) && m_fnHover)
		{
			m_fnHover(m_Spans[static_cast<size_t>(m_nHoverIndex)].nSpanId, true);
			SetToolTip(wxString::FromUTF8(
				m_Spans[static_cast<size_t>(m_nHoverIndex)].sLabel.c_str())
				+ wxT("  ")
				+ wxString::FromUTF8(TemporalTimeFormat::FormatRange(
					m_Spans[static_cast<size_t>(m_nHoverIndex)].nStartMs,
					m_Spans[static_cast<size_t>(m_nHoverIndex)].nEndMs).c_str()));
		}
		else
		{
			UnsetToolTip();
		}
		Refresh();
	}
	rEvent.Skip();
}

void TemporalTimelineView::OnLeave(wxMouseEvent& rEvent)
{
	if ((m_nHoverIndex >= 0) && (m_nHoverIndex < static_cast<int>(m_Spans.size()))
		&& m_fnHover)
	{
		m_fnHover(m_Spans[static_cast<size_t>(m_nHoverIndex)].nSpanId, false);
	}
	m_nHoverIndex = -1;
	UnsetToolTip();
	Refresh();
	rEvent.Skip();
}

void TemporalTimelineView::OnLeftUp(wxMouseEvent& rEvent)
{
	const int nHit = HitTestSpan(rEvent.GetX(), rEvent.GetY());
	if ((nHit >= 0) && m_fnClick)
	{
		m_fnClick(m_Spans[static_cast<size_t>(nHit)].nSpanId);
	}
	rEvent.Skip();
}

void TemporalTimelineView::OnRightUp(wxMouseEvent& rEvent)
{
	const int nHit = HitTestSpan(rEvent.GetX(), rEvent.GetY());
	const int64_t nSpanId = (nHit >= 0)
		? m_Spans[static_cast<size_t>(nHit)].nSpanId
		: TemporalAnnotation::kInvalidSpanId;
	if (m_fnContext)
	{
		m_fnContext(nSpanId, rEvent.GetPosition());
	}
	rEvent.Skip();
}
