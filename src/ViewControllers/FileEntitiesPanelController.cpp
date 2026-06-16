#include "FileEntitiesPanelController.h"

#include <wx/wx.h>

#include <set>
#include <vector>

#include "Attribute.h"
#include "Entity.h"
#include "FileEntitiesPanel.h"
#include "File.h"
#include "Localization.h"
#include "Tag.h"
#include "TagManager.h"
#include "UiHelpers.h"

FileEntitiesPanelController::FileEntitiesPanelController(
	FileEntitiesPanel* pPanel,
	IModelProvider*    pModels)
	: Base(pPanel, pModels)
{
}

void FileEntitiesPanelController::HandleAddEntityViaDialog()
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel || NULL == pPanel->GetSelectedFile())
	{
		return;
	}
	pPanel->ShowEntityCreationDialog(wxEmptyString);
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

	/* Exact descriptor match -> attach that specific entity; otherwise open
	   the creation dialog prefilled with the typed text. */
	PEntity pExisting = ResolveEntityByDisplay(sTrimmed);
	if (NULL != pExisting)
	{
		AddExistingEntityToFile(pExisting);
	}
	else
	{
		pPanel->ShowEntityCreationDialog(sTrimmed);
	}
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
	Models()->Files().AddEntityToFile(pFile, pEntity);
	pPanel->PopulateEntities(pFile);
}

void FileEntitiesPanelController::CreateEntityForFile(
	const wxString& sEntityName,
	const std::vector<wxString>& rTagLines)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		return;
	}

	PEntity pNewEntity = new Entity();
	for (size_t i = 0; i < rTagLines.size(); i++)
	{
		pNewEntity->AddTag(new Tag(rTagLines.at(i).ToStdString()));
	}
	pNewEntity->AddAttribute(
		new Attribute("name", sEntityName.ToStdString())
	);

	Models()->Files().AddEntityToFile(pFile, pNewEntity);
	pPanel->PopulateEntities(pFile);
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
		wxLogWarning("%s", Localization::instance().GetString(STRING_ID::STR_SELECT_ENTITY_TO_REMOVE));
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
