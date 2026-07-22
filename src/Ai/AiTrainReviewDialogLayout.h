#ifndef AI_TRAIN_REVIEW_DIALOG_LAYOUT_H
#define AI_TRAIN_REVIEW_DIALOG_LAYOUT_H

#include <wx/stattext.h>

namespace AiTrainReviewDialogLayout
{
const int DialogWidthPx = 760;
const int DialogHeightPx = 680;
const int DialogMinWidthPx = 680;
const int DialogMinHeightPx = 480;
const int ContentMarginPx = 12;
const int ListMinHeightPx = 96;
const int SpinWidthPx = 120;
const int ScrollRatePx = 12;
const int AssessmentBadgeMinHeightPx = 56;
const int AssessmentHelpBtnSizePx = 28;
const int BadgeWrapRightReservePx = 220;
const int BadgeWrapMinWidthPx = 240;

inline wxStaticText* NewWrappingText(wxWindow* pParent, const wxString& sText = wxEmptyString)
{
	return new wxStaticText(pParent, wxID_ANY, sText, wxDefaultPosition,
		wxDefaultSize, wxST_NO_AUTORESIZE);
}

inline void WrapText(wxStaticText* pText, const wxString& sText, int nWidth)
{
	if (NULL != pText && nWidth > 0)
	{
		pText->SetLabel(sText);
		pText->Wrap(nWidth);
	}
}
}

#endif
