#ifndef FILE_ATTRIBUTES_PANEL_CONTROLLER_H
#define FILE_ATTRIBUTES_PANEL_CONTROLLER_H

#include "ViewController.h"
#include "Attribute.h" /* PAttr */
#include "AttributeQuickInput.h"

#include <wx/arrstr.h>
#include <wx/string.h>

class FileAttributesPanel;
class IModelProvider;

/* ========================================================================= */
/* ===================== FileAttributesPanelController ===================== */
/* ========================================================================= */
/* Controller for FileAttributesPanel. Owns the attribute stripe's decisions:
   attach an existing catalog attribute, create immediately from a complete
   "name: value" quick input, or pop AttributeCreationForm for name-only
   input. Persistence goes through ITagsModel. The panel stays passive. */
/* ========================================================================= */
class FileAttributesPanelController : public TypedController<FileAttributesPanel>
{
public:
	using Base = TypedController<FileAttributesPanel>;

	explicit FileAttributesPanelController(
		FileAttributesPanel* pPanel,
		IModelProvider*      pModels);

	/* "Add Attribute" button: pop the creation form (no prefill). */
	void HandleAddAttrViaForm();

	/* Enter in the quick-input field: attach an existing catalog attribute,
	   create immediately from a complete "name: value" string, or pop the
	   creation form for name-only input ("hair_color", "hair_color:"). */
	void HandleQuickInputSubmit(const wxString& sAttrInput);

	/* Delete key on the attribute list: remove the attribute at the list-box
	   index nSelection from the selected file (file-only) and record the
	   removal in the history manager. */
	void HandleDeleteAttribute(int nSelection);

	/* Catalog-wide attributes for the quick-input autocomplete (full
	   "name : value" display strings). */
	wxArrayString BuildAttrAutocompleteOptions() const;

	/* Canonical display string for an attribute (matches the list box). */
	static wxString FormatAttrDisplay(PAttr pAttr);

private:
	/* Attach an already-existing attribute to the selected file and persist. */
	void AddExistingAttributeToFile(PAttr pAttr);

	/* Create a new attribute from a complete quick-input parse and attach it. */
	void AddNewAttributeFromQuickInput(const AttributeQuickInput& rInput);

	/* Pop the AttributeCreationForm (optionally prefilling name and/or value),
	   build the attribute, attach it to the file, and persist. */
	void AddAttributeViaForm(
		const wxString& sPrefillName,
		const wxString& sPrefillValue = wxEmptyString);
};

#endif
