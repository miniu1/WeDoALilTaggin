#include "FileEntitiesPanelController.h"

#include <wx/wx.h>

#include <set>
#include <vector>

#include "AttributeCreationForm.h"
#include "DomainObjectBuilders.h"
#include "EntityCreationForm.h"
#include "FileEntitiesPanel.h"
#include "File.h"
#include "IModelProvider.h"
#include "Localization.h"
#include "logging/Logging.h"

namespace {

wxString EntityDisplayName(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return wxEmptyString;
	}
	PAttr pNameAttr = pEntity->GetAttribute("name");
	if (NULL == pNameAttr || pNameAttr->getVals().empty())
	{
		return wxEmptyString;
	}
	const PTag pNameTag = pNameAttr->getVals().front();
	if (NULL == pNameTag)
	{
		return wxEmptyString;
	}
	return wxString(pNameTag->getName());
}

PEntity FindEntityOnFileByName(PFile pFile, const wxString& sName)
{
	if (NULL == pFile)
	{
		return NULL;
	}
	const std::vector<PEntity>& rEntities = pFile->getEntities();
	for (size_t i = 0; i < rEntities.size(); ++i)
	{
		if (EntityDisplayName(rEntities[i]) == sName)
		{
			return rEntities[i];
		}
	}
	return NULL;
}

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

bool CollectFormInputs(
	EntityCreationForm*           pForm,
	std::vector<wxString>&        rTagLines,
	std::vector<PAttr>&           rAttrs,
	std::vector<EntityCreationSubEntityInput>& rSubs)
{
	if (NULL == pForm)
	{
		return false;
	}

	rTagLines.clear();
	rAttrs.clear();
	for (int i = 0; i < pForm->GetNumInputTags(); ++i)
	{
		rTagLines.push_back(pForm->GetInputTagAtIndex(i));
	}
	for (int i = 0; i < pForm->GetNumInputAttributes(); ++i)
	{
		PAttr const pAttr = pForm->GetInputAttributeAtIndex(i);
		if (NULL != pAttr)
		{
			rAttrs.push_back(pAttr);
		}
	}
	rSubs = CollectSubEntitiesFromForm(pForm);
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
	if (pPanel->GetSelectedFiles().empty())
	{
		LOGERR("There is no selected file - cannot add an entity.");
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
	if (NULL == pPanel || pPanel->GetSelectedFiles().empty())
	{
		return;
	}

	EntityCreationForm* const pForm = new EntityCreationForm(pPanel, Models());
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
		std::vector<PAttr> attrs;
		std::vector<EntityCreationSubEntityInput> subs;
		if (CollectFormInputs(pForm, tagLines, attrs, subs))
		{
			CreateAndAttachEntityToSelectedFiles(
				pForm->GetInputEntityName(),
				tagLines,
				attrs,
				subs);
		}
	}

	pForm->Destroy();
}

bool FileEntitiesPanelController::ShowEntityCreationFormAndPersist(
	wxWindow*       pParent,
	IModelProvider* pModels,
	PFile           pFile,
	const wxString& sPrefillName)
{
	bool bSaved = false;

	if (NULL == pParent || NULL == pModels || NULL == pFile)
	{
	}
	else
	{
		EntityCreationForm* const pForm = new EntityCreationForm(pParent, pModels);
		if (!sPrefillName.IsEmpty())
		{
			pForm->SetInputEntityName(sPrefillName);
		}

		pForm->SetAttributeCreateHandler(
			[pModels](wxWindow* pDlgParent, const wxString& sName, const wxString& sValue)
			{
				AttributeCreationForm* const pAttrForm =
					new AttributeCreationForm(pDlgParent, pModels);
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
					PTag pAttrName = MakeTag(
						pAttrForm->GetInputAttrName().ToStdString());
					std::vector<PTag> attrValues;
					for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); ++i)
					{
						PTag const pVal = MakeTag(
							pAttrForm->GetInputAttrValueAtIndex(i).ToStdString());
						if (NULL != pVal)
						{
							attrValues.push_back(pVal);
						}
					}
					pResult = MakeAttribute(pAttrName, attrValues);
				}
				pAttrForm->Destroy();
				return pResult;
			});

		if (wxID_OK == pForm->ShowModal())
		{
			std::vector<wxString> tagLines;
			std::vector<PAttr> attrs;
			std::vector<EntityCreationSubEntityInput> subs;
			if (CollectFormInputs(pForm, tagLines, attrs, subs))
			{
				PEntity pCreated = CreateEntity(
					pForm->GetInputEntityName(),
					tagLines,
					attrs,
					subs);
				if (NULL == pCreated)
				{
				}
				else if (!pModels->Tags().AddEntityToFile(pFile, pCreated))
				{
					LOGERR(
						"%s",
						Localization::instance().GetString(
							STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
					DestroyEntityTree(pCreated);
				}
				else
				{
					bSaved = true;
				}
			}
		}

		pForm->Destroy();
	}

	return bSaved;
}

bool FileEntitiesPanelController::ShowEntityCreationFormAndPersistSubEntity(
	wxWindow*       pParent,
	IModelProvider* pModels,
	PEntity         pParentEntity,
	const wxString& sPrefillName)
{
	bool bSaved = false;

	if (NULL == pParent || NULL == pModels || NULL == pParentEntity)
	{
	}
	else
	{
		EntityCreationForm* const pForm = new EntityCreationForm(pParent, pModels);
		if (!sPrefillName.IsEmpty())
		{
			pForm->SetInputEntityName(sPrefillName);
		}

		pForm->SetAttributeCreateHandler(
			[pModels](wxWindow* pDlgParent, const wxString& sName, const wxString& sValue)
			{
				AttributeCreationForm* const pAttrForm =
					new AttributeCreationForm(pDlgParent, pModels);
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
					PTag pAttrName = MakeTag(
						pAttrForm->GetInputAttrName().ToStdString());
					std::vector<PTag> attrValues;
					for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); ++i)
					{
						PTag const pVal = MakeTag(
							pAttrForm->GetInputAttrValueAtIndex(i).ToStdString());
						if (NULL != pVal)
						{
							attrValues.push_back(pVal);
						}
					}
					pResult = MakeAttribute(pAttrName, attrValues);
				}
				pAttrForm->Destroy();
				return pResult;
			});

		if (wxID_OK == pForm->ShowModal())
		{
			std::vector<wxString> tagLines;
			std::vector<PAttr> attrs;
			std::vector<EntityCreationSubEntityInput> subs;
			if (CollectFormInputs(pForm, tagLines, attrs, subs))
			{
				PEntity pCreated = CreateEntity(
					pForm->GetInputEntityName(),
					tagLines,
					attrs,
					subs);
				if (NULL == pCreated)
				{
				}
				else if (!pModels->Tags().AddSubEntity(pParentEntity, pCreated))
				{
					LOGERR(
						"%s",
						Localization::instance().GetString(
							STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
					DestroyEntityTree(pCreated);
				}
				else
				{
					bSaved = true;
				}
			}
		}

		pForm->Destroy();
	}

	return bSaved;
}

PAttr FileEntitiesPanelController::CreateAttributeViaForm(
	wxWindow*       pParent,
	const wxString& sPrefillName,
	const wxString& sPrefillValue)
{
	AttributeCreationForm* const pAttrForm = new AttributeCreationForm(pParent, Models());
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
		PTag pAttrName = MakeTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); ++i)
		{
			PTag const pVal = MakeTag(
				pAttrForm->GetInputAttrValueAtIndex(i).ToStdString());
			if (NULL != pVal)
			{
				attrValues.push_back(pVal);
			}
		}
		pResult = MakeAttribute(pAttrName, attrValues);
	}

	pAttrForm->Destroy();
	return pResult;
}

void FileEntitiesPanelController::AddExistingEntityToFile(PEntity pEntity)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel || NULL == pEntity)
	{
		return;
	}
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		if (NULL != rFiles[f])
		{
			Models()->Tags().AddEntityToFile(rFiles[f], pEntity);
		}
	}
	pPanel->PopulateEntities(rFiles);
}

bool FileEntitiesPanelController::CreateAndAttachEntityToSelectedFiles(
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	const std::vector<EntityCreationSubEntityInput>& rSubEntities)
{
	bool bAnySaved = false;

	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
	}
	else
	{
		const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
		if (rFiles.empty())
		{
		}
		else
		{
			PEntity pCreated = CreateEntity(
				sEntityName, rTagLines, rAttrs, rSubEntities);
			if (NULL == pCreated)
			{
			}
			else
			{
				for (size_t f = 0; f < rFiles.size(); ++f)
				{
					if (NULL == rFiles[f])
					{
						continue;
					}
					if (Models()->Tags().AddEntityToFile(rFiles[f], pCreated))
					{
						bAnySaved = true;
					}
				}

				if (!bAnySaved)
				{
					LOGERR(
						"%s",
						Localization::instance().GetString(
							STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED).ToStdString().c_str());
					DestroyEntityTree(pCreated);
				}
				else
				{
					pPanel->PopulateEntities(rFiles);
				}
			}
		}
	}

	return bAnySaved;
}

void FileEntitiesPanelController::HandleDeleteEntity(int nSelection)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		LOGERR("There is no selected file - cannot remove an entity.");
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		LOGWARN("%s", Tr(STRING_ID::STR_SELECT_ENTITY_TO_REMOVE).ToStdString().c_str());
		return;
	}

	const wxString sEntityName = pPanel->GetEntitiesListString(nSelection);
	if (sEntityName.IsEmpty())
	{
		LOGERR("Entity selection is out of range.");
		return;
	}

	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PEntity pEntity = FindEntityOnFileByName(rFiles[f], sEntityName);
		if (NULL == pEntity)
		{
			continue;
		}
		if (!Models()->Tags().RemoveEntityFromFile(rFiles[f], pEntity))
		{
			// TODO: localization
			LOGERR(
				"Entity was removed from the file in memory, but removing it from the database failed."
			);
		}
	}
	pPanel->PopulateEntities(rFiles);
}

const std::vector<PEntity>& FileEntitiesPanelController::GetAllEntities() const
{
	return Models()->Tags().AllEntities();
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
	return wxString::Format(
		Localization::instance().GetString(STRING_ID::STR_ENTITY_DISPLAY_TAGS_FMT),
		wxString::FromUTF8(sName.c_str()),
		nTags);
}

PEntity FileEntitiesPanelController::ResolveEntityByDisplay(
	const wxString& sDisplay) const
{
	const std::vector<PEntity>& rEntities = Models()->Tags().AllEntities();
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

	const std::vector<PEntity>& rEntities = Models()->Tags().AllEntities();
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
