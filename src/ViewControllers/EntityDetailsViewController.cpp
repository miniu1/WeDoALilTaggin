#include "EntityDetailsViewController.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "Detail/DetailWidgets.h"
#include "Entity.h"
#include "EntityDetailsView.h"
#include "Localization.h"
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
		Localization::instance().GetString(STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT),
		Localization::instance().GetString(STRING_ID::STR_TAG_ADD_TOOLTIP),
		wxEmptyString,
		pView);
	if (sTagValue.IsEmpty())
	{
		return;
	}

	Tag* pTag = CreateTag(sTagValue.ToStdString());
	if (NULL == pTag)
	{
		wxLogError(
			Localization::instance().GetString(STRING_ID::STR_TAG_CREATE_FAILED_FMT),
			sTagValue);
		return;
	}

	if (NULL == GetTag(pTag))
	{
		RecordNewTag(pTag);
	}

	pEntity->AddTag(pTag);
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
		PTag pAttrName = CreateTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			attrValues.push_back(
				CreateTag(pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
		}

		PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
		pEntity->AddAttribute(pNewAttribute);
		pView->Rebuild();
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

	const wxString sEntityName = wxGetTextFromUser(
		Localization::instance().GetString(STRING_ID::STR_ENTITY_CREATION_NAME_LABEL),
		Localization::instance().GetString(STRING_ID::STR_ENTITY_ADD_TOOLTIP),
		wxEmptyString,
		pView);
	if (sEntityName.IsEmpty())
	{
		return;
	}

	PEntity pSubEntity = new Entity();
	pSubEntity->AddAttribute(
		new Attribute("name", sEntityName.ToStdString()));
	pEntity->AddSubEntity(pSubEntity);
	pView->Rebuild();
}
