#ifndef ENTITY_CREATION_FORM_H
#define ENTITY_CREATION_FORM_H

#include "Attribute.h"

#include <wx/wx.h>

#include <functional>
#include <vector>

/* ========================================================================= */
/* ========================== EntityCreationForm =========================== */
/* ========================================================================= */
/* Modal dialog for creating an entity (name + staged tags and attributes). */
class EntityCreationForm : public wxDialog
{
public:
	using AttributeCreateFn = std::function<PAttr(
		wxWindow*       pParent,
		const wxString& sPrefillName,
		const wxString& sPrefillValue)>;

	EntityCreationForm();
	explicit EntityCreationForm(wxWindow* pParent);

	void SetAttributeCreateHandler(AttributeCreateFn fnHandler);

	wxString GetInputEntityName(void) const;
	int      GetNumInputTags(void) const;
	wxString GetInputTagAtIndex(int nIndex) const;
	int      GetNumInputAttributes(void) const;
	PAttr    GetInputAttributeAtIndex(int nIndex) const;

	void SetInputEntityName(const wxString& sName);

private:
	void OnOk(wxCommandEvent& rEvent);
	void OnAddTagBtn(wxCommandEvent& rEvent);
	void OnTagEnter(wxCommandEvent& rEvent);
	void OnAddAttrBtn(wxCommandEvent& rEvent);
	void OnAttrEnter(wxCommandEvent& rEvent);
	void OnTagsListKeyDown(wxKeyEvent& rEvent);
	void OnAttrsListKeyDown(wxKeyEvent& rEvent);
	void OnShow(wxShowEvent& rEvent);

	void        AddStagedTag(const wxString& sTag);
	void        AddStagedAttribute(PAttr pAttr);
	void        OpenAttributeCreator(
		const wxString& sPrefillName,
		const wxString& sPrefillValue);
	void        RefreshTagsList();
	void        RefreshAttrsList();
	void        RefreshDialogLayout();
	PAttr       ResolveAttributeByDisplay(const wxString& sDisplay) const;
	wxString    FormatAttrDisplay(PAttr pAttr) const;
	static void ParseAttrNameValue(
		const wxString& sInput,
		wxString&       rName,
		wxString&       rValue);

	wxTextCtrl*  m_pEntityNameInput;
	wxListBox*   m_pTagsList;
	wxTextCtrl*  m_pTagInput;
	wxListBox*   m_pAttrsList;
	wxTextCtrl*  m_pAttrInput;

	std::vector<wxString> m_stagedTags;
	std::vector<PAttr>    m_stagedAttrs;

	wxArrayString      m_entityNameAutocomplete;
	wxArrayString      m_tagAutocompleteOptions;
	wxArrayString      m_attrAutocompleteOptions;

	AttributeCreateFn m_fnCreateAttribute;

	DECLARE_EVENT_TABLE();
};

#endif
