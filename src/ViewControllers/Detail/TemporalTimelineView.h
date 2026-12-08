#ifndef TEMPORAL_TIMELINE_VIEW_H
#define TEMPORAL_TIMELINE_VIEW_H

#include "TemporalAnnotation.h"

#include <wx/colour.h>
#include <wx/panel.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/* One painted lane segment on the File Details temporal strip. */
struct CTimelineSpanVisual
{
	int64_t     nSpanId;
	int64_t     nStartMs;
	int64_t     nEndMs;
	std::string sLabel;
	bool        bEntity;
	wxColour    cFill;
};

/* Custom-paint timeline under the File Details preview. Mouse events bubble
   to the controller via callbacks — no domain decisions here. */
class TemporalTimelineView : public wxPanel
{
public:
	using SpanHoverCb = std::function<void(int64_t nSpanId, bool bEnter)>;
	using SpanClickCb = std::function<void(int64_t nSpanId)>;
	using ContextCb   = std::function<void(int64_t nSpanId, const wxPoint& ptClient)>;

	explicit TemporalTimelineView(wxWindow* pParent);

	void SetDurationMs(int64_t nDurationMs);
	void SetDurationKnown(bool bKnown);
	void SetSpans(const std::vector<CTimelineSpanVisual>& rSpans);
	void SetHighlightedSpanId(int64_t nSpanId);

	void SetOnSpanHover(SpanHoverCb fn) { m_fnHover = std::move(fn); }
	void SetOnSpanClick(SpanClickCb fn) { m_fnClick = std::move(fn); }
	void SetOnContextMenu(ContextCb fn) { m_fnContext = std::move(fn); }

private:
	void OnPaint(wxPaintEvent& rEvent);
	void OnMotion(wxMouseEvent& rEvent);
	void OnLeave(wxMouseEvent& rEvent);
	void OnLeftUp(wxMouseEvent& rEvent);
	void OnRightUp(wxMouseEvent& rEvent);

	int HitTestSpan(int nX, int nY) const;
	wxRect SpanRect(const CTimelineSpanVisual& rSpan, int nLane) const;

	int64_t                          m_nDurationMs;
	bool                             m_bDurationKnown;
	int64_t                          m_nHighlightSpanId;
	int                              m_nHoverIndex;
	std::vector<CTimelineSpanVisual> m_Spans;
	SpanHoverCb                      m_fnHover;
	SpanClickCb                      m_fnClick;
	ContextCb                        m_fnContext;
};

#endif
