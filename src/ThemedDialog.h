#ifndef THEMED_DIALOG_H
#define THEMED_DIALOG_H

#include <wx/dialog.h>

/* ========================================================================= */
/* ============================== ThemedDialog ============================= */
/* ========================================================================= */
/* wxDialog base that applies the active Theme palette when the dialog is
   shown. Inherit from this (or BaseForm, which derives from it) instead of
   wxDialog so modal windows respect light/dark mode. */

class ThemedDialog : public wxDialog
{
public:
	ThemedDialog();

	ThemedDialog(wxWindow*       pParent,
	             wxWindowID      id,
	             const wxString& title,
	             const wxPoint&  pos   = wxDefaultPosition,
	             const wxSize&   size  = wxDefaultSize,
	             long            style = wxDEFAULT_DIALOG_STYLE,
	             const wxString& name  = wxDialogNameStr);

protected:
	void InstallThemeHook();

private:
	void OnThemedShow(wxShowEvent& rEvent);
};

#endif
