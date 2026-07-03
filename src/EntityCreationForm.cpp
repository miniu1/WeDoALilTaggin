#include "EntityCreationForm.h"

#include "Entity.h"

#include <wx/bmpbuttn.h>
#include <wx/button.h>
#include <wx/image.h>
#include <wx/listbox.h>
#include <wx/log.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "Localization.h"
#include "Models/IModelProvider.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <set>

namespace {

const int ENTITY_FORM_FIELD_WIDTH_PX = 320;
const int ENTITY_FORM_LIST_HEIGHT_PX = 72;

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

BEGIN_EVENT_TABLE(EntityCreationForm, ThemedDialog)
	EVT_BUTTON(wxID_OK, EntityCreationForm::OnOk)
	EVT_BUTTON(GUI_ID_ENTITY_ADD_TAG_BTN, EntityCreationForm::OnAddTagBtn)
	EVT_BUTTON(GUI_ID_ENTITY_ADD_ATTR_BTN, EntityCreationForm::OnAddAttrBtn)
	EVT_BUTTON(GUI_ID_ENTITY_ADD_SUB_ENTITY_BTN, EntityCreationForm::OnAddSubEntityBtn)
END_EVENT_TABLE()

EntityCreationForm::EntityCreationForm() : EntityCreationForm(NULL, NULL)
{
}

EntityCreationForm::EntityCreationForm(wxWindow* pParent, IModelProvider* pModels)
	: ThemedDialog(pParent, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_ENTITY_CREATION_TITLE)),
	  m_pEntityNameInput(NULL),
	  m_pTagsList(NULL),
	  m_pTagInput(NULL),
	  m_pAttrsList(NULL),
	  m_pAttrInput(NULL),
	  m_pSubsLabel(NULL),
	  m_pSubsList(NULL),
	  m_bAllowSubEntities(true),
	  m_pModels(pModels)
{
	const Localization& loc = Localization::instance();

	if (NULL != m_pModels)
	{
		std::set<wxString> seenEntityNames;
		const std::vector<PEntity>& rEntities = m_pModels->Tags().AllEntities();
		for (size_t i = 0; i < rEntities.size(); ++i)
		{
			const PEntity pEntity = rEntities.at(i);
			if (NULL == pEntity)
			{
				continue;
			}
			const wxString sName = wxString::FromUTF8(pEntity->GetName().c_str());
			if (!sName.IsEmpty() && seenEntityNames.insert(sName).second)
			{
				m_entityNameAutocomplete.Add(sName);
			}
		}
		m_entityNameAutocomplete.Sort();

		const std::vector<std::string> tagNames =
			m_pModels->Tags().TagNamesForAutocomplete();
		for (size_t i = 0; i < tagNames.size(); ++i)
		{
			m_tagAutocompleteOptions.Add(tagNames[i]);
		}

		std::set<wxString> seenAttrDisplays;
		const std::vector<PAttr>& rAttrs = m_pModels->Tags().AllAttributes();
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			const wxString sDisplay = FormatAttrDisplay(rAttrs.at(i));
			if (!sDisplay.IsEmpty() && seenAttrDisplays.insert(sDisplay).second)
			{
				m_attrAutocompleteOptions.Add(sDisplay);
			}
		}
		m_attrAutocompleteOptions.Sort();
	}
	else
	{
		wxLogWarning(
			"EntityCreationForm: IModelProvider not set; autocomplete lists will be empty.");
	}

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	wxStaticText* const pNameLabel = new wxStaticText(
		this, wxID_ANY,
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_NAME_LABEL));
	pRoot->Add(pNameLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pEntityNameInput = new wxTextCtrl(
		this,
		GUI_ID_ENTITY_NAME_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(ENTITY_FORM_FIELD_WIDTH_PX, -1),
		wxTE_PROCESS_ENTER);
	m_pEntityNameInput->SetHint(
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_NAME_PLACEHOLDER));
	if (!m_entityNameAutocomplete.IsEmpty())
	{
		m_pEntityNameInput->AutoComplete(m_entityNameAutocomplete);
	}
	pRoot->Add(m_pEntityNameInput, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	wxStaticText* const pTagsLabel = new wxStaticText(
		this, wxID_ANY,
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_TAGS_LABEL));
	pRoot->Add(pTagsLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pTagsList = new wxListBox(
		this, wxID_ANY, wxDefaultPosition, wxSize(ENTITY_FORM_FIELD_WIDTH_PX, ENTITY_FORM_LIST_HEIGHT_PX));
	pRoot->Add(m_pTagsList, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);
	m_pTagsList->Bind(wxEVT_KEY_DOWN, &EntityCreationForm::OnTagsListKeyDown, this);

	wxBoxSizer* const pTagRow = new wxBoxSizer(wxHORIZONTAL);
	m_pTagInput = new wxTextCtrl(
		this,
		GUI_ID_ENTITY_TAG_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	m_pTagInput->SetHint(
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_TAG_PLACEHOLDER));
	if (!m_tagAutocompleteOptions.IsEmpty())
	{
		m_pTagInput->AutoComplete(m_tagAutocompleteOptions);
	}
	m_pTagInput->Bind(wxEVT_TEXT_ENTER, &EntityCreationForm::OnTagEnter, this);

	wxButton* const pAddTagBtn = MakeIconButton(
		this, GUI_ID_ENTITY_ADD_TAG_BTN, wxT("icons/add.png"), wxT("+"));
	pAddTagBtn->SetToolTip(loc.GetString(STRING_ID::STR_TAG_ADD_TOOLTIP));

	pTagRow->Add(m_pTagInput, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_INPUT_BUTTON_GAP_PX);
	pTagRow->Add(pAddTagBtn, 0, wxALIGN_CENTER_VERTICAL);
	pRoot->Add(pTagRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	wxStaticText* const pAttrsLabel = new wxStaticText(
		this, wxID_ANY,
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_ATTRS_LABEL));
	pRoot->Add(pAttrsLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pAttrsList = new wxListBox(
		this, wxID_ANY, wxDefaultPosition, wxSize(ENTITY_FORM_FIELD_WIDTH_PX, ENTITY_FORM_LIST_HEIGHT_PX));
	pRoot->Add(m_pAttrsList, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);
	m_pAttrsList->Bind(wxEVT_KEY_DOWN, &EntityCreationForm::OnAttrsListKeyDown, this);

	wxBoxSizer* const pAttrRow = new wxBoxSizer(wxHORIZONTAL);
	m_pAttrInput = new wxTextCtrl(
		this,
		GUI_ID_ENTITY_ATTR_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	m_pAttrInput->SetHint(
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_ATTR_PLACEHOLDER));
	if (!m_attrAutocompleteOptions.IsEmpty())
	{
		m_pAttrInput->AutoComplete(m_attrAutocompleteOptions);
	}
	m_pAttrInput->Bind(wxEVT_TEXT_ENTER, &EntityCreationForm::OnAttrEnter, this);

	wxButton* const pAddAttrBtn = MakeIconButton(
		this, GUI_ID_ENTITY_ADD_ATTR_BTN, wxT("icons/add.png"), wxT("+"));
	pAddAttrBtn->SetToolTip(loc.GetString(STRING_ID::STR_ATTR_ADD_TOOLTIP));

	pAttrRow->Add(m_pAttrInput, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_INPUT_BUTTON_GAP_PX);
	pAttrRow->Add(pAddAttrBtn, 0, wxALIGN_CENTER_VERTICAL);
	pRoot->Add(pAttrRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pSubsLabel = new wxStaticText(
		this, wxID_ANY,
		loc.GetString(STRING_ID::STR_ENTITY_CREATION_SUBENTITIES_LABEL));
	pRoot->Add(m_pSubsLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	m_pSubsList = new wxListBox(
		this, wxID_ANY, wxDefaultPosition, wxSize(ENTITY_FORM_FIELD_WIDTH_PX, ENTITY_FORM_LIST_HEIGHT_PX));
	pRoot->Add(m_pSubsList, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);
	m_pSubsList->Bind(wxEVT_KEY_DOWN, &EntityCreationForm::OnSubsListKeyDown, this);

	wxBoxSizer* const pSubRow = new wxBoxSizer(wxHORIZONTAL);
	wxButton* const pAddSubBtn = MakeIconButton(
		this, GUI_ID_ENTITY_ADD_SUB_ENTITY_BTN, wxT("icons/add.png"), wxT("+"));
	pAddSubBtn->SetToolTip(loc.GetString(STRING_ID::STR_ENTITY_ADD_TOOLTIP));
	pSubRow->AddStretchSpacer(1);
	pSubRow->Add(pAddSubBtn, 0, wxALIGN_CENTER_VERTICAL);
	pRoot->Add(pSubRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);

	wxSizer* const pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);
	pRoot->Add(pButtonsSizer, 0, wxALIGN_RIGHT | wxALL, UI_FORM_MARGIN_PX);

	SetSizer(pRoot);
	Bind(wxEVT_SHOW, &EntityCreationForm::OnShow, this);
	RefreshDialogLayout();
}

void EntityCreationForm::OnShow(wxShowEvent& rEvent)
{
	if (rEvent.IsShown() && NULL != m_pEntityNameInput)
	{
		CallAfter([this]() {
			if (NULL != m_pEntityNameInput)
			{
				m_pEntityNameInput->SetFocus();
			}
		});
	}
	rEvent.Skip();
}

void EntityCreationForm::SetAttributeCreateHandler(AttributeCreateFn fnHandler)
{
	m_fnCreateAttribute = fnHandler;
}

void EntityCreationForm::SetAllowSubEntities(bool bAllow)
{
	m_bAllowSubEntities = bAllow;
	if (NULL != m_pSubsLabel)
	{
		m_pSubsLabel->Show(bAllow);
	}
	if (NULL != m_pSubsList)
	{
		m_pSubsList->Show(bAllow);
	}
	wxWindow* const pAddSubBtn = FindWindow(GUI_ID_ENTITY_ADD_SUB_ENTITY_BTN);
	if (NULL != pAddSubBtn)
	{
		pAddSubBtn->Show(bAllow);
	}
	RefreshDialogLayout();
}

void EntityCreationForm::OnOk(wxCommandEvent& rEvent)
{
	const wxString sName = GetInputEntityName();
	if (sName.IsEmpty())
	{
		wxLogWarning(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_EMPTY_NAME));
		return;
	}
	rEvent.Skip();
}

void EntityCreationForm::AddStagedTag(const wxString& sTag)
{
	wxString sTrimmed = sTag;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	for (size_t i = 0; i < m_stagedTags.size(); ++i)
	{
		if (m_stagedTags[i].IsSameAs(sTrimmed, false))
		{
			return;
		}
	}

	m_stagedTags.push_back(sTrimmed);
	RefreshTagsList();
}

void EntityCreationForm::AddStagedAttribute(PAttr pAttr)
{
	if (NULL == pAttr)
	{
		return;
	}

	const wxString sDisplay = FormatAttrDisplay(pAttr);
	for (size_t i = 0; i < m_stagedAttrs.size(); ++i)
	{
		if (FormatAttrDisplay(m_stagedAttrs[i]) == sDisplay)
		{
			return;
		}
	}

	m_stagedAttrs.push_back(pAttr);
	RefreshAttrsList();
}

void EntityCreationForm::AddStagedSubEntity(
	const EntityCreationSubEntityInput& sub)
{
	if (sub.name.IsEmpty())
	{
		return;
	}

	for (size_t i = 0; i < m_stagedSubEntities.size(); ++i)
	{
		if (m_stagedSubEntities[i].name.IsSameAs(sub.name, false))
		{
			return;
		}
	}

	m_stagedSubEntities.push_back(sub);
	RefreshSubsList();
}

void EntityCreationForm::RefreshTagsList()
{
	if (NULL == m_pTagsList)
	{
		return;
	}
	m_pTagsList->Clear();
	for (size_t i = 0; i < m_stagedTags.size(); ++i)
	{
		m_pTagsList->Append(m_stagedTags[i]);
	}
}

void EntityCreationForm::RefreshAttrsList()
{
	if (NULL == m_pAttrsList)
	{
		return;
	}
	m_pAttrsList->Clear();
	for (size_t i = 0; i < m_stagedAttrs.size(); ++i)
	{
		m_pAttrsList->Append(FormatAttrDisplay(m_stagedAttrs[i]));
	}
}

void EntityCreationForm::RefreshSubsList()
{
	if (NULL == m_pSubsList)
	{
		return;
	}
	m_pSubsList->Clear();
	for (size_t i = 0; i < m_stagedSubEntities.size(); ++i)
	{
		m_pSubsList->Append(m_stagedSubEntities[i].name);
	}
}

void EntityCreationForm::RefreshDialogLayout()
{
	Layout();
	Fit();
}

wxString EntityCreationForm::FormatAttrDisplay(PAttr pAttr) const
{
	if (NULL == pAttr || NULL == pAttr->getName())
	{
		return wxEmptyString;
	}

	wxString sDisplay = pAttr->getName()->getName() + wxT(" : ");
	const std::vector<PTag>& vals = pAttr->getVals();
	for (size_t i = 0; i < vals.size(); ++i)
	{
		if (NULL != vals.at(i))
		{
			sDisplay += vals.at(i)->getName();
		}
		if (i + 1 < vals.size())
		{
			sDisplay += wxT(", ");
		}
	}
	return sDisplay;
}

PAttr EntityCreationForm::ResolveAttributeByDisplay(const wxString& sDisplay) const
{
	if (NULL == m_pModels)
	{
		return NULL;
	}

	const std::vector<PAttr>& rAttrs = m_pModels->Tags().AllAttributes();
	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		const PAttr pAttr = rAttrs.at(i);
		if (NULL != pAttr && FormatAttrDisplay(pAttr) == sDisplay)
		{
			return pAttr;
		}
	}
	return NULL;
}

void EntityCreationForm::ParseAttrNameValue(
	const wxString& sInput,
	wxString&       rName,
	wxString&       rValue)
{
	rName = sInput;
	rValue.Clear();

	const int nColon = sInput.Find(':');
	if (wxNOT_FOUND == nColon)
	{
		rName.Trim(true);
		rName.Trim(false);
		return;
	}

	rName = sInput.Left(nColon);
	rValue = sInput.Mid(nColon + 1);
	rName.Trim(true);
	rName.Trim(false);
	rValue.Trim(true);
	rValue.Trim(false);
}

void EntityCreationForm::OnAddTagBtn(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pTagInput)
	{
		return;
	}
	AddStagedTag(m_pTagInput->GetValue());
	m_pTagInput->Clear();
	m_pTagInput->SetFocus();
}

void EntityCreationForm::OnTagEnter(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pTagInput || m_pTagInput->GetValue().Trim().IsEmpty())
	{
		return;
	}
	AddStagedTag(m_pTagInput->GetValue());
	m_pTagInput->Clear();
	m_pTagInput->SetFocus();
}

void EntityCreationForm::OpenAttributeCreator(
	const wxString& sPrefillName,
	const wxString& sPrefillValue)
{
	if (!m_fnCreateAttribute)
	{
		return;
	}
	PAttr const pAttr = m_fnCreateAttribute(this, sPrefillName, sPrefillValue);
	AddStagedAttribute(pAttr);
	if (NULL != m_pAttrInput)
	{
		m_pAttrInput->Clear();
		m_pAttrInput->SetFocus();
	}
}

void EntityCreationForm::OnAddAttrBtn(wxCommandEvent& /*rEvent*/)
{
	OpenAttributeCreator(wxEmptyString, wxEmptyString);
}

void EntityCreationForm::OnAttrEnter(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pAttrInput)
	{
		return;
	}

	wxString sTrimmed = m_pAttrInput->GetValue();
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	PAttr const pExisting = ResolveAttributeByDisplay(sTrimmed);
	if (NULL != pExisting)
	{
		AddStagedAttribute(pExisting);
		m_pAttrInput->Clear();
		m_pAttrInput->SetFocus();
		return;
	}

	wxString sName;
	wxString sValue;
	ParseAttrNameValue(sTrimmed, sName, sValue);
	OpenAttributeCreator(sName, sValue);
}

// TODO: this function is also defined in the FileEntitiesPanelController.cpp file, should consolidate
EntityCreationSubEntityInput EntityCreationForm::CollectSubEntityFromForm(
	EntityCreationForm& rForm)
{
	EntityCreationSubEntityInput sub;
	sub.name = rForm.GetInputEntityName();

	for (int i = 0; i < rForm.GetNumInputTags(); ++i)
	{
		sub.tags.push_back(rForm.GetInputTagAtIndex(i));
	}
	for (int i = 0; i < rForm.GetNumInputAttributes(); ++i)
	{
		PAttr const pAttr = rForm.GetInputAttributeAtIndex(i);
		if (NULL != pAttr)
		{
			sub.attributes.push_back(pAttr);
		}
	}
	for (int i = 0; i < rForm.GetNumInputSubEntities(); ++i)
	{
		sub.subEntities.push_back(rForm.GetInputSubEntityAtIndex(i));
	}
	return sub;
}

void EntityCreationForm::OnAddSubEntityBtn(wxCommandEvent& /*rEvent*/)
{
	if (!m_bAllowSubEntities)
	{
		return;
	}

	EntityCreationForm subForm(this, m_pModels);
	subForm.SetTitle(
		Localization::instance().GetString(
			STRING_ID::STR_ENTITY_CREATION_SUB_TITLE));
	// TODO: may want to consider allowing recursive sub entity creation
	subForm.SetAllowSubEntities(false);
	subForm.SetAttributeCreateHandler(m_fnCreateAttribute);

	if (wxID_OK == subForm.ShowModal())
	{
		AddStagedSubEntity(CollectSubEntityFromForm(subForm));
	}
}

void EntityCreationForm::OnTagsListKeyDown(wxKeyEvent& rEvent)
{
	if (NULL == m_pTagsList || rEvent.GetKeyCode() != WXK_DELETE)
	{
		rEvent.Skip();
		return;
	}

	const int nSel = m_pTagsList->GetSelection();
	if (wxNOT_FOUND == nSel || nSel < 0 || nSel >= (int)m_stagedTags.size())
	{
		return;
	}

	m_stagedTags.erase(m_stagedTags.begin() + nSel);
	RefreshTagsList();
}

void EntityCreationForm::OnAttrsListKeyDown(wxKeyEvent& rEvent)
{
	if (NULL == m_pAttrsList || rEvent.GetKeyCode() != WXK_DELETE)
	{
		rEvent.Skip();
		return;
	}

	const int nSel = m_pAttrsList->GetSelection();
	if (wxNOT_FOUND == nSel || nSel < 0 || nSel >= (int)m_stagedAttrs.size())
	{
		return;
	}

	m_stagedAttrs.erase(m_stagedAttrs.begin() + nSel);
	RefreshAttrsList();
}

void EntityCreationForm::OnSubsListKeyDown(wxKeyEvent& rEvent)
{
	if (NULL == m_pSubsList || rEvent.GetKeyCode() != WXK_DELETE)
	{
		rEvent.Skip();
		return;
	}

	const int nSel = m_pSubsList->GetSelection();
	if (wxNOT_FOUND == nSel || nSel < 0 || nSel >= (int)m_stagedSubEntities.size())
	{
		return;
	}

	m_stagedSubEntities.erase(m_stagedSubEntities.begin() + nSel);
	RefreshSubsList();
}

wxString EntityCreationForm::GetInputEntityName(void) const
{
	if (NULL == m_pEntityNameInput)
	{
		return wxString();
	}
	return m_pEntityNameInput->GetValue().Trim();
}

int EntityCreationForm::GetNumInputTags(void) const
{
	return static_cast<int>(m_stagedTags.size());
}

wxString EntityCreationForm::GetInputTagAtIndex(int nIndex) const
{
	if (nIndex < 0 || nIndex >= (int)m_stagedTags.size())
	{
		return wxString();
	}
	return m_stagedTags.at(static_cast<size_t>(nIndex));
}

int EntityCreationForm::GetNumInputAttributes(void) const
{
	return static_cast<int>(m_stagedAttrs.size());
}

PAttr EntityCreationForm::GetInputAttributeAtIndex(int nIndex) const
{
	if (nIndex < 0 || nIndex >= (int)m_stagedAttrs.size())
	{
		return NULL;
	}
	return m_stagedAttrs.at(static_cast<size_t>(nIndex));
}

int EntityCreationForm::GetNumInputSubEntities(void) const
{
	return static_cast<int>(m_stagedSubEntities.size());
}

EntityCreationSubEntityInput EntityCreationForm::GetInputSubEntityAtIndex(
	int nIndex) const
{
	if (nIndex < 0 || nIndex >= (int)m_stagedSubEntities.size())
	{
		return EntityCreationSubEntityInput();
	}
	return m_stagedSubEntities.at(static_cast<size_t>(nIndex));
}

void EntityCreationForm::SetInputEntityName(const wxString& sName)
{
	if (NULL != m_pEntityNameInput)
	{
		m_pEntityNameInput->SetValue(sName);
	}
}
