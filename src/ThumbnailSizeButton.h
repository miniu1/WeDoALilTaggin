#ifndef THUMBNAIL_SIZE_BUTTON_H
#define THUMBNAIL_SIZE_BUTTON_H

#include <wx/wx.h>
#include <wx/dcbuffer.h>

#include <algorithm>

#include "Theme.h"
#include "UiIds.h"
#include "UiLayout.h"

/* ========================================================================= */
/* =========================== ThumbnailSizeButton ========================= */
/* ========================================================================= */
/* Owner-drawn icon used in the FilesPanel size-selector row. Each button
   represents one thumbnail size by drawing a grid of squares whose density
   maps to the tile size: a dense 3x3 grid means "small tiles", a 2x2 grid
   means "medium", and a single square means "large". Emits a wxEVT_BUTTON
   when clicked so callers can wire it like a normal button. The currently
   chosen size is marked active so it stays visually highlighted. The class
   is small and fully inline, so it lives entirely in this header. */
class ThumbnailSizeButton : public wxControl
{
public:
	/* nGridCount is the number of squares per side that the icon draws
	   (3 = small tiles, 2 = medium, 1 = large). */
	ThumbnailSizeButton(wxWindow* pParent, wxWindowID nId, int nGridCount,
		const wxString& sTooltip)
		: wxControl(pParent, nId, wxDefaultPosition, wxSize(UI_TOOLBAR_ICON_SIZE_PX, UI_TOOLBAR_ICON_SIZE_PX), wxBORDER_NONE),
		  m_nGridCount(std::max(1, nGridCount)),
		  m_bHovered(false), m_bPressed(false), m_bActive(false)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		SetMinSize(wxSize(UI_TOOLBAR_ICON_SIZE_PX, UI_TOOLBAR_ICON_SIZE_PX));
		SetCursor(wxCursor(wxCURSOR_HAND));
		SetToolTip(sTooltip);

		Bind(wxEVT_PAINT,        &ThumbnailSizeButton::OnPaint,    this);
		Bind(wxEVT_LEFT_DOWN,    &ThumbnailSizeButton::OnLeftDown, this);
		Bind(wxEVT_LEFT_UP,      &ThumbnailSizeButton::OnLeftUp,   this);
		Bind(wxEVT_ENTER_WINDOW, &ThumbnailSizeButton::OnEnter,    this);
		Bind(wxEVT_LEAVE_WINDOW, &ThumbnailSizeButton::OnLeave,    this);
	}

	/* Marks this button as the chosen size (drawn highlighted). */
	void SetActive(bool bActive)
	{
		if (m_bActive != bActive)
		{
			m_bActive = bActive;
			Refresh();
		}
	}

	bool IsActive() const { return m_bActive; }

private:
	void OnPaint(wxPaintEvent& /*rEvent*/)
	{
		wxAutoBufferedPaintDC dc(this);
		dc.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
		dc.Clear();

		const wxSize sz = GetClientSize();
		const Theme& theme = Theme::instance();

		/* Background pill: always shown when active so the current choice
		   reads as "selected"; otherwise only on hover / press for feedback. */
		if (m_bActive || m_bHovered || m_bPressed)
		{
			wxColour cHi;
			if (m_bPressed)
			{
				cHi = theme.Get(ColorRole::Pressed);
			}
			else if (m_bActive)
			{
				cHi = theme.Get(ColorRole::Highlight);
			}
			else
			{
				cHi = theme.Get(ColorRole::Hover);
			}
			dc.SetBrush(wxBrush(cHi));
			dc.SetPen(*wxTRANSPARENT_PEN);
			dc.DrawRoundedRectangle(0, 0, sz.GetWidth(), sz.GetHeight(), UI_TOOLBAR_BTN_CORNER_RADIUS_PX);
		}

		/* Grid of squares. The available drawing area is the client rect
		   minus padding; squares are evenly spaced with a 1px-ish gap so the
		   density difference between the three buttons stays legible. */
		const int nPad = FILES_PANEL_THUMB_CELL_MARGIN_PX;
		const int nAreaW = std::max(1, sz.GetWidth()  - 2 * nPad);
		const int nAreaH = std::max(1, sz.GetHeight() - 2 * nPad);
		const int nGap = (m_nGridCount > 1) ? UI_LABEL_TIGHT_BOTTOM_PX : 0;
		const int nCellW = std::max(1, (nAreaW - (m_nGridCount - 1) * nGap) / m_nGridCount);
		const int nCellH = std::max(1, (nAreaH - (m_nGridCount - 1) * nGap) / m_nGridCount);

		/* Centre the drawn grid within the padded area in case integer
		   division left a remainder. */
		const int nUsedW = m_nGridCount * nCellW + (m_nGridCount - 1) * nGap;
		const int nUsedH = m_nGridCount * nCellH + (m_nGridCount - 1) * nGap;
		const int nOriginX = nPad + (nAreaW - nUsedW) / 2;
		const int nOriginY = nPad + (nAreaH - nUsedH) / 2;

		dc.SetPen(wxPen(theme.Get(ColorRole::IconStroke), 1));
		dc.SetBrush(wxBrush(theme.Get(ColorRole::IconFill)));
		for (int row = 0; row < m_nGridCount; ++row)
		{
			for (int col = 0; col < m_nGridCount; ++col)
			{
				const int x = nOriginX + col * (nCellW + nGap);
				const int y = nOriginY + row * (nCellH + nGap);
				dc.DrawRectangle(x, y, nCellW, nCellH);
			}
		}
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

	int  m_nGridCount;
	bool m_bHovered;
	bool m_bPressed;
	bool m_bActive;
};

#endif
