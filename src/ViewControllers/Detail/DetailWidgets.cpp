#include "DetailWidgets.h"

#include "AttributeDetailsView.h"
#include "EntityDetailsView.h"
#include "FileDetailsView.h"
#include "Localization.h"
#include "SearchWidgets.h"
#include "TagDetailsView.h"
#include "Theme.h"
#include "ThemeWidgets.h"
#include "UiLayout.h"
#include "ViewManager.h"

#include <wx/dcbuffer.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace {

const int ATTR_VISUAL_MIN_WIDTH_PX  = 120;
const int ATTR_VISUAL_MIN_HEIGHT_PX = 100;

const int NAV_CHIP_PAD_H_PX = 9;
const int NAV_CHIP_PAD_V_PX = 4;

/* Remove ("x") affordance inside a NavChip: square box as tall as the text,
   separated from the label by a small gap; the cross is inset within it. */
const int    NAV_CHIP_REMOVE_GAP_PX        = 3;
const int    NAV_CHIP_REMOVE_RIGHT_PAD_PX  = 5;
const double NAV_CHIP_REMOVE_CROSS_INSET   = 0.28;
const int    NAV_CHIP_REMOVE_CROSS_PEN_PX  = 2;

wxString TagNameOrEmpty(PTag pTag)
{
	if (NULL == pTag)
	{
		return wxString();
	}
	return wxString::FromUTF8(pTag->getName().c_str());
}

wxString AttributeNameOrEmpty(PAttr pAttr)
{
	if (NULL == pAttr)
	{
		return wxString();
	}
	const PTag pName = pAttr->getName();
	return TagNameOrEmpty(pName);
}

wxString EntityDisplayName(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return wxString();
	}
	const PTag pDisp = pEntity->GetDisplayName();
	if (NULL != pDisp)
	{
		return TagNameOrEmpty(pDisp);
	}
	return wxString::Format(
		Localization::instance().GetString(STRING_ID::STR_ENTITY_ID_FMT),
		Localization::instance().GetString(STRING_ID::STR_KIND_ENTITY),
		pEntity->GetId());
}

wxColour ResolveParentBackground(wxWindow* pWindow)
{
	if (NULL == pWindow)
	{
		return Theme::instance().Get(ColorRole::PanelBg);
	}

	wxColor cBg;
	wxWindow* pParent = pWindow->GetParent();
	if (NULL == pParent)
	{
		cBg = Theme::instance().Get(ColorRole::PanelBg);
	}
	else
	{
		cBg = pParent->GetBackgroundColour();
		if (!cBg.IsOk())
		{
			cBg = Theme::instance().Get(ColorRole::PanelBg);
		}
	}

	return cBg;
}

void ApplyThemeInheritingParentBackground(BaseView* pView)
{
	if (NULL == pView)
	{
		return;
	}

	const Theme& theme = Theme::instance();
	pView->SetBackgroundColour(ResolveParentBackground(pView));
	pView->SetForegroundColour(theme.Get(ColorRole::Text));
	ThemeWidgets::ApplyToDescendants(pView, theme);
	pView->Refresh(false);
}

} /* anonymous namespace */

namespace DetailWidgets {

DetailNav StandardDetailNavigation()
{
	return [](ENTITY_TYPE_T kind, PGenEntity pObj) {
		if (NULL == pObj)
		{
			return;
		}
		switch (kind)
		{
		case ENTITY_TYPE_TAG:
		{
			TagDetailsArgs args;
			args.pTag = static_cast<PTag>(pObj);
			ViewManager::instance().RequestView(AppView::TagDetails, &args);
			break;
		}
		case ENTITY_TYPE_ATTRIBUTE:
		{
			AttributeDetailsArgs args;
			args.pAttr = static_cast<PAttr>(pObj);
			ViewManager::instance().RequestView(AppView::AttributeDetails, &args);
			break;
		}
		case ENTITY_TYPE_ENTITY:
		{
			EntityDetailsArgs args;
			args.pEntity = static_cast<PEntity>(pObj);
			ViewManager::instance().RequestView(AppView::EntityDetails, &args);
			break;
		}
		case ENTITY_TYPE_FILE:
		{
			FileDetailsArgs args;
			args.pFile = static_cast<PFile>(pObj);
			ViewManager::instance().RequestView(AppView::FileDetails, &args);
			break;
		}
		}
	};
}

void ClearSizerChildren(wxSizer* pSizer)
{
	if (NULL == pSizer)
	{
		return;
	}

	while (pSizer->GetItemCount() > 0)
	{
		wxSizerItem* const pItem = pSizer->GetItem(static_cast<size_t>(0));
		if (NULL == pItem)
		{
			pSizer->Remove(0);
			continue;
		}

		if (pItem->IsSizer())
		{
			wxSizer* const pChildSizer = pItem->GetSizer();
			if (NULL != pChildSizer)
			{
				ClearSizerChildren(pChildSizer);

				/* Remove() deletes the wxSizerItem; its destructor deletes
				   the child wxSizer. Do not delete pChildSizer again. */
				pSizer->Remove(pChildSizer);
			}
		}
		else if (pItem->IsWindow())
		{
			wxWindow* const pWin = pItem->GetWindow();
			if (NULL != pWin)
			{
				/* Destroy() detaches the window from this sizer. */
				pWin->Destroy();
			}
		}
		else
		{
			pSizer->Remove(0);
		}
	}
}

/* ------------------------------------------------------------------------- */
/* NavChip                                                                   */
/* ------------------------------------------------------------------------- */

NavChip::NavChip(wxWindow*       pParent,
                 const wxString& sLabel,
                 ENTITY_TYPE_T   kKind,
                 PGenEntity      pObj,
                 DetailNav       fnNavigate,
                 DetailAction    fnOnRemove,
                 const wxString& sRemoveTooltip)
	: BaseView(pParent),
	  m_sLabel(sLabel),
	  m_kind(kKind),
	  m_pObj(pObj),
	  m_fnNavigate(std::move(fnNavigate)),
	  m_fnOnRemove(std::move(fnOnRemove)),
	  m_sRemoveTooltip(sRemoveTooltip),
	  m_bLeftDown(false),
	  m_bRemoveDown(false),
	  m_bRemoveHovered(false)
{
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	SetCursor(wxCursor(wxCURSOR_HAND));

	/* Size from the label text; the pill is drawn entirely in OnPaint so we
	   do not need a child wxStaticText (which paints an opaque background on
	   MSW and clips the rounded rectangle in the middle). */
	const wxSize textSize = GetTextExtent(sLabel);
	int nWidth = textSize.x + 2 * NAV_CHIP_PAD_H_PX;
	if (HasRemove())
	{
		nWidth += NAV_CHIP_REMOVE_GAP_PX + textSize.y
			+ NAV_CHIP_REMOVE_RIGHT_PAD_PX - NAV_CHIP_PAD_H_PX;
	}
	SetMinSize(wxSize(nWidth, textSize.y + 2 * NAV_CHIP_PAD_V_PX));

	Bind(wxEVT_PAINT, &NavChip::OnPaint, this);
	Bind(wxEVT_LEFT_DOWN, &NavChip::OnLeftDown, this);
	Bind(wxEVT_LEFT_UP, &NavChip::OnClick, this);
	if (HasRemove())
	{
		Bind(wxEVT_MOTION, &NavChip::OnMotion, this);
		Bind(wxEVT_LEAVE_WINDOW, &NavChip::OnLeave, this);
	}
}

wxRect NavChip::GetRemoveRect() const
{
	wxRect rRemove;
	if (HasRemove())
	{
		const wxSize Client = GetClientSize();
		const int nBox = GetCharHeight();
		rRemove = wxRect(
			Client.x - NAV_CHIP_REMOVE_RIGHT_PAD_PX - nBox,
			(Client.y - nBox) / 2,
			nBox,
			nBox);
	}
	return rRemove;
}

void NavChip::SetRemoveHovered(bool bHovered)
{
	if (m_bRemoveHovered != bHovered)
	{
		m_bRemoveHovered = bHovered;
		if (bHovered)
		{
			SetToolTip(m_sRemoveTooltip);
		}
		else
		{
			UnsetToolTip();
		}
		Refresh(false);
	}
}

void NavChip::OnMotion(wxMouseEvent& rEvent)
{
	SetRemoveHovered(GetRemoveRect().Contains(rEvent.GetPosition()));
	rEvent.Skip();
}

void NavChip::OnLeave(wxMouseEvent& rEvent)
{
	SetRemoveHovered(false);
	m_bRemoveDown = false;
	rEvent.Skip();
}

void NavChip::ApplyTheme()
{
	ThemeWidgets::ApplyToDescendants(this, Theme::instance());
	Refresh(false);
}

void NavChip::OnPaint(wxPaintEvent& /*rEvent*/)
{
	wxAutoBufferedPaintDC dc(this);
	const Theme& theme = Theme::instance();

	/* Clear to the real parent background first. Anti-aliased rounded-rect
	   corners blend the pen colour with whatever sits behind the pill; if the
	   buffer is not cleared, that fringe shows up as a blue halo. */
	const wxColour cBg = ResolveParentBackground(this);
	dc.SetBackground(wxBrush(cBg));
	dc.Clear();

	wxRect r = GetClientRect();
	if (r.width > 2 && r.height > 2)
	{
		/* Keep the 1 px pen fully inside the client rect on MSW. */
		r.Deflate(1);
	}

	dc.SetBrush(wxBrush(theme.Get(ColorRole::ChipFill)));
	dc.SetPen(wxPen(theme.Get(ColorRole::ChipBorder), 1));
	dc.DrawRoundedRectangle(r, UI_CHIP_CORNER_RADIUS_PX);

	wxRect rLabel = GetClientRect();
	if (HasRemove())
	{
		const wxRect rRemove = GetRemoveRect();
		rLabel.x     = NAV_CHIP_PAD_H_PX;
		rLabel.width = rRemove.x - NAV_CHIP_REMOVE_GAP_PX - NAV_CHIP_PAD_H_PX;

		if (m_bRemoveHovered)
		{
			dc.SetBrush(wxBrush(theme.Get(ColorRole::Hover)));
			dc.SetPen(*wxTRANSPARENT_PEN);
			dc.DrawEllipse(rRemove);
		}

		const int nInset = static_cast<int>(rRemove.width * NAV_CHIP_REMOVE_CROSS_INSET);
		const int nL = rRemove.x + nInset;
		const int nT = rRemove.y + nInset;
		const int nR = rRemove.GetRight() - nInset;
		const int nB = rRemove.GetBottom() - nInset;
		dc.SetPen(wxPen(theme.Get(ColorRole::Text), NAV_CHIP_REMOVE_CROSS_PEN_PX));
		dc.DrawLine(nL, nT, nR, nB);
		dc.DrawLine(nL, nB, nR, nT);
	}

	dc.SetTextForeground(theme.Get(ColorRole::Text));
	dc.SetBackgroundMode(wxTRANSPARENT);
	dc.DrawLabel(m_sLabel, rLabel, wxALIGN_CENTER);
}

void NavChip::OnLeftDown(wxMouseEvent& rEvent)
{
	m_bLeftDown = true;
	m_bRemoveDown = HasRemove() && GetRemoveRect().Contains(rEvent.GetPosition());
}

void NavChip::OnClick(wxMouseEvent& rEvent)
{
	/* Ignore mouse-up that was not preceded by a down on this chip (e.g. the
	   tail end of a catalog thumbnail double-click that lands here after the
	   detail view appears under the cursor). */
	if (!m_bLeftDown)
	{
		return;
	}
	m_bLeftDown = false;
	const bool bRemoveClick = m_bRemoveDown && GetRemoveRect().Contains(rEvent.GetPosition());
	m_bRemoveDown = false;

	if (rEvent.GetClickCount() >= 2)
	{
		return;
	}

	if (bRemoveClick)
	{
		/* Deferred: the handler typically rebuilds the chip list, which
		   destroys this window; copy the callback so nothing touches this. */
		const DetailAction fnRemove = m_fnOnRemove;
		wxTheApp->CallAfter([fnRemove]() { fnRemove(); });
	}
	else if (m_fnNavigate && NULL != m_pObj)
	{
		m_fnNavigate(m_kind, m_pObj);
	}
}

/* ------------------------------------------------------------------------- */
/* TagChip                                                                   */
/* ------------------------------------------------------------------------- */

TagChip::TagChip(
	wxWindow* pParent,
	PTag      pTag,
	DetailNav fnNavigate,
	TagHover  fnHover,
	TagRemove fnRemove)
	: BaseView(pParent),
	  m_pInner(NULL),
	  m_pTag(pTag),
	  m_fnHover(std::move(fnHover)),
	  m_bSpatialHighlight(false)
{
	SetBackgroundColour(pParent->GetBackgroundColour());
	SetBackgroundStyle(wxBG_STYLE_PAINT);

	DetailAction fnOnRemove;
	if (fnRemove)
	{
		fnOnRemove = [fnRemove, pTag]() { fnRemove(pTag); };
	}

	m_pInner = new NavChip(
		this,
		TagNameOrEmpty(pTag),
		ENTITY_TYPE_TAG,
		pTag,
		std::move(fnNavigate),
		fnOnRemove,
		Localization::instance().GetString(STRING_ID::STR_TAG_REMOVE_FROM_FILE_TOOLTIP));

	wxBoxSizer* const pSizer = new wxBoxSizer(wxHORIZONTAL);
	pSizer->Add(m_pInner, 0, wxALIGN_CENTER);
	SetSizer(pSizer);

	Bind(wxEVT_ENTER_WINDOW, &TagChip::OnEnter, this);
	Bind(wxEVT_LEAVE_WINDOW, &TagChip::OnLeave, this);
	if (NULL != m_pInner)
	{
		m_pInner->Bind(wxEVT_ENTER_WINDOW, &TagChip::OnEnter, this);
		m_pInner->Bind(wxEVT_LEAVE_WINDOW, &TagChip::OnLeave, this);
	}
}

void TagChip::ApplyTheme()
{
	ApplyThemeInheritingParentBackground(this);
	if (m_bSpatialHighlight)
	{
		SetBackgroundColour(Theme::instance().Get(ColorRole::Hover));
	}
}

void TagChip::SetSpatialHighlight(bool bHighlight)
{
	m_bSpatialHighlight = bHighlight;
	ApplyTheme();
	Refresh(false);
}

void TagChip::OnEnter(wxMouseEvent& rEvent)
{
	if (m_fnHover)
	{
		m_fnHover(m_pTag, true);
	}
	rEvent.Skip();
}

void TagChip::OnLeave(wxMouseEvent& rEvent)
{
	if (m_fnHover)
	{
		m_fnHover(m_pTag, false);
	}
	rEvent.Skip();
}

/* ------------------------------------------------------------------------- */
/* AddTagChip                                                                */
/* ------------------------------------------------------------------------- */

AddTagChip::AddTagChip(
	wxWindow*               pParent,
	DetailTextSubmit        fnOnSubmit,
	DetailAutocompleteBind  fnBindAutocomplete,
	const wxString&         sTooltip)
	: BaseView(pParent)
	, m_fnOnSubmit(std::move(fnOnSubmit))
	, m_fnBindAutocomplete(std::move(fnBindAutocomplete))
	, m_sTooltip(
		sTooltip.IsEmpty()
			? Localization::instance().GetString(STRING_ID::STR_TAG_ADD_TOOLTIP)
			: sTooltip)
	, m_pInput(NULL)
	, m_bEditing(false)
	, m_bLeftDown(false)
	, m_bSuppressKillFocus(false)
{
	SetBackgroundColour(ResolveParentBackground(pParent));
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	SetCursor(wxCursor(wxCURSOR_HAND));
	SetToolTip(m_sTooltip);
	ApplyIdleSize();

	Bind(wxEVT_PAINT, &AddTagChip::OnPaint, this);
	Bind(wxEVT_LEFT_DOWN, &AddTagChip::OnLeftDown, this);
	Bind(wxEVT_LEFT_UP, &AddTagChip::OnClick, this);
}

void AddTagChip::ApplyTheme()
{
	ThemeWidgets::ApplyToDescendants(this, Theme::instance());
	if (NULL != m_pInput)
	{
		const Theme& theme = Theme::instance();
		m_pInput->SetBackgroundColour(theme.Get(ColorRole::ChipFill));
		m_pInput->SetForegroundColour(theme.Get(ColorRole::Text));
	}
	Refresh(false);
}

wxSize AddTagChip::MeasureChipSize(const wxString& sText) const
{
	const wxSize textSize = GetTextExtent(sText);
	return wxSize(
		textSize.x + (2 * UI_INLINE_CHIP_PAD_H_PX),
		textSize.y + (2 * UI_INLINE_CHIP_PAD_V_PX));
}

void AddTagChip::ApplyIdleSize()
{
	SetMinSize(MeasureChipSize(wxT("+")));
	SetSize(GetMinSize());
}

void AddTagChip::UpdateEditSize()
{
	if (NULL == m_pInput)
	{
		return;
	}

	wxString sMeasure = m_pInput->GetValue();
	if (sMeasure.Len() < UI_INLINE_CHIP_MIN_CHARS)
	{
		sMeasure = wxString(UI_INLINE_CHIP_MIN_CHARS, wxT('M'));
	}
	else
	{
		sMeasure += wxString(UI_INLINE_CHIP_GROW_EXTRA_CHARS, wxT('M'));
	}

	const wxSize chipSize = MeasureChipSize(sMeasure);
	SetMinSize(chipSize);
	SetSize(chipSize);
	m_pInput->SetSize(
		UI_INLINE_CHIP_PAD_H_PX,
		UI_INLINE_CHIP_PAD_V_PX,
		chipSize.x - (2 * UI_INLINE_CHIP_PAD_H_PX),
		chipSize.y - (2 * UI_INLINE_CHIP_PAD_V_PX));

	wxWindow* pParent = GetParent();
	if (NULL != pParent)
	{
		pParent->Layout();
		pParent->Refresh(false);
	}
}

void AddTagChip::BeginEdit()
{
	if (m_bEditing)
	{
		return;
	}

	m_bEditing = true;
	m_bSuppressKillFocus = true;
	UnsetToolTip();
	SetCursor(wxCursor(wxCURSOR_IBEAM));

	const Theme& theme = Theme::instance();
	m_pInput = new wxTextCtrl(
		this,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER | wxBORDER_NONE);
	m_pInput->SetBackgroundColour(theme.Get(ColorRole::ChipFill));
	m_pInput->SetForegroundColour(theme.Get(ColorRole::Text));
	m_pInput->Bind(wxEVT_TEXT, &AddTagChip::OnInputText, this);
	m_pInput->Bind(wxEVT_TEXT_ENTER, &AddTagChip::OnInputEnter, this);
	m_pInput->Bind(wxEVT_KEY_DOWN, &AddTagChip::OnInputKeyDown, this);
	m_pInput->Bind(wxEVT_KILL_FOCUS, &AddTagChip::OnInputKillFocus, this);

	if (m_fnBindAutocomplete)
	{
		m_fnBindAutocomplete(m_pInput);
	}

	UpdateEditSize();
	m_pInput->SetFocus();
	m_bSuppressKillFocus = false;
	Refresh(false);
}

void AddTagChip::EndEdit(bool bSubmit)
{
	if (!m_bEditing)
	{
		return;
	}

	wxString sValue;
	if (NULL != m_pInput)
	{
		sValue = m_pInput->GetValue();
		sValue.Trim(true);
		sValue.Trim(false);
	}

	m_bSuppressKillFocus = true;
	if (NULL != m_pInput)
	{
		m_pInput->Destroy();
		m_pInput = NULL;
	}
	m_bSuppressKillFocus = false;
	m_bEditing = false;
	SetCursor(wxCursor(wxCURSOR_HAND));
	SetToolTip(m_sTooltip);
	ApplyIdleSize();

	wxWindow* pParent = GetParent();
	if (NULL != pParent)
	{
		pParent->Layout();
		pParent->Refresh(false);
	}
	Refresh(false);

	if (bSubmit && !sValue.IsEmpty() && m_fnOnSubmit)
	{
		/* Defer: submit often Rebuild()s and destroys this chip. */
		const DetailTextSubmit fnSubmit = m_fnOnSubmit;
		const wxString sCommitted = sValue;
		CallAfter([fnSubmit, sCommitted]() {
			if (fnSubmit)
			{
				fnSubmit(sCommitted);
			}
		});
	}
}

void AddTagChip::OnPaint(wxPaintEvent& /*rEvent*/)
{
	wxAutoBufferedPaintDC dc(this);
	const Theme& theme = Theme::instance();

	const wxColour cBg = ResolveParentBackground(this);
	dc.SetBackground(wxBrush(cBg));
	dc.Clear();

	wxRect r = GetClientRect();
	if (r.width > 2 && r.height > 2)
	{
		r.Deflate(1);
	}

	dc.SetBrush(wxBrush(theme.Get(ColorRole::ChipFill)));
	dc.SetPen(wxPen(theme.Get(ColorRole::ChipBorder), 1));
	dc.DrawRoundedRectangle(r, UI_CHIP_CORNER_RADIUS_PX);

	if (!m_bEditing)
	{
		static const wxString sLabel(wxT("+"));
		dc.SetTextForeground(theme.Get(ColorRole::Text));
		dc.SetBackgroundMode(wxTRANSPARENT);
		dc.DrawLabel(sLabel, GetClientRect(), wxALIGN_CENTER);
	}
}

void AddTagChip::OnLeftDown(wxMouseEvent& /*rEvent*/)
{
	if (!m_bEditing)
	{
		m_bLeftDown = true;
	}
}

void AddTagChip::OnClick(wxMouseEvent& rEvent)
{
	if (m_bEditing)
	{
		return;
	}
	if (!m_bLeftDown)
	{
		return;
	}
	m_bLeftDown = false;

	if (rEvent.GetClickCount() >= 2)
	{
		return;
	}

	BeginEdit();
}

void AddTagChip::OnInputText(wxCommandEvent& /*rEvent*/)
{
	UpdateEditSize();
}

void AddTagChip::OnInputEnter(wxCommandEvent& /*rEvent*/)
{
	EndEdit(true);
}

void AddTagChip::OnInputKeyDown(wxKeyEvent& rEvent)
{
	if (WXK_ESCAPE == rEvent.GetKeyCode())
	{
		EndEdit(false);
	}
	else
	{
		rEvent.Skip();
	}
}

void AddTagChip::OnInputKillFocus(wxFocusEvent& rEvent)
{
	if (!m_bSuppressKillFocus && m_bEditing)
	{
		wxString sValue;
		if (NULL != m_pInput)
		{
			sValue = m_pInput->GetValue();
			sValue.Trim(true);
			sValue.Trim(false);
		}
		EndEdit(!sValue.IsEmpty());
	}
	rEvent.Skip();
}

/* ------------------------------------------------------------------------- */
/* InterrogateChip                                                           */
/* ------------------------------------------------------------------------- */

InterrogateChip::InterrogateChip(
	wxWindow*       pParent,
	DetailAction    fnOnInterrogate,
	const wxString& sTooltip)
	: BaseView(pParent),
	  m_fnOnInterrogate(std::move(fnOnInterrogate)),
	  m_bLeftDown(false)
{
	SetBackgroundColour(ResolveParentBackground(pParent));
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	SetCursor(wxCursor(wxCURSOR_HAND));
	const wxString sTip = sTooltip.IsEmpty()
		? Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_TOOLTIP)
		: sTooltip;
	SetToolTip(sTip);

	const wxString sLabel =
		Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_CHIP_LABEL);
	const int nPadH = 9;
	const int nPadV = 4;
	const wxSize textSize = GetTextExtent(sLabel);
	SetMinSize(wxSize(textSize.x + 2 * nPadH, textSize.y + 2 * nPadV));

	Bind(wxEVT_PAINT, &InterrogateChip::OnPaint, this);
	Bind(wxEVT_LEFT_DOWN, &InterrogateChip::OnLeftDown, this);
	Bind(wxEVT_LEFT_UP, &InterrogateChip::OnClick, this);
}

void InterrogateChip::ApplyTheme()
{
	ThemeWidgets::ApplyToDescendants(this, Theme::instance());
	Refresh(false);
}

void InterrogateChip::OnPaint(wxPaintEvent& /*rEvent*/)
{
	wxAutoBufferedPaintDC dc(this);
	const Theme& theme = Theme::instance();

	const wxColour cBg = ResolveParentBackground(this);
	dc.SetBackground(wxBrush(cBg));
	dc.Clear();

	wxRect r = GetClientRect();
	if (r.width > 2 && r.height > 2)
	{
		r.Deflate(1);
	}

	dc.SetBrush(wxBrush(theme.Get(ColorRole::ChipFill)));
	dc.SetPen(wxPen(theme.Get(ColorRole::ChipBorder), 1));
	dc.DrawRoundedRectangle(r, UI_CHIP_CORNER_RADIUS_PX);

	const wxString sLabel =
		Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_CHIP_LABEL);
	dc.SetTextForeground(theme.Get(ColorRole::Text));
	dc.SetBackgroundMode(wxTRANSPARENT);
	dc.DrawLabel(sLabel, GetClientRect(), wxALIGN_CENTER);
}

void InterrogateChip::OnLeftDown(wxMouseEvent& /*rEvent*/)
{
	m_bLeftDown = true;
}

void InterrogateChip::OnClick(wxMouseEvent& rEvent)
{
	if (!m_bLeftDown)
	{
		return;
	}
	m_bLeftDown = false;

	if (rEvent.GetClickCount() >= 2)
	{
		return;
	}

	if (m_fnOnInterrogate)
	{
		m_fnOnInterrogate();
	}
}

/* ------------------------------------------------------------------------- */
/* AttributeRow                                                              */
/* ------------------------------------------------------------------------- */

AttributeRow::AttributeRow(
	wxWindow*              pParent,
	PAttr                  pAttr,
	DetailNav              fnNavigate,
	DetailTextSubmit       fnOnAddTag,
	DetailAutocompleteBind fnBindAutocomplete)
	: BaseView(pParent)
{
	SetBackgroundColour(ResolveParentBackground(pParent));
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	Bind(wxEVT_PAINT, &AttributeRow::OnPaint, this);

	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);

	if (NULL != pAttr)
	{
		pRow->Add(
			new NavChip(
				this,
				AttributeNameOrEmpty(pAttr),
				ENTITY_TYPE_ATTRIBUTE,
				pAttr,
				fnNavigate),
			0,
			wxALIGN_CENTER_VERTICAL | wxRIGHT,
			8);

		wxWrapSizer* const pValues = new wxWrapSizer(wxHORIZONTAL);
		const std::vector<PTag>& rVals = pAttr->getVals();
		// TODO: what happens when there are more value tags than can fit in the row?
		// TODO: Need a way to clearly differentiate the name vs the values, maybe color?
		for (size_t i = 0; i < rVals.size(); ++i)
		{
			pValues->Add(new TagChip(this, rVals[i], fnNavigate), 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
		}
		if (fnOnAddTag)
		{
			pValues->Add(
				new AddTagChip(
					this,
					fnOnAddTag,
					fnBindAutocomplete,
					Localization::instance().GetString(STRING_ID::STR_TAG_ADD_TOOLTIP)),
				0,
				wxALL,
				2);
		}
		pRow->Add(pValues, 1, wxEXPAND);
		SetSizer(pRow);
	}
	else
	{
		delete pRow;
	}
}

void AttributeRow::ApplyTheme()
{
	ApplyThemeInheritingParentBackground(this);
}

void AttributeRow::OnPaint(wxPaintEvent& /*rEvent*/)
{
	wxAutoBufferedPaintDC dc(this);
	dc.SetBackground(wxBrush(GetBackgroundColour()));
	dc.Clear();
}

/* ------------------------------------------------------------------------- */
/* DetailSection                                                             */
/* ------------------------------------------------------------------------- */

DetailSection::DetailSection(wxWindow* pParent, const wxString& sTitle)
	: BaseView(pParent),
	  m_pTitleLabel(NULL),
	  m_pContentSizer(NULL)
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	m_pTitleLabel = new wxStaticText(this, wxID_ANY, sTitle);
	wxFont headerFont = m_pTitleLabel->GetFont();
	headerFont.MakeBold();
	m_pTitleLabel->SetFont(headerFont);
	pRoot->Add(m_pTitleLabel, 0, wxBOTTOM, UI_LABEL_BOTTOM_MARGIN_PX);
	pRoot->Add(new RainbowDivider(this), 0, wxEXPAND | wxBOTTOM, UI_SECTION_SPACING_PX);

	m_pContentSizer = new wxBoxSizer(wxVERTICAL);
	pRoot->Add(m_pContentSizer, 0, wxEXPAND);

	SetSizer(pRoot);
}

void DetailSection::SetTitle(const wxString& sTitle)
{
	if (NULL != m_pTitleLabel)
	{
		m_pTitleLabel->SetLabel(sTitle);
	}
}

void DetailSection::ApplyTheme()
{
	ApplyThemeInheritingParentBackground(this);
}

/* ------------------------------------------------------------------------- */
/* PropertyRow                                                               */
/* ------------------------------------------------------------------------- */

wxBoxSizer* CreatePropertyRow(wxWindow*       pParent,
                             const wxString& sLabel,
                             const wxString& sValue)
{
	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);

	wxStaticText* const pLabel = new wxStaticText(pParent, wxID_ANY, sLabel);
	wxFont labelFont = pLabel->GetFont();
	labelFont.MakeBold();
	pLabel->SetFont(labelFont);
	pLabel->SetForegroundColour(Theme::instance().Get(ColorRole::Text));

	wxStaticText* const pValue = new wxStaticText(pParent, wxID_ANY, sValue);
	pValue->SetForegroundColour(Theme::instance().Get(ColorRole::Text));

	pRow->Add(pLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_SECTION_SPACING_PX);
	pRow->Add(pValue, 1, wxALIGN_CENTER_VERTICAL | wxEXPAND);
	return pRow;
}

/* ------------------------------------------------------------------------- */
/* EntityTree                                                                */
/* ------------------------------------------------------------------------- */

class EntityTree::ItemData : public wxTreeItemData
{
public:
	ItemData(ENTITY_TYPE_T kind, PGenEntity pObj, bool bNavigable)
		: m_kind(kind),
		  m_pObj(pObj),
		  m_bNavigable(bNavigable)
	{
	}

	ENTITY_TYPE_T Kind() const { return m_kind; }
	PGenEntity    Object() const { return m_pObj; }
	bool          IsNavigable() const { return m_bNavigable; }

private:
	ENTITY_TYPE_T m_kind;
	PGenEntity    m_pObj;
	bool          m_bNavigable;
};

EntityTree::EntityTree(wxWindow* pParent, DetailNav fnNavigate)
	: wxTreeCtrl(pParent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
	             wxTR_DEFAULT_STYLE | wxTR_HIDE_ROOT | wxTR_NO_LINES),
	  m_fnNavigate(std::move(fnNavigate))
{
	SetMinSize(wxSize(ATTR_VISUAL_MIN_WIDTH_PX, ATTR_VISUAL_MIN_HEIGHT_PX));

	Bind(wxEVT_TREE_ITEM_ACTIVATED, &EntityTree::OnItemActivated, this);
}

void EntityTree::ClearTree()
{
	DeleteAllItems();
	AddRoot(wxT("root"));
}

void EntityTree::Load(PEntity pEntity)
{
	ClearTree();
	if (NULL != pEntity)
	{
		AppendEntityNode(GetRootItem(), pEntity);
		ExpandAll();
	}
}

void EntityTree::LoadMany(const std::vector<PEntity>& rEntities)
{
	ClearTree();
	const wxTreeItemId rootId = GetRootItem();
	for (size_t i = 0; i < rEntities.size(); ++i)
	{
		if (NULL != rEntities[i])
		{
			AppendEntityNode(rootId, rEntities[i]);
		}
	}
	ExpandAll();
}

void EntityTree::AppendEntityNode(const wxTreeItemId& parentId, PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return;
	}

	const wxString sEntityLabel = EntityDisplayName(pEntity);
	wxTreeItemId entityId = AppendItem(
		parentId,
		sEntityLabel,
		-1,
		-1,
		new ItemData(ENTITY_TYPE_ENTITY, pEntity, true));

	const std::vector<PTag>& rTags = pEntity->GetTags();
	if (!rTags.empty())
	{
		const wxTreeItemId tagsFolder = AppendItem(
			entityId,
			Localization::instance().GetString(STRING_ID::STR_DETAIL_SECTION_TAGS));
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			AppendItem(
				tagsFolder,
				TagNameOrEmpty(rTags[i]),
				-1,
				-1,
				new ItemData(ENTITY_TYPE_TAG, rTags[i], true));
		}
	}

	const std::vector<PAttr>& rAttrs = pEntity->GetAttributes();
	if (!rAttrs.empty())
	{
		const wxTreeItemId attrsFolder = AppendItem(
			entityId,
			Localization::instance().GetString(STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES));
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			PAttr const pAttr = rAttrs[i];
			wxString sAttrLabel = AttributeNameOrEmpty(pAttr);
			const std::vector<PTag>& rVals = pAttr->getVals();
			if (!rVals.empty())
			{
				sAttrLabel += wxT(": ");
				for (size_t v = 0; v < rVals.size(); ++v)
				{
					if (v > 0)
					{
						sAttrLabel += wxT(", ");
					}
					sAttrLabel += TagNameOrEmpty(rVals[v]);
				}
			}
			AppendItem(
				attrsFolder,
				sAttrLabel,
				-1,
				-1,
				new ItemData(ENTITY_TYPE_ATTRIBUTE, pAttr, true));
		}
	}

	const std::vector<Entity*>& rSubs = pEntity->GetSubEntities();
	if (!rSubs.empty())
	{
		const wxTreeItemId subsFolder = AppendItem(
			entityId,
			Localization::instance().GetString(STRING_ID::STR_DETAIL_SECTION_SUBENTITIES));
		for (size_t i = 0; i < rSubs.size(); ++i)
		{
			AppendEntityNode(subsFolder, rSubs[i]);
		}
	}

	Expand(entityId);
}

void EntityTree::OnItemActivated(wxTreeEvent& rEvent)
{
	ItemData* const pData = dynamic_cast<ItemData*>(GetItemData(rEvent.GetItem()));
	if (NULL == pData || !pData->IsNavigable() || !m_fnNavigate)
	{
		return;
	}
	if (NULL == pData->Object())
	{
		return;
	}
	m_fnNavigate(pData->Kind(), pData->Object());
}

/* ------------------------------------------------------------------------- */
/* Populate helpers                                                          */
/* ------------------------------------------------------------------------- */

void PopulateTagChips(
	wxWindow*              pParent,
	wxSizer*               pSizer,
	const std::vector<PTag>& rTags,
	DetailNav              fnNavigate,
	const wxString&        sEmptyLabel,
	DetailTextSubmit       fnOnAddTag,
	DetailAction           fnOnInterrogate,
	TagHover               fnOnTagHover,
	TagRemove              fnOnTagRemove,
	DetailAutocompleteBind fnBindAutocomplete)
{
	ClearSizerChildren(pSizer);
	if (rTags.empty() && !fnOnAddTag && !fnOnInterrogate)
	{
		wxStaticText* const pEmpty = new wxStaticText(pParent, wxID_ANY, sEmptyLabel);
		pEmpty->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		pSizer->Add(pEmpty, 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
		return;
	}

	wxWrapSizer* const pWrap = new wxWrapSizer(wxHORIZONTAL);
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		pWrap->Add(
			new TagChip(pParent, rTags[i], fnNavigate, fnOnTagHover, fnOnTagRemove),
			0,
			wxALL,
			UI_LABEL_TIGHT_BOTTOM_PX);
	}
	if (fnOnInterrogate)
	{
		pWrap->Add(
			new InterrogateChip(
				pParent,
				fnOnInterrogate,
				Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_TOOLTIP)),
			0,
			wxALL,
			2);
	}
	if (fnOnAddTag)
	{
		pWrap->Add(
			new AddTagChip(
				pParent,
				fnOnAddTag,
				fnBindAutocomplete,
				Localization::instance().GetString(STRING_ID::STR_TAG_ADD_TOOLTIP)),
			0,
			wxALL,
			2);
	}
	pSizer->Add(pWrap, 0, wxEXPAND);
}

void PopulateAttributeRows(
	wxWindow*              pParent,
	wxSizer*               pSizer,
	const std::vector<PAttr>& rAttrs,
	DetailNav              fnNavigate,
	const wxString&        sEmptyLabel,
	DetailTextSubmit       fnOnAddAttr,
	DetailAutocompleteBind fnBindAutocomplete)
{
	ClearSizerChildren(pSizer);
	if (rAttrs.empty() && !fnOnAddAttr)
	{
		wxStaticText* const pEmpty = new wxStaticText(pParent, wxID_ANY, sEmptyLabel);
		pEmpty->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		pSizer->Add(pEmpty, 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
		return;
	}

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		pRoot->Add(new AttributeRow(pParent, rAttrs[i], fnNavigate), 0, wxEXPAND | wxBOTTOM, UI_LABEL_BOTTOM_MARGIN_PX);
	}
	if (fnOnAddAttr)
	{
		wxWrapSizer* const pAddRow = new wxWrapSizer(wxHORIZONTAL);
		pAddRow->Add(
			new AddTagChip(
				pParent,
				fnOnAddAttr,
				fnBindAutocomplete,
				Localization::instance().GetString(STRING_ID::STR_ATTR_ADD_TOOLTIP)),
			0,
			wxALL,
			2);
		pRoot->Add(pAddRow, 0, wxEXPAND);
	}
	pSizer->Add(pRoot, 0, wxEXPAND);
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void PopulateEntitySection(
	wxWindow*              pParent,
	wxSizer*               pSizer,
	const std::vector<PEntity>& rEntities,
	DetailNav              fnNavigate,
	const wxString&        sEmptyLabel,
	DetailTextSubmit       fnOnAddEntity,
	DetailAutocompleteBind fnBindAutocomplete)
{
	ClearSizerChildren(pSizer);
	if (rEntities.empty() && !fnOnAddEntity)
	{
		wxStaticText* const pEmpty = new wxStaticText(pParent, wxID_ANY, sEmptyLabel);
		pEmpty->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		pSizer->Add(pEmpty, 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
		return;
	}

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	if (!rEntities.empty())
	{
		EntityTree* const pTree = new EntityTree(pParent, fnNavigate);
		pTree->LoadMany(rEntities);
		pRoot->Add(pTree, 1, wxEXPAND);
	}
	if (fnOnAddEntity)
	{
		wxWrapSizer* const pAddRow = new wxWrapSizer(wxHORIZONTAL);
		pAddRow->Add(
			new AddTagChip(
				pParent,
				fnOnAddEntity,
				fnBindAutocomplete,
				Localization::instance().GetString(STRING_ID::STR_ENTITY_ADD_TOOLTIP)),
			0,
			wxALL,
			2);
		pRoot->Add(pAddRow, 0, wxEXPAND);
	}
	pSizer->Add(pRoot, rEntities.empty() ? 0 : 1, wxEXPAND);
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

wxString DependencyLabel(const DependencyMapper::Dependency& rDep)
{
	switch (rDep.kind)
	{
	case ENTITY_TYPE_TAG:
		return TagNameOrEmpty(rDep.pTag);
	case ENTITY_TYPE_ATTRIBUTE:
		return AttributeNameOrEmpty(rDep.pAttr);
	case ENTITY_TYPE_ENTITY:
		if (NULL != rDep.pEntity)
		{
			return EntityDisplayName(rDep.pEntity);
		}
		break;
	case ENTITY_TYPE_FILE:
		if (NULL != rDep.pFile)
		{
			return wxString::FromUTF8(rDep.pFile->GetBaseName().c_str());
		}
		break;
	}
	return wxString();
}

void PopulateUsageChips(wxWindow*      pParent,
                        wxSizer*       pSizer,
                        const DependencyMapper::DependencyReport& rReport,
                        DetailNav      fnNavigate,
                        const wxString& sEmptyLabel)
{
	ClearSizerChildren(pSizer);
	if (rReport.Empty())
	{
		wxStaticText* const pEmpty = new wxStaticText(pParent, wxID_ANY, sEmptyLabel);
		pEmpty->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
		pSizer->Add(pEmpty, 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);
		return;
	}

	wxWrapSizer* const pWrap = new wxWrapSizer(wxHORIZONTAL);
	for (size_t i = 0; i < rReport.dependents.size(); ++i)
	{
		const DependencyMapper::Dependency& rDep = rReport.dependents[i];
		PGenEntity pObj = NULL;
		switch (rDep.kind)
		{
		case ENTITY_TYPE_TAG:       pObj = rDep.pTag;    break;
		case ENTITY_TYPE_ATTRIBUTE: pObj = rDep.pAttr;   break;
		case ENTITY_TYPE_ENTITY:    pObj = rDep.pEntity; break;
		case ENTITY_TYPE_FILE:      pObj = rDep.pFile;   break;
		}
		if (NULL == pObj)
		{
			continue;
		}
		pWrap->Add(
			new NavChip(pParent, DependencyLabel(rDep), rDep.kind, pObj, fnNavigate),
			0,
			wxALL,
			2);
	}
	pSizer->Add(pWrap, 0, wxEXPAND);
}

} /* namespace DetailWidgets */
