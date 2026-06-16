#ifndef FILE_ATTRIBUTES_PANEL_CONTROLLER_H
#define FILE_ATTRIBUTES_PANEL_CONTROLLER_H

#include "ViewController.h"
#include "Attribute.h" /* PAttr */

#include <wx/arrstr.h>
#include <wx/string.h>

class FileAttributesPanel;
class IModelProvider;

/* ========================================================================= */
/* ===================== FileAttributesPanelController ===================== */
/* ========================================================================= */
/* Controller for FileAttributesPanel. Owns the attribute stripe's decisions:
   whether a typed name already exists (attach it) or not (pop the
   AttributeCreationForm), plus building/persisting attributes through
   TagManager. The panel forwards input intents here and stays passive. */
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

	/* Enter in the quick-input field: attach the named attribute when it
	   already exists, otherwise pop the creation form prefilled with the name. */
	void HandleQuickInputSubmit(const wxString& sAttrName);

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
	/* Resolve a catalog attribute from its full display string, or NULL. */
	PAttr ResolveAttributeByDisplay(const wxString& sDisplay) const;

	/* Attach an already-existing attribute to the selected file and persist. */
	void AddExistingAttributeToFile(PAttr pAttr);

	/* Pop the AttributeCreationForm (optionally prefilling name and/or value),
	   build the attribute, attach it to the file, and persist. */
	void AddAttributeViaForm(
		const wxString& sPrefillName,
		const wxString& sPrefillValue = wxEmptyString);
};

#endif
