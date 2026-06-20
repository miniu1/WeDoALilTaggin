#ifndef ATTRIBUTE_CREATION_FORM_H
#define ATTRIBUTE_CREATION_FORM_H

#include <wx/wx.h>

#include <vector>

#include "Localization.h"

/* ========================================================================= */
/* ========================= AttributeCreationForm ========================= */
/* ========================================================================= */
/* Modal dialog for creating an attribute (single-line name + value fields). */
class AttributeCreationForm : public wxDialog
{
public:
	AttributeCreationForm();
	explicit AttributeCreationForm(wxWindow* pParent);
	~AttributeCreationForm();

	wxString GetInputAttrName(void);
	wxString GetInputAttrValueAtIndex(int nIndex);
	int      GetNumInputAttrValues(void);

	void SetInputAttrName(const wxString& sName);
	void SetInputAttrValue(const wxString& sValue);

private:
	void UpdateLabels();
	void OnAddValueBtn(wxCommandEvent& rEvent);
	void OnValueEnter(wxCommandEvent& rEvent);
	void OnCharHook(wxKeyEvent& rEvent);
	void OnShow(wxShowEvent& rEvent);

	wxTextCtrl* CreateValueInput(const wxString& sInitial = wxEmptyString);
	void        AppendValueInput(const wxString& sInitial = wxEmptyString);
	void        AddValueRow();
	void        RefreshTabOrder();
	void        RefreshDialogLayout();

	wxStaticText*         m_pNameLabel;
	wxStaticText*         m_pValuesLabel;
	wxTextCtrl*           m_pAttrNameInput;
	wxBoxSizer*           m_pValuesSizer;
	wxButton*             m_pAddValueBtn;
	std::vector<wxTextCtrl*> m_valueInputs;
	wxArrayString         m_tagAutocompleteOptions;
	LanguageListenerId    m_languageListenerId;

	DECLARE_EVENT_TABLE();
};

#endif
