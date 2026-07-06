#include "ThemedDialog.h"

#include "Theme.h"
#include "ThemeWidgets.h"

ThemedDialog::ThemedDialog()
	: wxDialog(),
	  m_themeListenerId(0)
{
	InstallThemeHook();
}

ThemedDialog::ThemedDialog(wxWindow*       pParent,
                           wxWindowID      id,
                           const wxString& title,
                           const wxPoint&  pos,
                           const wxSize&   size,
                           long            style,
                           const wxString& name)
	: wxDialog(pParent, id, title, pos, size, style, name),
	  m_themeListenerId(0)
{
	InstallThemeHook();
}

ThemedDialog::~ThemedDialog()
{
	if (0 != m_themeListenerId)
	{
		Theme::instance().RemoveThemeChangedListener(m_themeListenerId);
		m_themeListenerId = 0;
	}
}

void ThemedDialog::InstallThemeHook()
{
	Bind(wxEVT_SHOW, &ThemedDialog::OnThemedShow, this);
	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { ApplyTheme(); });
}

void ThemedDialog::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::WindowBg));
	SetForegroundColour(theme.Get(ColorRole::Text));
	ThemeWidgets::ApplyToDescendants(this, theme);
	ThemeWidgets::ApplyCheckListBoxesInTree(this, theme);
	Refresh(false);
}

void ThemedDialog::OnThemedShow(wxShowEvent& rEvent)
{
	if (rEvent.IsShown())
	{
		ApplyTheme();
	}
	rEvent.Skip();
}
