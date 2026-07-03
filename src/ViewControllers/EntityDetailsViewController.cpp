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
#include "UiHelpers.h"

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
	pView->SetOnNavigate(DetailWidgets::StandardDetailNavigation());
	pView->SetOnAddTag([this]() { HandleAddTag(); });
	pView->SetOnAddAttribute([this]() { HandleAddAttribute(); });
	pView->SetOnAddEntity([this]() { HandleAddEntity(); });
	pView->SetEntity(pView->GetEntity());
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
		wxLogError("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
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
		PTag pAttrName = Models()->Tags().ResolveOrCreateTag(
			pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			attrValues.push_back(
				Models()->Tags().ResolveOrCreateTag(
					pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
		}

		if (NULL == pAttrName)
		{
			wxLogError("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		}
		else
		{
			PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
			if (!Models()->Tags().AddAttributeToEntity(pEntity, pNewAttribute))
			{
				wxLogError("%s", Tr(STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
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
