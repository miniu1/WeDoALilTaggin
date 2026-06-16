#ifndef FILE_ENTITIES_PANEL_CONTROLLER_H
#define FILE_ENTITIES_PANEL_CONTROLLER_H

#include "ViewController.h"
#include "Entity.h" /* PEntity */

#include <wx/string.h>
#include <wx/arrstr.h>

#include <vector>

class FileEntitiesPanel;
class IModelProvider;

/* ========================================================================= */
/* ====================== FileEntitiesPanelController ====================== */
/* ========================================================================= */
/* Controller for FileEntitiesPanel. Owns the entity stripe's decisions:
   whether a typed name already exists (attach it) or not (ask the view to pop
   its creation dialog), plus building/persisting entities through TagManager.
   The view owns the dialog UI; it hands the collected input back here so the
   model creation and TagManager calls stay out of the view. */
/* ========================================================================= */
class FileEntitiesPanelController : public TypedController<FileEntitiesPanel>
{
public:
	using Base = TypedController<FileEntitiesPanel>;

	explicit FileEntitiesPanelController(
		FileEntitiesPanel* pPanel,
		IModelProvider*    pModels);

	/* "Add Entity" button: pop the creation dialog (no prefill). */
	void HandleAddEntityViaDialog();

	/* Enter in the quick-input field: attach when the input exactly matches a
	   catalog descriptor, otherwise pop the creation dialog prefilled. */
	void HandleQuickInputSubmit(const wxString& sEntityInput);

	/* Catalog-wide entities for the quick-input autocomplete (disambiguating
	   display descriptors). */
	wxArrayString BuildEntityAutocompleteOptions() const;

	/* Canonical descriptor for an entity in autocomplete / resolution. */
	static wxString FormatEntityDisplay(PEntity pEntity);

	/* All entities currently known to the catalog (TagManager). */
	const std::vector<PEntity>& GetAllEntities() const;

	/* Build a new entity from the creation dialog's collected input (the
	   entity name plus one tag per line), attach it to the selected file, and
	   persist it through TagManager. Called by the view's dialog on OK. */
	void CreateEntityForFile(const wxString& sEntityName,
	                         const std::vector<wxString>& rTagLines);

	/* Delete key on the entity list: remove the entity at the list-box index
	   nSelection from the selected file (file-only) and record the removal in
	   the history manager. */
	void HandleDeleteEntity(int nSelection);

private:
	/* Resolve a catalog entity from its autocomplete descriptor, or NULL. */
	PEntity ResolveEntityByDisplay(const wxString& sDisplay) const;

	/* Attach an already-existing entity to the selected file and persist. */
	void AddExistingEntityToFile(PEntity pEntity);
};

#endif
