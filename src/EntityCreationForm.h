#ifndef ENTITY_CREATION_FORM_H
#define ENTITY_CREATION_FORM_H

#include "Attribute.h"
#include "Models/IModelProvider.h"
#include "ThemedDialog.h"

#include <wx/wx.h>

#include <functional>
#include <vector>

/* Staged sub-entity collected from a nested creation dialog. */
struct EntityCreationSubEntityInput
{
	wxString              name;
	std::vector<wxString> tags;
	std::vector<PAttr>    attributes;
	std::vector<EntityCreationSubEntityInput> subEntities;
};

/* ========================================================================= */
/* ========================== EntityCreationForm =========================== */
/* ========================================================================= */
/* Modal dialog for creating an entity (name + staged tags, attributes, and
   optional sub-entities). */
class EntityCreationForm : public ThemedDialog
{
public:
	using AttributeCreateFn = std::function<PAttr(
		wxWindow*       pParent,
		const wxString& sPrefillName,
		const wxString& sPrefillValue)>;

	EntityCreationForm();
	explicit EntityCreationForm(wxWindow* pParent, IModelProvider* pModels = NULL);

	void SetAttributeCreateHandler(AttributeCreateFn fnHandler);

	/* When false, hides the sub-entities section (used for nested sub-entity
	   creation so the dialog does not recurse indefinitely). Default: true. */
	void SetAllowSubEntities(bool bAllow);

	wxString GetInputEntityName(void) const;
	int      GetNumInputTags(void) const;
	wxString GetInputTagAtIndex(int nIndex) const;
	int      GetNumInputAttributes(void) const;
	PAttr    GetInputAttributeAtIndex(int nIndex) const;
	int      GetNumInputSubEntities(void) const;
	EntityCreationSubEntityInput GetInputSubEntityAtIndex(int nIndex) const;

	void SetInputEntityName(const wxString& sName);

private:
	void OnOk(wxCommandEvent& rEvent);
	void OnAddTagBtn(wxCommandEvent& rEvent);
	void OnTagEnter(wxCommandEvent& rEvent);
	void OnAddAttrBtn(wxCommandEvent& rEvent);
	void OnAttrEnter(wxCommandEvent& rEvent);
	void OnAddSubEntityBtn(wxCommandEvent& rEvent);
	void OnTagsListKeyDown(wxKeyEvent& rEvent);
	void OnAttrsListKeyDown(wxKeyEvent& rEvent);
	void OnSubsListKeyDown(wxKeyEvent& rEvent);
	void OnShow(wxShowEvent& rEvent);

	void        AddStagedTag(const wxString& sTag);
	void        AddStagedAttribute(PAttr pAttr);
	void        AddStagedSubEntity(const EntityCreationSubEntityInput& sub);
	void        OpenAttributeCreator(
		const wxString& sPrefillName,
		const wxString& sPrefillValue);
	void        RefreshTagsList();
	void        RefreshAttrsList();
	void        RefreshSubsList();
	void        RefreshDialogLayout();
	PAttr       ResolveAttributeByDisplay(const wxString& sDisplay) const;
	wxString    FormatAttrDisplay(PAttr pAttr) const;
	static void ParseAttrNameValue(
		const wxString& sInput,
		wxString&       rName,
		wxString&       rValue);
	static EntityCreationSubEntityInput CollectSubEntityFromForm(
		EntityCreationForm& rForm);

	wxTextCtrl*  m_pEntityNameInput;
	wxListBox*   m_pTagsList;
	wxTextCtrl*  m_pTagInput;
	wxListBox*   m_pAttrsList;
	wxTextCtrl*  m_pAttrInput;
	wxStaticText* m_pSubsLabel;
	wxListBox*   m_pSubsList;

	std::vector<wxString>                     m_stagedTags;
	std::vector<PAttr>                        m_stagedAttrs;
	std::vector<EntityCreationSubEntityInput> m_stagedSubEntities;

	wxArrayString      m_entityNameAutocomplete;
	wxArrayString      m_tagAutocompleteOptions;
	wxArrayString      m_attrAutocompleteOptions;

	AttributeCreateFn m_fnCreateAttribute;
	bool              m_bAllowSubEntities;
	IModelProvider*   m_pModels;

	DECLARE_EVENT_TABLE();
};

#endif
