#ifndef ATTRIBUTE_CREATION_FORM_H
#define ATTRIBUTE_CREATION_FORM_H

#include <wx/wx.h>

class wxStyledTextCtrl;

/* ========================================================================= */
/* ========================= AttributeCreationForm ========================= */
/* ========================================================================= */
/* Modal dialog for creating an attribute (name + multiline values). Method
   bodies live in AttributeCreationForm.cpp. */
class AttributeCreationForm : public wxDialog
{
public:
	AttributeCreationForm();
	AttributeCreationForm(wxWindow* pParent);

	wxString GetInputAttrName(void);
	wxString GetInputAttrValueAtIndex(int nIndex);
	int      GetNumInputAttrValues(void);

	/* Prefill the attribute-name field (e.g. with a name the user already
	   typed into a quick-input box before this form popped up). */
	void     SetInputAttrName(const wxString& sName);

	/* Prefill the values field (e.g. when the user typed "name:value"). */
	void     SetInputAttrValue(const wxString& sValue);

private:
	wxTextCtrl* m_pAttrNameInput;
	wxStyledTextCtrl* m_pAttrValuesInput;

	wxSizer* m_pDiagSizer;
	wxSizer* m_pAttrInputSizer;
	wxSizer* m_pButtonsSizer;
};

#endif
