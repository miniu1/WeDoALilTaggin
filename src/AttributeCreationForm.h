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

private:
	wxTextCtrl* m_pAttrNameInput;
	wxStyledTextCtrl* m_pAttrValuesInput;

	wxSizer* m_pDiagSizer;
	wxSizer* m_pAttrInputSizer;
	wxSizer* m_pButtonsSizer;
};

#endif
