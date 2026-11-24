#ifndef TOGGLE_CHIP_BUTTON_H
#define TOGGLE_CHIP_BUTTON_H

#include <wx/wx.h>
#include <wx/dcbuffer.h>

#include <algorithm>

#include "Theme.h"
#include "UiLayout.h"

/* ========================================================================= */
/* ============================ ToggleChipButton =========================== */
/* ========================================================================= */
/* Owner-drawn rounded "chip" with a text label and an optional small icon to
   its left. Active chips are drawn filled with the highlight colour. Emits a
   wxEVT_BUTTON on click; it does not flip its own state - the owner decides
   (via its controller) and calls SetActive. Fully inline, like the other
   FilesPanel toolbar widgets. */
class ToggleChipButton : public wxControl
{
public:
	ToggleChipButton(wxWindow* pParent, wxWindowID nId)
		: wxControl(pParent, nId, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE),
		  m_bHovered(false), m_bPressed(false), m_bActive(false)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		SetCursor(wxCursor(wxCURSOR_HAND));

		Bind(wxEVT_PAINT,        &ToggleChipButton::OnPaint,    this);
		Bind(wxEVT_LEFT_DOWN,    &ToggleChipButton::OnLeftDown, this);
		Bind(wxEVT_LEFT_UP,      &ToggleChipButton::OnLeftUp,   this);
		Bind(wxEVT_ENTER_WINDOW, &ToggleChipButton::OnEnter,    this);
		Bind(wxEVT_LEAVE_WINDOW, &ToggleChipButton::OnLeave,    this);
	}

	void SetChipLabel(const wxString& sLabel)
	{
		m_sLabel = sLabel;
		RefreshBestSize();
	}

	/* Optional icon drawn left of the label; pass wxNullBitmap to clear. */
	void SetChipIcon(const wxBitmap& rIcon)
	{
		m_icon = rIcon;
		RefreshBestSize();
	}

	void SetActive(bool bActive)
	{
		if (m_bActive != bActive)
		{
			m_bActive = bActive;
			Refresh();
		}
	}

	bool IsActive() const { return m_bActive; }

protected:
	wxSize DoGetBestSize() const override
	{
		wxClientDC dc(const_cast<ToggleChipButton*>(this));
		dc.SetFont(GetFont());
		const wxSize Text = dc.GetTextExtent(m_sLabel.empty() ? wxString(wxT(" ")) : m_sLabel);

		int nW = Text.x + 2 * UI_TOGGLE_CHIP_PAD_X_PX;
		int nH = Text.y;
		if (m_icon.IsOk())
		{
			nW += m_icon.GetWidth() + UI_TOGGLE_CHIP_ICON_GAP_PX;
			nH = std::max(nH, m_icon.GetHeight());
		}
		return wxSize(nW, nH + 2 * UI_TOGGLE_CHIP_PAD_Y_PX);
	}

private:
	void RefreshBestSize()
	{
		InvalidateBestSize();
		SetMinSize(GetBestSize());
		Refresh();
	}

	void OnPaint(wxPaintEvent& /*rEvent*/)
	{
		wxAutoBufferedPaintDC dc(this);
		dc.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
		dc.Clear();

		const wxSize sz = GetClientSize();
		const Theme& theme = Theme::instance();

		wxColour cFill = theme.Get(ColorRole::ChipFill);
		if (m_bPressed)
		{
			cFill = theme.Get(ColorRole::Pressed);
		}
		else if (m_bActive)
		{
			cFill = theme.Get(ColorRole::Highlight);
		}
		else if (m_bHovered)
		{
			cFill = theme.Get(ColorRole::Hover);
		}
		dc.SetBrush(wxBrush(cFill));
		dc.SetPen(wxPen(theme.Get(ColorRole::ChipBorder)));
		const int nRadius = std::min(UI_CHIP_CORNER_RADIUS_PX, sz.GetHeight() / 2);
		dc.DrawRoundedRectangle(0, 0, sz.GetWidth(), sz.GetHeight(), nRadius);

		int nX = UI_TOGGLE_CHIP_PAD_X_PX;
		if (m_icon.IsOk())
		{
			dc.DrawBitmap(m_icon, nX, (sz.GetHeight() - m_icon.GetHeight()) / 2, true);
			nX += m_icon.GetWidth() + UI_TOGGLE_CHIP_ICON_GAP_PX;
		}

		dc.SetFont(GetFont());
		dc.SetTextForeground(m_bActive
			? theme.Get(ColorRole::ButtonHoverText)
			: theme.Get(ColorRole::Text));
		const wxSize Text = dc.GetTextExtent(m_sLabel);
		dc.DrawText(m_sLabel, nX, (sz.GetHeight() - Text.y) / 2);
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

	wxString m_sLabel;
	wxBitmap m_icon;
	bool     m_bHovered;
	bool     m_bPressed;
	bool     m_bActive;
};

#endif
