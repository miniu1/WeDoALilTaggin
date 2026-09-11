#include "EntityDetailsViewController.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "Detail/DetailWidgets.h"
#include "Entity.h"
#include "EntityDetailsView.h"
#include "FileEntitiesPanelController.h"
#include "Tag.h"
#include "DomainObjectBuilders.h"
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

void EntityDetailsViewController::HandleAddTag()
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

	const wxString sTagValue = wxGetTextFromUser(
		Tr(STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT),
		Tr(STRING_ID::STR_TAG_ADD_TOOLTIP),
		wxEmptyString,
		pView);
	if (sTagValue.IsEmpty())
	{
		return;
	}

	if (!Models()->Tags().AddTagToEntity(pEntity, sTagValue.ToStdString()))
	{
		LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
		return;
	}

	pView->Rebuild();
}

void EntityDetailsViewController::HandleAddAttribute()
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

	AttributeCreationForm* pAttrForm = new AttributeCreationForm(pView, Models());
	if (pAttrForm->ShowModal() == wxID_OK)
	{
		PTag pAttrName = MakeTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			PTag const pVal = MakeTag(
				pAttrForm->GetInputAttrValueAtIndex(i).ToStdString());
			if (NULL != pVal)
			{
				attrValues.push_back(pVal);
			}
		}

		if (NULL == pAttrName)
		{
			LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
		}
		else
		{
			PAttr pNewAttribute = MakeAttribute(pAttrName, attrValues);
			if (!Models()->Tags().AddAttributeToEntity(pEntity, pNewAttribute))
			{
				LOGERR("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
			}
			else
			{
				pView->Rebuild();
			}
		}
	}

	pAttrForm->Destroy();
}

void EntityDetailsViewController::HandleAddEntity()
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

	if (FileEntitiesPanelController::ShowEntityCreationFormAndPersistSubEntity(
		pView, Models(), pEntity, wxEmptyString))
	{
		pView->Rebuild();
	}
}
