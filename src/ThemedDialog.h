#ifndef THEMED_DIALOG_H
#define THEMED_DIALOG_H

#include <wx/dialog.h>

#include "Theme.h"

/* ========================================================================= */
/* ============================== ThemedDialog ============================= */
/* ========================================================================= */
/* wxDialog base that applies the active Theme palette when the dialog is
   shown and whenever the theme changes. Inherit from this (or BaseForm,
   which derives from it) instead of wxDialog so modal windows respect
   light/dark mode. */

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

	virtual ~ThemedDialog();

protected:
	void InstallThemeHook();

	/* Override for dialog-specific theming. The default themes the dialog
	   chrome and descendants; dialogs with wxCheckListBox special state
	   (e.g. DeepDanbooruTrainDialog) should override and call the base. */
	virtual void ApplyTheme();

private:
	void OnThemedShow(wxShowEvent& rEvent);

	ThemeListenerId m_themeListenerId;
};

#endif
