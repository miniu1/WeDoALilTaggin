#include "AttributeDetailsViewController.h"

#include <wx/wx.h>

#include "Attribute.h"
#include "AttributeDetailsView.h"
#include "Detail/DetailWidgets.h"
#include "TagAutocompleteCompleter.h"
#include "logging/Logging.h"

AttributeDetailsViewController::AttributeDetailsViewController(
	AttributeDetailsView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void AttributeDetailsViewController::Init()
{
	Base::Init();
	AttributeDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetAttribute(pView->GetAttribute());
}

void AttributeDetailsViewController::HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	DetailWidgets::DetailNav fnNav = DetailWidgets::StandardDetailNavigation();
	if (fnNav)
	{
		fnNav(kind, pObj);
	}
}

void AttributeDetailsViewController::HandleQuickAddTagValue(const wxString& sTagValue)
{
	AttributeDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PAttr pAttr = pView->GetAttribute();
	if (NULL == pAttr)
	{
		return;
	}

	wxString sTrimmed = sTagValue;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	if (!Models()->Tags().AddValueToAttribute(pAttr, sTrimmed.ToStdString()))
	{
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
	}
	else
	{
		pView->Rebuild();
	}
}

void AttributeDetailsViewController::BindTagAutocomplete(wxTextCtrl* pInput)
{
	if (NULL != pInput && NULL != Models())
	{
		::BindTagAutocomplete(pInput, &Models()->Tags());
	}
}
