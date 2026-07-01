#include "ThemedDialog.h"

#include "Theme.h"

ThemedDialog::ThemedDialog()
	: wxDialog()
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
	: wxDialog(pParent, id, title, pos, size, style, name)
{
	InstallThemeHook();
}

void ThemedDialog::InstallThemeHook()
{
	Bind(wxEVT_SHOW, &ThemedDialog::OnThemedShow, this);
}

void ThemedDialog::OnThemedShow(wxShowEvent& rEvent)
{
	if (rEvent.IsShown())
	{
		Theme::instance().Apply(this);
	}
	rEvent.Skip();
}
