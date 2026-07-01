#ifndef BASE_FORM_H
#define BASE_FORM_H

#include <wx/wx.h>

#include "Localization.h"
#include "ThemedDialog.h"

class FormController;
class ILocalizationModel;
class IModelProvider;

/* ========================================================================= */
/* ================================ BaseForm =============================== */
/* ========================================================================= */
/* Common base for modal wxDialog forms. Owns a FormController from
   construction onward so forms access catalog and localization data through
   Models() instead of singletons. The opening view controller passes its
   IModelProvider* at construction time. */
/* ========================================================================= */
class BaseForm : public ThemedDialog
{
public:
	BaseForm();

	BaseForm(wxWindow*       pParent,
	         IModelProvider* pModels,
	         wxWindowID      id,
	         const wxString& title,
	         const wxPoint&  pos   = wxDefaultPosition,
	         const wxSize&   size  = wxDefaultSize,
	         long            style = wxDEFAULT_DIALOG_STYLE,
	         const wxString& name  = wxDialogNameStr);

	virtual ~BaseForm();

	void SetController(FormController* pController);

	FormController* Controller() const { return m_pController; }

	/* For dialog titles passed into the BaseForm initializer before Loc()
	   is available on the partially constructed object. */
	static wxString LocalizedString(IModelProvider* pModels, STRING_ID kStringId);

protected:
	IModelProvider* Models() const;

	ILocalizationModel& Loc() const;

	FormController* m_pController;
};

#endif
