#include "AttributeDetailsViewController.h"

#include <wx/wx.h>

#include "Attribute.h"
#include "AttributeDetailsView.h"
#include "Detail/DetailWidgets.h"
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

void AttributeDetailsViewController::HandleAddTagValue()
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

	const wxString sTagValue = wxGetTextFromUser(
		Tr(STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT),
		Tr(STRING_ID::STR_TAG_ADD_TOOLTIP),
		wxEmptyString,
		pView);
	if (sTagValue.IsEmpty())
	{
		return;
	}

	if (!Models()->Tags().AddValueToAttribute(pAttr, sTagValue.ToStdString()))
	{
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
		return;
	}

	pView->Rebuild();
}
