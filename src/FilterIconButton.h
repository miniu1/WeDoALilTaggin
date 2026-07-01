#ifndef FILTER_ICON_BUTTON_H
#define FILTER_ICON_BUTTON_H

#include <wx/wx.h>
#include <wx/dcbuffer.h>

#include <algorithm>

#include "Theme.h"
#include "UiLayout.h"

/* ========================================================================= */
/* ============================ FilterIconButton =========================== */
/* ========================================================================= */
/* Owner-drawn funnel ("filter") icon used in the FilesPanel toolbar. Emits a
   wxEVT_BUTTON when clicked so callers can wire it like a normal button. The
   class is small and fully inline, so it lives entirely in this header. */
class FilterIconButton : public wxControl
{
public:
	FilterIconButton(wxWindow* pParent, wxWindowID nId)
		: wxControl(pParent, nId, wxDefaultPosition, wxSize(UI_TOOLBAR_ICON_SIZE_PX, UI_TOOLBAR_ICON_SIZE_PX), wxBORDER_NONE),
		  m_bHovered(false), m_bPressed(false)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		SetMinSize(wxSize(UI_TOOLBAR_ICON_SIZE_PX, UI_TOOLBAR_ICON_SIZE_PX));
		SetCursor(wxCursor(wxCURSOR_HAND));

		Bind(wxEVT_PAINT,        &FilterIconButton::OnPaint,    this);
		Bind(wxEVT_LEFT_DOWN,    &FilterIconButton::OnLeftDown, this);
		Bind(wxEVT_LEFT_UP,      &FilterIconButton::OnLeftUp,   this);
		Bind(wxEVT_ENTER_WINDOW, &FilterIconButton::OnEnter,    this);
		Bind(wxEVT_LEAVE_WINDOW, &FilterIconButton::OnLeave,    this);
	}

private:
	void OnPaint(wxPaintEvent& /*rEvent*/)
	{
		// TODO: load an icon file instead for filter symbol
		wxAutoBufferedPaintDC dc(this);
		dc.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
		dc.Clear();

		const wxSize sz = GetClientSize();

		/* Hover / pressed background pill so the user gets feedback when
		   interacting with the icon. */
		if (m_bHovered || m_bPressed)
		{
			const Theme& theme = Theme::instance();
			const wxColour cHi = m_bPressed
				? theme.Get(ColorRole::Pressed)
				: theme.Get(ColorRole::Hover);
			dc.SetBrush(wxBrush(cHi));
			dc.SetPen(*wxTRANSPARENT_PEN);
			dc.DrawRoundedRectangle(0, 0, sz.GetWidth(), sz.GetHeight(), UI_TOOLBAR_BTN_CORNER_RADIUS_PX);
		}

		/* Funnel: trapezoid on top narrowing to a stem at the bottom. All
		   coords are derived from the client size so the icon scales if the
		   button is given a different size. */
		const int nPad      = UI_PANEL_MARGIN_PX;
		const int nStemHalf = std::max(2, (sz.GetWidth() - 2 * nPad) / 8);
		const int nTop      = nPad;
		const int nBot      = sz.GetHeight() - nPad;
		const int nMid      = sz.GetHeight() / 2;
		const int nLeft     = nPad;
		const int nRight    = sz.GetWidth() - nPad;
		const int nStemL    = sz.GetWidth() / 2 - nStemHalf;
		const int nStemR    = sz.GetWidth() / 2 + nStemHalf;

		wxPoint pts[6];
		pts[0] = wxPoint(nLeft,  nTop);
		pts[1] = wxPoint(nRight, nTop);
		pts[2] = wxPoint(nStemR, nMid);
		pts[3] = wxPoint(nStemR, nBot);
		pts[4] = wxPoint(nStemL, nBot);
		pts[5] = wxPoint(nStemL, nMid);

		const Theme& theme = Theme::instance();
		dc.SetPen(wxPen(theme.Get(ColorRole::IconStroke), 1));
		dc.SetBrush(wxBrush(theme.Get(ColorRole::IconFill)));
		dc.DrawPolygon(6, pts);
	}

	void OnLeftDown(wxMouseEvent& /*rEvent*/)
	{
		m_bPressed = true;
		CaptureMouse();
		Refresh();
	}

	void OnLeftUp(wxMouseEvent& rEvent)
	{
		const bool bWasPressed = m_bPressed;
		m_bPressed = false;
		if (HasCapture())
		{
			ReleaseMouse();
		}
		Refresh();
		/* Only treat this as a click when the press completed inside the
		   button (matches native button semantics). */
		const wxRect rcClient(GetClientSize());
		if (bWasPressed && rcClient.Contains(rEvent.GetPosition()))
		{
			wxCommandEvent click(wxEVT_BUTTON, GetId());
			click.SetEventObject(this);
			GetEventHandler()->ProcessEvent(click);
		}
	}

	void OnEnter(wxMouseEvent& /*rEvent*/) { m_bHovered = true;  Refresh(); }
	void OnLeave(wxMouseEvent& /*rEvent*/) { m_bHovered = false; Refresh(); }

	bool m_bHovered;
	bool m_bPressed;
};

#endif
