#ifndef TAG_SPAN_HOVER_POPUP_H
#define TAG_SPAN_HOVER_POPUP_H

#include "TemporalTimelineView.h"

#include <wx/popupwin.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <cstdint>
#include <vector>

class wxPanel;

/* Small hover popup near a tag chip: mini timeline + range list for that
   tag's temporal spans. View-only — controller supplies the visuals. */
class TagSpanHoverPopup : public wxPopupWindow
{
public:
	explicit TagSpanHoverPopup(wxWindow* pParent);

	void SetContent(
		const wxString& sTitle,
		int64_t nDurationMs,
		bool bDurationKnown,
		const std::vector<CTimelineSpanVisual>& rSpans,
		const std::vector<wxString>& rRangeLabels);

	void ShowNear(const wxRect& rcScreenAnchor);
	void Dismiss();

private:
	void RebuildRangeLabels(const std::vector<wxString>& rRangeLabels);

	wxStaticText*         m_pTitle;
	TemporalTimelineView* m_pMiniTimeline;
	wxBoxSizer*           m_pRangeSizer;
	wxPanel*              m_pBody;
};

#endif
