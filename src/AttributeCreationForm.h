#ifndef ATTRIBUTE_CREATION_FORM_H
#define ATTRIBUTE_CREATION_FORM_H

#include "BaseForm.h"

#include <vector>

class IModelProvider;

/* ========================================================================= */
/* ========================= AttributeCreationForm ========================= */
/* ========================================================================= */
/* Modal dialog for creating an attribute. Supports compact "name: value"
   quick input: Enter (or OK) with a complete name and at least one value
   submits the dialog, matching TagCreationForm. Extra value rows are added
   with the + button. */
class AttributeCreationForm : public BaseForm
{
public:
	AttributeCreationForm();
	explicit AttributeCreationForm(wxWindow* pParent, IModelProvider* pModels = NULL);
	~AttributeCreationForm();

	wxString GetInputAttrName(void);
	wxString GetInputAttrValueAtIndex(int nIndex);
	int      GetNumInputAttrValues(void);

	void SetInputAttrName(const wxString& sName);
	void SetInputAttrValue(const wxString& sValue);

private:
	void UpdateLabels();
	void OnAddValueBtn(wxCommandEvent& rEvent);
	void OnOk(wxCommandEvent& rEvent);
	void OnNameEnter(wxCommandEvent& rEvent);
	void OnValueEnter(wxCommandEvent& rEvent);
	void OnCharHook(wxKeyEvent& rEvent);
	void OnShow(wxShowEvent& rEvent);
	void FocusInitialField();

	wxTextCtrl* CreateValueInput(const wxString& sInitial = wxEmptyString);
	void        AppendValueInput(const wxString& sInitial = wxEmptyString);
	void        AddValueRow();
	void        RefreshTabOrder();
	void        RefreshDialogLayout();
	void        ApplyCompactSyntaxFromNameField();
	bool        TrySubmit();

	wxStaticText*         m_pNameLabel;
	wxStaticText*         m_pValuesLabel;
	wxTextCtrl*           m_pAttrNameInput;
	wxBoxSizer*           m_pValuesSizer;
	wxButton*             m_pAddValueBtn;
	std::vector<wxTextCtrl*> m_valueInputs;
	LanguageListenerId    m_languageListenerId;

	DECLARE_EVENT_TABLE();
};

#endif
