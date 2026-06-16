#include "AttributeCreationForm.h"

#include <wx/sizer.h>
#include <wx/stc/stc.h>

#include "Localization.h"
#include "TagManager.h"
#include "UiIds.h"

AttributeCreationForm::AttributeCreationForm() : AttributeCreationForm(NULL)
{
}

AttributeCreationForm::AttributeCreationForm(wxWindow* pParent)
	: wxDialog(pParent, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_ATTR_CREATION_TITLE))
{
	m_pAttrNameInput = new wxTextCtrl(this, GUI_ID_ATTR_NAME_INPUT,
		Localization::instance().GetString(STRING_ID::STR_ATTR_CREATION_NAME_PLACEHOLDER));
	m_pAttrValuesInput = new wxStyledTextCtrl(
		this,
		GUI_ID_ATTR_VALUES_INPUT,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_MULTILINE);

	wxArrayString options;
	// TODO: ideally the ui views don't need to know about the TagManager directly
	for (int i = 0; i < (int)TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pAttrValuesInput->AutoComplete(options);

	m_pDiagSizer = new wxBoxSizer(wxVERTICAL);
	m_pAttrInputSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pAttrInputSizer->Add(m_pAttrNameInput, 1, wxGROW | wxLEFT | wxTOP | wxBOTTOM, 10);
	m_pAttrInputSizer->Add(m_pAttrValuesInput, 1, wxGROW | wxRIGHT | wxTOP | wxBOTTOM, 10);

	m_pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);

	m_pDiagSizer->Add(m_pAttrInputSizer, 1, wxALIGN_CENTER);
	m_pDiagSizer->Add(m_pButtonsSizer, 1, wxALIGN_RIGHT);

	SetSizer(m_pDiagSizer);
}

wxString AttributeCreationForm::GetInputAttrName(void)
{
	wxString attrNameRet;

	if (NULL != m_pAttrNameInput)
	{
		attrNameRet = m_pAttrNameInput->GetValue();
	}

	return attrNameRet;
}

wxString AttributeCreationForm::GetInputAttrValueAtIndex(int nIndex)
{
	wxString attrValRet;

	if ((NULL != m_pAttrValuesInput) && (nIndex >= 0) && (nIndex < m_pAttrValuesInput->GetNumberOfLines()))
	{
		attrValRet = m_pAttrValuesInput->GetLineText(nIndex);
	}

	return attrValRet;
}

int AttributeCreationForm::GetNumInputAttrValues(void)
{
	int nNumAttrsRet = -1;

	if (NULL != m_pAttrValuesInput)
	{
		nNumAttrsRet = m_pAttrValuesInput->GetNumberOfLines();
	}

	return nNumAttrsRet;
}

void AttributeCreationForm::SetInputAttrName(const wxString& sName)
{
	if (NULL != m_pAttrNameInput)
	{
		m_pAttrNameInput->SetValue(sName);
	}
}

void AttributeCreationForm::SetInputAttrValue(const wxString& sValue)
{
	if (NULL != m_pAttrValuesInput)
	{
		m_pAttrValuesInput->SetText(sValue);
	}
}
