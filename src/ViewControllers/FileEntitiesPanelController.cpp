#include "FileEntitiesPanelController.h"

#include <wx/wx.h>

#include <set>
#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "EntityCreationForm.h"
#include "FileEntitiesPanel.h"
#include "File.h"
#include "Localization.h"
#include "Tag.h"
#include "TagManager.h"
#include "UiHelpers.h"

namespace {

std::vector<EntityCreationSubEntityInput> CollectSubEntitiesFromForm(
	EntityCreationForm* pForm)
{
	std::vector<EntityCreationSubEntityInput> subs;
	if (NULL == pForm)
	{
		return subs;
	}
	for (int i = 0; i < pForm->GetNumInputSubEntities(); ++i)
	{
		subs.push_back(pForm->GetInputSubEntityAtIndex(i));
	}
	return subs;
}

bool PersistSubEntityTree(
	PEntity                             pParent,
	const EntityCreationSubEntityInput& rSub)
{
	PEntity pSubEntity = NULL;
	if (!FileEntitiesPanelController::PersistNewSubEntityForParent(
		pParent, rSub.name, rSub.tags, rSub.attributes, &pSubEntity)
		|| NULL == pSubEntity)
	{
		return false;
	}

	for (size_t i = 0; i < rSub.subEntities.size(); ++i)
	{
		if (!PersistSubEntityTree(pSubEntity, rSub.subEntities.at(i)))
		{
			return false;
		}
	}
	return true;
}

} /* anonymous namespace */

FileEntitiesPanelController::FileEntitiesPanelController(
	FileEntitiesPanel* pPanel,
	IModelProvider*    pModels)
	: Base(pPanel, pModels)
{
}

void FileEntitiesPanelController::HandleAddEntityViaDialog()
{
	AddEntityViaForm(wxEmptyString);
}

void FileEntitiesPanelController::HandleQuickInputSubmit(const wxString& sEntityInput)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}

	wxString sTrimmed = sEntityInput;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}
	if (NULL == pPanel->GetSelectedFile())
	{
		wxLogError("There is no selected file - cannot add an entity.");
		return;
	}

	pPanel->ClearQuickInput();

	PEntity pExisting = ResolveEntityByDisplay(sTrimmed);
	if (NULL != pExisting)
	{
		AddExistingEntityToFile(pExisting);
	}
	else
	{
		AddEntityViaForm(sTrimmed);
	}
}

void FileEntitiesPanelController::AddEntityViaForm(const wxString& sPrefillName)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel || NULL == pPanel->GetSelectedFile())
	{
		return;
	}

	EntityCreationForm* const pForm = new EntityCreationForm(pPanel);
	if (!sPrefillName.IsEmpty())
	{
		pForm->SetInputEntityName(sPrefillName);
	}

	pForm->SetAttributeCreateHandler(
		[this](wxWindow* pParent, const wxString& sPrefillName, const wxString& sPrefillValue)
		{
			return CreateAttributeViaForm(pParent, sPrefillName, sPrefillValue);
		});

	if (wxID_OK == pForm->ShowModal())
	{
		std::vector<wxString> tagLines;
		for (int i = 0; i < pForm->GetNumInputTags(); ++i)
		{
			tagLines.push_back(pForm->GetInputTagAtIndex(i));
		}

		std::vector<PAttr> attrs;
		for (int i = 0; i < pForm->GetNumInputAttributes(); ++i)
		{
			PAttr const pAttr = pForm->GetInputAttributeAtIndex(i);
			if (NULL != pAttr)
			{
				attrs.push_back(pAttr);
			}
		}

		CreateEntityForFile(
			pForm->GetInputEntityName(),
			tagLines,
			attrs,
			CollectSubEntitiesFromForm(pForm));
	}

	pForm->Destroy();
}

bool FileEntitiesPanelController::ShowEntityCreationFormAndPersist(
	wxWindow*       pParent,
	IModelProvider* pModels,
	PFile           pFile,
	const wxString& sPrefillName)
{
	if (NULL == pParent || NULL == pModels || NULL == pFile)
	{
		return false;
	}

	EntityCreationForm* const pForm = new EntityCreationForm(pParent);
	if (!sPrefillName.IsEmpty())
	{
		pForm->SetInputEntityName(sPrefillName);
	}

	pForm->SetAttributeCreateHandler(
		[pModels](wxWindow* pDlgParent, const wxString& sName, const wxString& sValue)
		{
			AttributeCreationForm* const pAttrForm = new AttributeCreationForm(pDlgParent);
			if (!sName.IsEmpty())
			{
				pAttrForm->SetInputAttrName(sName);
			}
			if (!sValue.IsEmpty())
			{
				pAttrForm->SetInputAttrValue(sValue);
			}

			PAttr pResult = NULL;
			if (wxID_OK == pAttrForm->ShowModal())
			{
				PTag pAttrName = CreateTag(pAttrForm->GetInputAttrName().ToStdString());
				std::vector<PTag> attrValues;
				for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); ++i)
				{
					attrValues.push_back(
						CreateTag(pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
				}
				pResult = CreateAttribute(new Attribute(pAttrName, attrValues));
			}
			pAttrForm->Destroy();
			(void)pModels;
			return pResult;
		});

	bool bSaved = false;
	if (wxID_OK == pForm->ShowModal())
	{
		std::vector<wxString> tagLines;
		for (int i = 0; i < pForm->GetNumInputTags(); ++i)
		{
			tagLines.push_back(pForm->GetInputTagAtIndex(i));
		}

		std::vector<PAttr> attrs;
		for (int i = 0; i < pForm->GetNumInputAttributes(); ++i)
		{
			PAttr const pAttr = pForm->GetInputAttributeAtIndex(i);
			if (NULL != pAttr)
			{
				attrs.push_back(pAttr);
			}
		}

		bSaved = PersistNewEntityForFile(
			pModels,
			pFile,
			pForm->GetInputEntityName(),
			tagLines,
			attrs,
			CollectSubEntitiesFromForm(pForm));
	}

	pForm->Destroy();
	return bSaved;
}

bool FileEntitiesPanelController::ShowEntityCreationFormAndPersistSubEntity(
	wxWindow*       pParent,
	PEntity         pParentEntity,
	const wxString& sPrefillName)
{
	if (NULL == pParent || NULL == pParentEntity)
	{
		return false;
	}

	EntityCreationForm* const pForm = new EntityCreationForm(pParent);
	if (!sPrefillName.IsEmpty())
	{
		pForm->SetInputEntityName(sPrefillName);
	}

	pForm->SetAttributeCreateHandler(
		[](wxWindow* pDlgParent, const wxString& sName, const wxString& sValue)
		{
			AttributeCreationForm* const pAttrForm = new AttributeCreationForm(pDlgParent);
			if (!sName.IsEmpty())
			{
				pAttrForm->SetInputAttrName(sName);
			}
			if (!sValue.IsEmpty())
			{
				pAttrForm->SetInputAttrValue(sValue);
			}

			PAttr pResult = NULL;
			if (wxID_OK == pAttrForm->ShowModal())
			{
				PTag pAttrName = CreateTag(pAttrForm->GetInputAttrName().ToStdString());
				std::vector<PTag> attrValues;
				for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); ++i)
				{
					attrValues.push_back(
						CreateTag(pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
				}
				pResult = CreateAttribute(new Attribute(pAttrName, attrValues));
			}
			pAttrForm->Destroy();
			return pResult;
		});

	bool bSaved = false;
	if (wxID_OK == pForm->ShowModal())
	{
		std::vector<wxString> tagLines;
		for (int i = 0; i < pForm->GetNumInputTags(); ++i)
		{
			tagLines.push_back(pForm->GetInputTagAtIndex(i));
		}

		std::vector<PAttr> attrs;
		for (int i = 0; i < pForm->GetNumInputAttributes(); ++i)
		{
			PAttr const pAttr = pForm->GetInputAttributeAtIndex(i);
			if (NULL != pAttr)
			{
				attrs.push_back(pAttr);
			}
		}

		PEntity pCreatedSub = NULL;
		bSaved = PersistNewSubEntityForParent(
			pParentEntity,
			pForm->GetInputEntityName(),
			tagLines,
			attrs,
			&pCreatedSub);

		if (bSaved && NULL != pCreatedSub)
		{
			const std::vector<EntityCreationSubEntityInput> nestedSubs =
				CollectSubEntitiesFromForm(pForm);
			for (size_t i = 0; i < nestedSubs.size(); ++i)
			{
				if (!PersistSubEntityTree(pCreatedSub, nestedSubs.at(i)))
				{
					bSaved = false;
					break;
				}
			}
		}
	}

	pForm->Destroy();
	return bSaved;
}

PAttr FileEntitiesPanelController::CreateAttributeViaForm(
	wxWindow*       pParent,
	const wxString& sPrefillName,
	const wxString& sPrefillValue)
{
	AttributeCreationForm* const pAttrForm = new AttributeCreationForm(pParent);
	if (!sPrefillName.IsEmpty())
	{
		pAttrForm->SetInputAttrName(sPrefillName);
	}
	if (!sPrefillValue.IsEmpty())
	{
		pAttrForm->SetInputAttrValue(sPrefillValue);
	}

	PAttr pResult = NULL;
	if (wxID_OK == pAttrForm->ShowModal())
	{
		PTag pAttrName = CreateTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); ++i)
		{
			attrValues.push_back(
				CreateTag(pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
		}
		pResult = CreateAttribute(new Attribute(pAttrName, attrValues));
	}

	pAttrForm->Destroy();
	return pResult;
}

void FileEntitiesPanelController::AddExistingEntityToFile(PEntity pEntity)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pEntity || NULL == pFile)
	{
		return;
	}
	if (!Models()->Files().AddEntityToFile(pFile, pEntity))
	{
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return;
	}
	pPanel->PopulateEntities(pFile);
}

bool FileEntitiesPanelController::CreateEntityForFile(
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	const std::vector<EntityCreationSubEntityInput>& rSubEntities)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return false;
	}
	PFile const pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		return false;
	}

	const bool bSaved = PersistNewEntityForFile(
		Models(), pFile, sEntityName, rTagLines, rAttrs, rSubEntities);
	if (bSaved)
	{
		pPanel->PopulateEntities(pFile);
	}
	return bSaved;
}

bool FileEntitiesPanelController::PersistNewEntity(
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	PEntity*                     pOutEntity)
{
	wxString sName = sEntityName;
	sName.Trim(true);
	sName.Trim(false);
	if (sName.IsEmpty())
	{
		wxLogWarning(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_EMPTY_NAME));
		return false;
	}

	PEntity const pNewEntity = new Entity();

	PAttr const pNameAttr = CreateAttribute(
		new Attribute("name", sName.ToStdString()));
	if (NULL != pNameAttr)
	{
		pNewEntity->AddAttribute(pNameAttr);
	}

	const wxString sTagsPlaceholder = Localization::instance().GetString(
		STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER);
	for (size_t i = 0; i < rTagLines.size(); ++i)
	{
		wxString sTag = rTagLines.at(i);
		sTag.Trim(true);
		sTag.Trim(false);
		if (sTag.IsEmpty() || sTag == sTagsPlaceholder)
		{
			continue;
		}

		PTag const pTag = CreateTag(sTag.ToStdString());
		if (NULL != pTag)
		{
			pNewEntity->AddTag(pTag);
		}
	}

	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		PAttr const pAttr = rAttrs.at(i);
		if (NULL != pAttr)
		{
			pNewEntity->AddAttribute(pAttr);
		}
	}

	TagManager& rMgr = TagManager::instance();
	if (!rMgr.SaveEntityToDatabase(pNewEntity))
	{
		delete pNewEntity;
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return false;
	}
	if (!rMgr.addEntity(pNewEntity))
	{
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return false;
	}
	if (!rMgr.SaveEntityTagsToDatabase(pNewEntity))
	{
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return false;
	}
	if (!rMgr.SaveEntityAttributesToDatabase(pNewEntity))
	{
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return false;
	}

	if (NULL != pOutEntity)
	{
		*pOutEntity = pNewEntity;
	}

	return true;
}

bool FileEntitiesPanelController::PersistNewSubEntityForParent(
	PEntity                      pParent,
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	PEntity*                     pOutEntity)
{
	if (NULL == pParent)
	{
		return false;
	}

	PEntity pSubEntity = NULL;
	if (!PersistNewEntity(sEntityName, rTagLines, rAttrs, &pSubEntity))
	{
		return false;
	}

	TagManager& rMgr = TagManager::instance();
	if (!rMgr.SaveEntitySubEntityToDatabase(pParent, pSubEntity))
	{
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return false;
	}

	pParent->AddSubEntity(pSubEntity);

	if (NULL != pOutEntity)
	{
		*pOutEntity = pSubEntity;
	}

	return true;
}

bool FileEntitiesPanelController::PersistNewEntityForFile(
	IModelProvider*              pModels,
	PFile                        pFile,
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	const std::vector<EntityCreationSubEntityInput>& rSubEntities)
{
	if (NULL == pModels || NULL == pFile)
	{
		return false;
	}

	PEntity pNewEntity = NULL;
	if (!PersistNewEntity(sEntityName, rTagLines, rAttrs, &pNewEntity))
	{
		return false;
	}

	for (size_t i = 0; i < rSubEntities.size(); ++i)
	{
		if (!PersistSubEntityTree(pNewEntity, rSubEntities.at(i)))
		{
			return false;
		}
	}

	if (!pModels->Files().AddEntityToFile(pFile, pNewEntity))
	{
		wxLogError(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED));
		return false;
	}

	return true;
}

void FileEntitiesPanelController::HandleDeleteEntity(int nSelection)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogError("There is no selected file - cannot remove an entity.");
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		wxLogWarning("%s", Tr(STRING_ID::STR_SELECT_ENTITY_TO_REMOVE));
		return;
	}

	const std::vector<PEntity>& entities = pFile->getEntities();
	if (nSelection < 0 || nSelection >= (int)entities.size())
	{
		wxLogError("Entity selection is out of range.");
		return;
	}

	PEntity pEntity = entities.at(nSelection);
	if (NULL == pEntity)
	{
		wxLogError("Entity is NULL at selected index.");
		return;
	}

	if (!Models()->Files().RemoveEntityFromFile(pFile, pEntity))
	{
		wxLogError(
			"Entity was removed from the file in memory, but removing it from the database failed."
		);
	}
	pPanel->PopulateEntities(pFile);
}

const std::vector<PEntity>& FileEntitiesPanelController::GetAllEntities() const
{
	return Models()->Files().AllEntities();
}

wxString FileEntitiesPanelController::FormatEntityDisplay(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return wxEmptyString;
	}

	const std::string sName = pEntity->GetName();
	if (sName.empty())
	{
		return wxEmptyString;
	}

	const size_t nTags = pEntity->GetTags().size();
	return wxString::Format(wxT("%s - %zu tags"), wxString(sName), nTags);
}

PEntity FileEntitiesPanelController::ResolveEntityByDisplay(
	const wxString& sDisplay) const
{
	const std::vector<PEntity>& rEntities = Models()->Files().AllEntities();
	for (size_t i = 0; i < rEntities.size(); i++)
	{
		const PEntity pEntity = rEntities.at(i);
		if (NULL != pEntity && FormatEntityDisplay(pEntity) == sDisplay)
		{
			return pEntity;
		}
	}
	return NULL;
}

wxArrayString FileEntitiesPanelController::BuildEntityAutocompleteOptions() const
{
	wxArrayString options;
	std::set<wxString> seen;

	const std::vector<PEntity>& rEntities = Models()->Files().AllEntities();
	for (size_t i = 0; i < rEntities.size(); i++)
	{
		const wxString sDisplay = FormatEntityDisplay(rEntities.at(i));
		if (!sDisplay.IsEmpty() && seen.insert(sDisplay).second)
		{
			options.Add(sDisplay);
		}
	}
	options.Sort();
	return options;
}
