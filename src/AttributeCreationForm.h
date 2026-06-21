#ifndef ATTRIBUTE_CREATION_FORM_H
#define ATTRIBUTE_CREATION_FORM_H

#include "BaseForm.h"

#include <vector>

class IModelProvider;

/* ========================================================================= */
/* ========================= AttributeCreationForm ========================= */
/* ========================================================================= */
/* Modal dialog for creating an attribute (single-line name + value fields). */
class AttributeCreationForm : public BaseForm
{
public:
	AttributeCreationForm();
	explicit AttributeCreationForm(wxWindow* pParent, IModelProvider* pModels = NULL);

	wxString GetInputAttrName(void);
	wxString GetInputAttrValueAtIndex(int nIndex);
	int      GetNumInputAttrValues(void);

	void SetInputAttrName(const wxString& sName);
	void SetInputAttrValue(const wxString& sValue);

private:
	void OnAddValueBtn(wxCommandEvent& rEvent);
	void OnValueEnter(wxCommandEvent& rEvent);

	wxTextCtrl* CreateValueInput(const wxString& sInitial = wxEmptyString);
	void        AppendValueInput(const wxString& sInitial = wxEmptyString);
	void        AddValueRow();
	void        RefreshDialogLayout();

	wxTextCtrl*           m_pAttrNameInput;
	wxBoxSizer*           m_pValuesSizer;
	wxButton*             m_pAddValueBtn;
	std::vector<wxTextCtrl*> m_valueInputs;
	wxArrayString         m_tagAutocompleteOptions;

	DECLARE_EVENT_TABLE();
};

#endif
