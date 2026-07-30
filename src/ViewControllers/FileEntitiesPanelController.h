#ifndef FILE_ENTITIES_PANEL_CONTROLLER_H
#define FILE_ENTITIES_PANEL_CONTROLLER_H

#include "ViewController.h"
#include "File.h"
#include "Entity.h" /* PEntity */
#include "EntityCreationForm.h"

#include <wx/string.h>
#include <wx/arrstr.h>

#include <vector>

class FileEntitiesPanel;
class IModelProvider;
class wxWindow;

/* ========================================================================= */
/* ====================== FileEntitiesPanelController ====================== */
/* ========================================================================= */
/* Controller for FileEntitiesPanel. Owns entity creation dialog flow.
   In-memory entity graphs are built locally; persistence goes through
   ITagsModel::AddEntityToFile / AddSubEntity only. */
/* ========================================================================= */
class FileEntitiesPanelController : public TypedController<FileEntitiesPanel>
{
public:
	using Base = TypedController<FileEntitiesPanel>;

	explicit FileEntitiesPanelController(
		FileEntitiesPanel* pPanel,
		IModelProvider*    pModels);

	void HandleAddEntityViaDialog();
	void HandleQuickInputSubmit(const wxString& sEntityInput);

	wxArrayString BuildEntityAutocompleteOptions() const;
	static wxString FormatEntityDisplay(PEntity pEntity);
	const std::vector<PEntity>& GetAllEntities() const;

	/* Build an in-memory entity (tags/attrs/subs), then Attach to each selected
	   file via Tags().AddEntityToFile. */
	bool CreateAndAttachEntityToSelectedFiles(
		const wxString&              sEntityName,
		const std::vector<wxString>& rTagLines,
		const std::vector<PAttr>&    rAttrs,
		const std::vector<EntityCreationSubEntityInput>& rSubEntities =
			std::vector<EntityCreationSubEntityInput>());

	static bool ShowEntityCreationFormAndPersist(
		wxWindow*       pParent,
		IModelProvider* pModels,
		PFile           pFile,
		const wxString& sPrefillName);

	static bool ShowEntityCreationFormAndPersistSubEntity(
		wxWindow*       pParent,
		IModelProvider* pModels,
		PEntity         pParentEntity,
		const wxString& sPrefillName);

	void HandleDeleteEntity(int nSelection);

private:
	void  AddEntityViaForm(const wxString& sPrefillName);
	PAttr CreateAttributeViaForm(
		wxWindow*       pParent,
		const wxString& sPrefillName,
		const wxString& sPrefillValue);

	PEntity ResolveEntityByDisplay(const wxString& sDisplay) const;
	void    AddExistingEntityToFile(PEntity pEntity);
};

#endif
