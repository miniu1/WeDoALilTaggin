#include "ViewNavLink.h"

#include "UiLayout.h"

#include <wx/button.h>
#include <wx/settings.h>

ViewNavLink::ViewNavLink(wxWindow* pParent, const NavLink& rNavLink)
	: m_NavLink(rNavLink),
	  m_pNavButton(NULL),
	  m_fnOnClick()
{
	m_pNavButton = new wxButton(pParent, wxID_ANY, wxEmptyString);
	ApplyNavLabelFont();
	m_pNavButton->Bind(
		wxEVT_BUTTON,
		[this](wxCommandEvent& /*rEvent*/) {
			if (m_fnOnClick)
			{
				m_fnOnClick(*this);
			}
		});
}

ViewNavLink::~ViewNavLink()
{
	/* wx parent owns the button. */
	m_pNavButton = NULL;
}

void ViewNavLink::SetOnClickCb(OnClickCb fn)
{
	m_fnOnClick = std::move(fn);
}

void ViewNavLink::UpdateButtonLabel(const wxString& sLabel)
{
	if (NULL != m_pNavButton)
	{
		m_pNavButton->SetLabel(sLabel);
	}
}

void ViewNavLink::UpdateButtonTheme(const wxColour& Color)
{
	if (NULL == m_pNavButton)
	{
	}
	else
	{
		m_pNavButton->SetBackgroundColour(Color);
		m_pNavButton->Refresh(false);
	}
}

wxFont ViewNavLink::MakeNavLabelFont()
{
	wxFont Font = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
	const int nScaledPointSize =
		(Font.GetPointSize() * UI_SIDEBAR_NAV_FONT_SCALE_NUM)
		/ UI_SIDEBAR_NAV_FONT_SCALE_DEN;
	Font.SetPointSize(nScaledPointSize);
	return Font;
}

void ViewNavLink::ApplyNavLabelFont()
{
	if (NULL == m_pNavButton)
	{
		return;
	}

	m_pNavButton->SetFont(MakeNavLabelFont());
}
