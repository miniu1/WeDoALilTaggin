#include "BaseForm.h"

#include "FormController.h"
#include "Models/ILocalizationModel.h"
#include "Models/LocalizationModel.h"

BaseForm::BaseForm()
	: ThemedDialog(),
	  m_pController(new FormController(this))
{
}

BaseForm::BaseForm(wxWindow*       pParent,
                   IModelProvider* pModels,
                   wxWindowID      id,
                   const wxString& title,
                   const wxPoint&  pos,
                   const wxSize&   size,
                   long            style,
                   const wxString& name)
	: ThemedDialog(pParent, id, title, pos, size, style, name),
	  m_pController(new FormController(this, pModels))
{
}

BaseForm::~BaseForm()
{
	delete m_pController;
	m_pController = NULL;
}

void BaseForm::SetController(FormController* pController)
{
	if (m_pController == pController)
	{
		return;
	}
	delete m_pController;
	m_pController = pController;
}

IModelProvider* BaseForm::Models() const
{
	return (NULL != m_pController) ? m_pController->GetModels() : NULL;
}

wxString BaseForm::LocalizedString(IModelProvider* pModels, STRING_ID kStringId)
{
	if (NULL != pModels)
	{
		return pModels->Localization().GetString(kStringId);
	}
	return LocalizationModel::Default().GetString(kStringId);
}

ILocalizationModel& BaseForm::Loc() const
{
	if (NULL != Models())
	{
		return Models()->Localization();
	}
	return LocalizationModel::Default();
}
