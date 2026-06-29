#ifndef FORM_CONTROLLER_H
#define FORM_CONTROLLER_H

#include "../Models/IModelProvider.h"

class BaseForm;

/* ========================================================================= */
/* ============================= FormController ============================ */
/* ========================================================================= */
/* The "C" in MVC for wxDialog-based forms. Mirrors ViewController: the form
   owns its controller, which holds a non-owning IModelProvider* injected by
   whichever view controller opens the dialog. Forms reach catalog data through
   Models() on BaseForm, not TagManager directly. */
/* ========================================================================= */
class FormController
{
public:
	explicit FormController(BaseForm* pForm, IModelProvider* pModels = nullptr)
		: m_pForm(pForm),
		  m_pModels(pModels)
	{
	}

	virtual ~FormController() {}

	FormController(const FormController&)            = delete;
	FormController& operator=(const FormController&) = delete;

	BaseForm* GetForm() const { return m_pForm; }

	IModelProvider* GetModels() const { return m_pModels; }

private:
	BaseForm*       m_pForm;    /* non-owning; the form owns this controller */
	IModelProvider* m_pModels;  /* non-owning; owned by TagginFrame         */
};

#endif
