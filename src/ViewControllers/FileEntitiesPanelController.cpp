#include "FileEntitiesPanelController.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "Entity.h"
#include "FileEntitiesPanel.h"
#include "File.h"
#include "HistoryManager.h"
#include "Localization.h"
#include "Tag.h"
#include "TagManager.h"
#include "UiHelpers.h"

FileEntitiesPanelController::FileEntitiesPanelController(FileEntitiesPanel* pPanel)
	: Base(pPanel)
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

void FileEntitiesPanelController::HandleQuickInputSubmit(const wxString& sEntityName)
{
	FileEntitiesPanel* const pPanel = GetView();
	if (NULL == pPanel)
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
	if (NULL == pPanel->GetSelectedFile())
	{
		wxLogError("There is no selected file - cannot add an entity.");
		return;
	}

	pPanel->ClearQuickInput();

	/* Existing entity -> attach directly; otherwise pop the creation dialog
	   prefilled so the user can define its tags and attributes. */
	PEntity pExisting = GetEntity(sTrimmed.ToStdString());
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
	pFile->addEntity(pEntity);
	TagManager::instance().SaveFileEntitiesToDatabase(pFile);
	HistoryManager::instance().RecordEntityAddedToFile(pFile, pEntity);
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

	pFile->addEntity(pNewEntity);
	TagManager::instance().SaveFileEntitiesToDatabase(pFile);
	HistoryManager::instance().RecordEntityAddedToFile(pFile, pNewEntity);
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

	pFile->removeEntity(pEntity);
	if (!TagManager::instance().RemoveFileEntityFromDatabase(pFile, pEntity))
	{
		wxLogError(
			"Entity was removed from the file in memory, but removing it from the database failed."
		);
	}
	HistoryManager::instance().RecordEntityRemovedFromFile(pFile, pEntity);
	pPanel->PopulateEntities(pFile);
}

const std::vector<PEntity>& FileEntitiesPanelController::GetAllEntities() const
{
	return TagManager::instance().entities();
}
