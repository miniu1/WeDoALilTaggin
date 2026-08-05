#ifndef VIEW_NAV_LINK_H
#define VIEW_NAV_LINK_H

#include <functional>

#include <wx/colour.h>
#include <wx/font.h>
#include <wx/string.h>

#include "Localization.h"
#include "ViewManager.h"

class wxButton;
class wxWindow;

/* ========================================================================= */
/* ================================ NavLink ================================ */
/* ========================================================================= */
/* Data pairing a navigable AppView with the localized label used for its
   sidebar control. */
/* ========================================================================= */
struct NavLink
{
	AppView   m_eAppView;
	STRING_ID m_eStringId;
};

/* ========================================================================= */
/* ============================== ViewNavLink ============================== */
/* ========================================================================= */
/* Button helper for one sidebar navigation entry. Owns the wxButton child
   via the parent window; SideBarView owns ViewNavLink instances by pointer
   so click lambdas can safely capture this. */
/* ========================================================================= */
class ViewNavLink
{
public:
	using OnClickCb = std::function<void(const ViewNavLink& /*rLink*/)>;

	ViewNavLink(wxWindow* pParent, const NavLink& rNavLink);
	~ViewNavLink();

	ViewNavLink(const ViewNavLink&)            = delete;
	ViewNavLink& operator=(const ViewNavLink&) = delete;
	ViewNavLink(ViewNavLink&&)                 = delete;
	ViewNavLink& operator=(ViewNavLink&&)      = delete;

	AppView   GetAppView() const { return m_NavLink.m_eAppView; }
	STRING_ID GetStringId() const { return m_NavLink.m_eStringId; }
	wxButton* GetButton() const { return m_pNavButton; }

	void SetOnClickCb(OnClickCb fn);
	void UpdateButtonLabel(const wxString& sLabel);
	void UpdateButtonTheme(const wxColour& Color);
	void ApplyNavLabelFont();

	/* Default GUI font scaled by UI_SIDEBAR_NAV_FONT_SCALE_NUM/DEN. */
	static wxFont MakeNavLabelFont();

private:
	NavLink   m_NavLink;
	wxButton* m_pNavButton;
	OnClickCb m_fnOnClick;
};

#endif
