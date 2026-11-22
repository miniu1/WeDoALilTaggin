#include "EntityDetailsViewController.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "AttributeQuickInput.h"
#include "Detail/DetailWidgets.h"
#include "DomainObjectBuilders.h"
#include "Entity.h"
#include "EntityDetailsView.h"
#include "QuickInputHelper.h"
#include "Tag.h"
#include "TagAutocompleteCompleter.h"
#include "logging/Logging.h"

EntityDetailsViewController::EntityDetailsViewController(
	EntityDetailsView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void EntityDetailsViewController::Init()
{
	Base::Init();
	EntityDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetEntity(pView->GetEntity());
}

void EntityDetailsViewController::HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	DetailWidgets::DetailNav fnNav = DetailWidgets::StandardDetailNavigation();
	if (fnNav)
	{
		fnNav(kind, pObj);
	}
}

void EntityDetailsViewController::HandleQuickAddTag(const wxString& sTagValue)
{
	EntityDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PEntity pEntity = pView->GetEntity();
	if (NULL == pEntity)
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

	if (!Models()->Tags().AddTagToEntity(pEntity, sTrimmed.ToStdString()))
	{
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
	}
	else
	{
		pView->Rebuild();
	}
}

void EntityDetailsViewController::HandleQuickAddAttribute(const wxString& sAttrInput)
{
	EntityDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PEntity pEntity = pView->GetEntity();
	if (NULL == pEntity)
	{
		return;
	}

	wxString sTrimmed = sAttrInput;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	AttributeQuickInput parsed;
	const bool bParsed = AttributeQuickInputParse::Parse(
		sTrimmed.ToStdString(),
		parsed);

	PAttr pAttr = NULL;
	if (bParsed)
	{
		pAttr = QuickInputHelper::ResolveAttributeByQuickInput(Models(), parsed);
		if (NULL == pAttr && AttributeQuickInputParse::IsComplete(parsed))
		{
			pAttr = MakeAttribute(parsed.sName, parsed.values);
		}
	}

	if (NULL == pAttr)
	{
		LOGWARN(
			"Attribute quick add needs name:value (got '%s')",
			sTrimmed.ToStdString().c_str());
	}
	else if (!Models()->Tags().AddAttributeToEntity(pEntity, pAttr))
	{
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
	}
	else
	{
		pView->Rebuild();
	}
}

void EntityDetailsViewController::HandleQuickAddEntity(const wxString& sEntityName)
{
	EntityDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PEntity pParent = pView->GetEntity();
	if (NULL == pParent)
	{
		return;
	}

	wxString sTrimmed = sEntityName;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	PEntity pCreated = CreateEntity(
		sTrimmed,
		std::vector<wxString>(),
		std::vector<PAttr>());
	if (NULL == pCreated)
	{
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
	}
	else if (!Models()->Tags().AddSubEntity(pParent, pCreated))
	{
		DestroyEntityTree(pCreated);
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
	}
	else
	{
		pView->Rebuild();
	}
}

void EntityDetailsViewController::BindTagAutocomplete(wxTextCtrl* pInput)
{
	if (NULL != pInput && NULL != Models())
	{
		::BindTagAutocomplete(pInput, &Models()->Tags());
	}
}
