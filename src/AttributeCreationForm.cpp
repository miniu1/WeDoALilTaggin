#include "AttributeCreationForm.h"

#include <wx/bmpbuttn.h>
#include <wx/button.h>
#include <wx/image.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "Attribute.h"
#include "AttributeQuickInput.h"
#include "Models/ILocalizationModel.h"
#include "Models/IModelProvider.h"
#include "Tag.h"
#include "TagAutocompleteCompleter.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <set>

namespace {

const int ATTR_FORM_FIELD_WIDTH_PX = 280;

wxButton* MakeIconButton(
	wxWindow*       pParent,
	wxWindowID      nId,
	const wxString& sIconPath,
	const wxString& sFallbackLabel)
{
	wxImage iconImage(sIconPath, wxBITMAP_TYPE_PNG);
	if (iconImage.IsOk())
	{
		const int nIcon = UI_FORM_ICON_SIZE_PX;
		iconImage.Rescale(nIcon, nIcon, wxIMAGE_QUALITY_HIGH);
		return new wxBitmapButton(
			pParent, nId, wxBitmap(iconImage),
			wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	}
	return new wxButton(
		pParent, nId, sFallbackLabel,
		wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
}

} /* anonymous namespace */

BEGIN_EVENT_TABLE(AttributeCreationForm, BaseForm)
	EVT_BUTTON(GUI_ID_ATTR_ADD_VALUE_BTN, AttributeCreationForm::OnAddValueBtn)
	EVT_BUTTON(wxID_OK, AttributeCreationForm::OnOk)
	EVT_TEXT_ENTER(GUI_ID_ATTR_NAME_INPUT, AttributeCreationForm::OnNameEnter)
END_EVENT_TABLE()

AttributeCreationForm::AttributeCreationForm() : AttributeCreationForm(NULL, NULL)
{
}

AttributeCreationForm::AttributeCreationForm(wxWindow* pParent, IModelProvider* pModels)
	: BaseForm(pParent, pModels, wxID_ANY, wxEmptyString),
	  m_pNameLabel(NULL),
	  m_pValuesLabel(NULL),
	  m_pAttrNameInput(NULL),
	  m_pValuesSizer(NULL),
	  m_pAddValueBtn(NULL),
	  m_languageListenerId(0)
{
	wxArrayString attrAutocompleteOptions;
	std::set<wxString> seenAttrNames;
	if (NULL != Models())
	{
		const std::vector<PAttr>& rAttrs = Models()->Tags().AllAttributes();
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			const PAttr pAttr = rAttrs.at(i);
			if (NULL == pAttr || NULL == pAttr->getName())
			{
				continue;
			}
			const wxString sName = pAttr->getName()->getName();
			if (!sName.IsEmpty() && seenAttrNames.insert(sName).second)
			{
				attrAutocompleteOptions.Add(sName);
			}
		}
	}
	attrAutocompleteOptions.Sort();

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	m_pNameLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pRoot->Add(m_pNameLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pAttrNameInput = new wxTextCtrl(
		this,
		GUI_ID_ATTR_NAME_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(ATTR_FORM_FIELD_WIDTH_PX, -1),
		wxTE_PROCESS_ENTER);
	if (!attrAutocompleteOptions.IsEmpty())
	{
		m_pAttrNameInput->AutoComplete(attrAutocompleteOptions);
	}
	pRoot->Add(m_pAttrNameInput, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pValuesLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pRoot->Add(m_pValuesLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pValuesSizer = new wxBoxSizer(wxVERTICAL);
	AppendValueInput();
	pRoot->Add(m_pValuesSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pAddValueBtn = MakeIconButton(
		this, GUI_ID_ATTR_ADD_VALUE_BTN, wxT("icons/add.png"), wxT("+"));
	pRoot->Add(m_pAddValueBtn, 0, wxALIGN_LEFT | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	wxSizer* const pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);
	pRoot->Add(pButtonsSizer, 0, wxALIGN_RIGHT | wxALL, UI_FORM_MARGIN_PX);

	SetSizer(pRoot);
	Bind(wxEVT_CHAR_HOOK, &AttributeCreationForm::OnCharHook, this);
	Bind(wxEVT_SHOW, &AttributeCreationForm::OnShow, this);
	RefreshDialogLayout();

	m_languageListenerId = Loc().AddLanguageChangedListener(
		[this]() { UpdateLabels(); });
	UpdateLabels();
}

AttributeCreationForm::~AttributeCreationForm()
{
	if (0 != m_languageListenerId)
	{
		Loc().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
}

void AttributeCreationForm::UpdateLabels()
{
	const ILocalizationModel& loc = Loc();
	SetTitle(loc.GetString(STRING_ID::STR_ATTR_CREATION_TITLE));
	if (NULL != m_pNameLabel)
	{
		m_pNameLabel->SetLabel(
			loc.GetString(STRING_ID::STR_ATTR_CREATION_NAME_LABEL));
	}
	if (NULL != m_pAttrNameInput)
	{
		m_pAttrNameInput->SetHint(
			loc.GetString(STRING_ID::STR_ATTR_CREATION_NAME_PLACEHOLDER));
	}
	if (NULL != m_pValuesLabel)
	{
		m_pValuesLabel->SetLabel(
			loc.GetString(STRING_ID::STR_ATTR_CREATION_VALUES_LABEL));
	}
	if (NULL != m_pAddValueBtn)
	{
		m_pAddValueBtn->SetToolTip(
			loc.GetString(STRING_ID::STR_ATTR_CREATION_ADD_VALUE_TOOLTIP));
	}
	const wxString sValueHint =
		loc.GetString(STRING_ID::STR_ATTR_CREATION_VALUE_PLACEHOLDER);
	for (size_t i = 0; i < m_valueInputs.size(); ++i)
	{
		if (NULL != m_valueInputs[i])
		{
			m_valueInputs[i]->SetHint(sValueHint);
		}
	}
}

void AttributeCreationForm::OnShow(wxShowEvent& rEvent)
{
	if (rEvent.IsShown())
	{
		CallAfter([this]() { FocusInitialField(); });
	}
	rEvent.Skip();
}

void AttributeCreationForm::FocusInitialField()
{
	/* Name already filled (name-only quick input) -> start on the value
	   field. Empty form (the + button) -> start on the name field. */
	if (!GetInputAttrName().IsEmpty()
		&& !m_valueInputs.empty()
		&& NULL != m_valueInputs.front())
	{
		m_valueInputs.front()->SetFocus();
	}
	else if (NULL != m_pAttrNameInput)
	{
		m_pAttrNameInput->SetFocus();
	}
}

void AttributeCreationForm::RefreshTabOrder()
{
	if (NULL == m_pAttrNameInput)
	{
		return;
	}

	wxWindow* pPrev = m_pAttrNameInput;
	for (size_t i = 0; i < m_valueInputs.size(); ++i)
	{
		if (NULL != m_valueInputs[i])
		{
			m_valueInputs[i]->MoveAfterInTabOrder(pPrev);
			pPrev = m_valueInputs[i];
		}
	}
	if (NULL != m_pAddValueBtn)
	{
		m_pAddValueBtn->MoveAfterInTabOrder(pPrev);
	}
}

void AttributeCreationForm::OnCharHook(wxKeyEvent& rEvent)
{
	if (WXK_TAB != rEvent.GetKeyCode())
	{
		rEvent.Skip();
		return;
	}

	wxWindow* const pFocus = wxWindow::FindFocus();
	if (NULL == pFocus)
	{
		rEvent.Skip();
		return;
	}

	if (pFocus == m_pAttrNameInput)
	{
		if (!rEvent.ShiftDown() && !m_valueInputs.empty())
		{
			m_valueInputs.front()->SetFocus();
			return;
		}
		rEvent.Skip();
		return;
	}

	wxTextCtrl* const pCurrent = wxDynamicCast(pFocus, wxTextCtrl);
	if (NULL == pCurrent)
	{
		rEvent.Skip();
		return;
	}

	int nIndex = -1;
	for (size_t i = 0; i < m_valueInputs.size(); ++i)
	{
		if (m_valueInputs[i] == pCurrent)
		{
			nIndex = static_cast<int>(i);
			break;
		}
	}
	if (nIndex < 0)
	{
		rEvent.Skip();
		return;
	}

	if (rEvent.ShiftDown())
	{
		if (0 == nIndex && NULL != m_pAttrNameInput)
		{
			m_pAttrNameInput->SetFocus();
		}
		else if (nIndex > 0)
		{
			m_valueInputs.at(static_cast<size_t>(nIndex - 1))->SetFocus();
		}
		return;
	}

	if (nIndex + 1 < (int)m_valueInputs.size())
	{
		m_valueInputs.at(static_cast<size_t>(nIndex + 1))->SetFocus();
	}
	else if (NULL != m_pAddValueBtn)
	{
		m_pAddValueBtn->SetFocus();
	}
	else
	{
		rEvent.Skip();
	}
}

wxTextCtrl* AttributeCreationForm::CreateValueInput(const wxString& sInitial)
{
	wxTextCtrl* const pInput = new wxTextCtrl(
		this,
		wxID_ANY,
		sInitial,
		wxDefaultPosition,
		wxSize(ATTR_FORM_FIELD_WIDTH_PX, -1),
		wxTE_PROCESS_ENTER);
	pInput->SetHint(
		Loc().GetString(STRING_ID::STR_ATTR_CREATION_VALUE_PLACEHOLDER));
	if (NULL != Models())
	{
		BindTagAutocomplete(pInput, &Models()->Tags());
	}
	pInput->Bind(wxEVT_TEXT_ENTER, &AttributeCreationForm::OnValueEnter, this);
	return pInput;
}

void AttributeCreationForm::AppendValueInput(const wxString& sInitial)
{
	wxTextCtrl* const pInput = CreateValueInput(sInitial);
	m_valueInputs.push_back(pInput);

	const int nInsertPos = m_pValuesSizer->GetItemCount();
	m_pValuesSizer->Insert(nInsertPos, pInput, 0, wxEXPAND | wxBOTTOM, UI_FORM_INPUT_BUTTON_GAP_PX);
}

void AttributeCreationForm::OnAddValueBtn(wxCommandEvent& /*rEvent*/)
{
	AddValueRow();
}

void AttributeCreationForm::OnOk(wxCommandEvent& /*rEvent*/)
{
	ApplyCompactSyntaxFromNameField();
	TrySubmit();
}

void AttributeCreationForm::OnNameEnter(wxCommandEvent& /*rEvent*/)
{
	ApplyCompactSyntaxFromNameField();
	if (TrySubmit())
	{
	}
	else if (!m_valueInputs.empty() && NULL != m_valueInputs.front())
	{
		m_valueInputs.front()->SetFocus();
	}
}

void AttributeCreationForm::OnValueEnter(wxCommandEvent& rEvent)
{
	wxTextCtrl* const pInput = wxDynamicCast(rEvent.GetEventObject(), wxTextCtrl);
	if (NULL == pInput)
	{
		return;
	}

	wxString sValue = pInput->GetValue();
	sValue.Trim(true);
	sValue.Trim(false);
	if (sValue.IsEmpty())
	{
		return;
	}

	if (TrySubmit())
	{
	}
	else if (NULL != m_pAttrNameInput)
	{
		m_pAttrNameInput->SetFocus();
	}
}

void AttributeCreationForm::ApplyCompactSyntaxFromNameField()
{
	if (NULL == m_pAttrNameInput)
	{
		return;
	}

	AttributeQuickInput parsed;
	if (!AttributeQuickInputParse::Parse(
			m_pAttrNameInput->GetValue().ToStdString(),
			parsed))
	{
		return;
	}

	SetInputAttrName(wxString(parsed.sName.c_str(), wxConvUTF8));
	if (parsed.values.empty())
	{
		return;
	}

	if (m_valueInputs.empty())
	{
		AppendValueInput(wxString(parsed.values[0].c_str(), wxConvUTF8));
	}
	else if (NULL != m_valueInputs[0])
	{
		m_valueInputs[0]->SetValue(wxString(parsed.values[0].c_str(), wxConvUTF8));
	}

	for (size_t i = 1; i < parsed.values.size(); ++i)
	{
		const wxString sValue(parsed.values[i].c_str(), wxConvUTF8);
		if (i < m_valueInputs.size() && NULL != m_valueInputs[i])
		{
			m_valueInputs[i]->SetValue(sValue);
		}
		else
		{
			AppendValueInput(sValue);
		}
	}
	RefreshDialogLayout();
}

bool AttributeCreationForm::TrySubmit()
{
	bool bSubmitted = false;
	if (GetInputAttrName().IsEmpty())
	{
	}
	else if (0 == GetNumInputAttrValues())
	{
	}
	else
	{
		EndModal(wxID_OK);
		bSubmitted = true;
	}
	return bSubmitted;
}

void AttributeCreationForm::AddValueRow()
{
	AppendValueInput();
	RefreshDialogLayout();
	m_valueInputs.back()->SetFocus();
}

void AttributeCreationForm::RefreshDialogLayout()
{
	RefreshTabOrder();
	Layout();
	Fit();
}

wxString AttributeCreationForm::GetInputAttrName(void)
{
	if (NULL == m_pAttrNameInput)
	{
		return wxString();
	}
	return m_pAttrNameInput->GetValue().Trim();
}

wxString AttributeCreationForm::GetInputAttrValueAtIndex(int nIndex)
{
	if (nIndex < 0)
	{
		return wxString();
	}

	int nSeen = 0;
	for (size_t i = 0; i < m_valueInputs.size(); ++i)
	{
		const wxString sValue = m_valueInputs[i]->GetValue().Trim();
		if (sValue.IsEmpty())
		{
			continue;
		}
		if (nSeen == nIndex)
		{
			return sValue;
		}
		++nSeen;
	}
	return wxString();
}

int AttributeCreationForm::GetNumInputAttrValues(void)
{
	int nCount = 0;
	for (size_t i = 0; i < m_valueInputs.size(); ++i)
	{
		if (!m_valueInputs[i]->GetValue().Trim().IsEmpty())
		{
			++nCount;
		}
	}
	return nCount;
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
	if (m_valueInputs.empty())
	{
		AppendValueInput(sValue);
		RefreshDialogLayout();
		return;
	}
	m_valueInputs[0]->SetValue(sValue);
}
