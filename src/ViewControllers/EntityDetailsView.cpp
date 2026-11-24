#include "EntityDetailsView.h"

#include "EntityDetailsViewController.h"
#include "Detail/DetailWidgets.h"
#include "EntityJson.h"
#include "Localization.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/font.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

namespace {

wxString EntityTitleLabel(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return wxString();
	}
	const PTag pDisp = pEntity->GetDisplayName();
	if (NULL != pDisp)
	{
		return wxString::FromUTF8(pDisp->getName().c_str());
	}
	return wxString::Format(
		Localization::instance().GetString(STRING_ID::STR_ENTITY_ID_FMT),
		Localization::instance().GetString(STRING_ID::STR_KIND_ENTITY),
		pEntity->GetId());
}

} /* anonymous namespace */

EntityDetailsView::EntityDetailsView(wxWindow* pParent, PEntity pEntity)
	: Base(pParent, AppView::EntityDetails),
	  m_pEntity(pEntity),
	  m_pScroll(NULL),
	  m_pTitleLabel(NULL),
	  m_pIdLabel(NULL),
	  m_pTagsSection(NULL),
	  m_pAttrsSection(NULL),
	  m_pSubsSection(NULL),
	  m_pJsonText(NULL),
	  m_pRawCheck(NULL),
	  m_pOkBtn(NULL)
{
}

void EntityDetailsView::BuildWidgets()
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	m_pRawCheck = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	pRootSizer->Add(m_pRawCheck, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pScroll = new wxScrolledWindow(this, wxID_ANY);
	m_pScroll->SetScrollRate(0, UI_DETAIL_VIEW_SCROLL_RATE_PX);

	wxBoxSizer* const pScrollSizer = new wxBoxSizer(wxVERTICAL);

	wxFont titleFont = m_pScroll->GetFont();
	titleFont.MakeBold();
	titleFont.SetPointSize(titleFont.GetPointSize() + 2);
	m_pTitleLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	m_pTitleLabel->SetFont(titleFont);
	pScrollSizer->Add(m_pTitleLabel, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pIdLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	pScrollSizer->Add(m_pIdLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pTagsSection = new DetailWidgets::DetailSection(m_pScroll, wxEmptyString);
	pScrollSizer->Add(m_pTagsSection, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pAttrsSection = new DetailWidgets::DetailSection(m_pScroll, wxEmptyString);
	pScrollSizer->Add(m_pAttrsSection, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pSubsSection = new DetailWidgets::DetailSection(m_pScroll, wxEmptyString);
	pScrollSizer->Add(m_pSubsSection, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pScroll->SetSizer(pScrollSizer);
	pRootSizer->Add(m_pScroll, 1, wxEXPAND);

	m_pJsonText = new wxTextCtrl(
		this, wxID_ANY, wxString(),
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pJsonText->SetFont(wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	m_pJsonText->Hide();
	pRootSizer->Add(m_pJsonText, 1, wxEXPAND | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);

	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();
	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT | wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	SetSizer(pRootSizer);
	Layout();

	m_pRawCheck->Bind(wxEVT_CHECKBOX, &EntityDetailsView::OnRawToggled, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &EntityDetailsView::OnOkClicked, this);
}

ViewController* EntityDetailsView::CreateViewController(IModelProvider* pModels)
{
	return new EntityDetailsViewController(this, pModels);
}

void EntityDetailsView::Activate(const ViewArgs* pArgs)
{
	const EntityDetailsArgs* const pEntityArgs =
		dynamic_cast<const EntityDetailsArgs*>(pArgs);
	if (NULL != pEntityArgs)
	{
		SetEntity(pEntityArgs->pEntity);
	}
	BaseView::Activate(pArgs);
}

void EntityDetailsView::SetEntity(PEntity pEntity)
{
	m_pEntity = pEntity;
	Rebuild();
}

DetailWidgets::DetailNav EntityDetailsView::MakeNavigateCb()
{
	return [this](ENTITY_TYPE_T kind, PGenEntity pObj) {
		EntityDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleNavigate(kind, pObj);
		}
	};
}

DetailWidgets::DetailTextSubmit EntityDetailsView::MakeAddTagCb()
{
	return [this](const wxString& sValue) {
		EntityDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddTag(sValue);
		}
	};
}

DetailWidgets::DetailTextSubmit EntityDetailsView::MakeAddAttributeCb()
{
	return [this](const wxString& sValue) {
		EntityDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddAttribute(sValue);
		}
	};
}

DetailWidgets::DetailTextSubmit EntityDetailsView::MakeAddEntityCb()
{
	return [this](const wxString& sValue) {
		EntityDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddEntity(sValue);
		}
	};
}

DetailWidgets::DetailAutocompleteBind EntityDetailsView::MakeTagAutocompleteBindCb()
{
	return [this](wxTextCtrl* pInput) {
		EntityDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->BindTagAutocomplete(pInput);
		}
	};
}

void EntityDetailsView::Rebuild()
{
	if (NULL != m_pTitleLabel)
	{
		m_pTitleLabel->SetLabel(EntityTitleLabel(m_pEntity));
	}

	if (NULL != m_pIdLabel)
	{
		if (NULL != m_pEntity)
		{
			m_pIdLabel->SetLabel(
				GetString(STRING_ID::STR_DETAIL_ID_LABEL)
				+ wxString::Format(wxT("%lu"), m_pEntity->GetId()));
		}
		else
		{
			m_pIdLabel->SetLabel(wxString());
		}
	}

	if (NULL != m_pTagsSection)
	{
		DetailWidgets::PopulateTagChips(
			m_pTagsSection,
			m_pTagsSection->GetContentSizer(),
			(NULL != m_pEntity) ? m_pEntity->GetTags() : std::vector<PTag>(),
			MakeNavigateCb(),
			GetString(STRING_ID::STR_DETAIL_NO_TAGS),
			MakeAddTagCb(),
			DetailWidgets::DetailAction(),
			DetailWidgets::TagHover(),
			DetailWidgets::TagRemove(),
			MakeTagAutocompleteBindCb());
	}

	if (NULL != m_pAttrsSection)
	{
		DetailWidgets::PopulateAttributeRows(
			m_pAttrsSection,
			m_pAttrsSection->GetContentSizer(),
			(NULL != m_pEntity) ? m_pEntity->GetAttributes() : std::vector<PAttr>(),
			MakeNavigateCb(),
			GetString(STRING_ID::STR_DETAIL_NO_ATTRIBUTES),
			MakeAddAttributeCb());
	}

	if (NULL != m_pSubsSection)
	{
		std::vector<PEntity> subs;
		if (NULL != m_pEntity)
		{
			const std::vector<Entity*>& rSubs = m_pEntity->GetSubEntities();
			subs.assign(rSubs.begin(), rSubs.end());
		}
		DetailWidgets::PopulateEntitySection(
			m_pSubsSection,
			m_pSubsSection->GetContentSizer(),
			subs,
			MakeNavigateCb(),
			GetString(STRING_ID::STR_DETAIL_NO_ENTITIES),
			MakeAddEntityCb());
	}

	UpdateJson();
	m_pScroll->FitInside();
	Layout();
	ApplyTheme();
}

void EntityDetailsView::UpdateLabels()
{
	if (NULL != m_pRawCheck)
	{
		m_pRawCheck->SetLabel(GetString(STRING_ID::STR_DETAIL_SHOW_RAW));
	}
	if (NULL != m_pTagsSection)
	{
		m_pTagsSection->SetTitle(GetString(STRING_ID::STR_DETAIL_SECTION_TAGS));
	}
	if (NULL != m_pAttrsSection)
	{
		m_pAttrsSection->SetTitle(GetString(STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES));
	}
	if (NULL != m_pSubsSection)
	{
		m_pSubsSection->SetTitle(GetString(STRING_ID::STR_DETAIL_SECTION_SUBENTITIES));
	}
	Rebuild();
}

void EntityDetailsView::UpdateJson()
{
	if (NULL == m_pJsonText)
	{
		return;
	}
	const std::string sJson = EntityJson::ToJson(m_pEntity);
	m_pJsonText->SetValue(wxString::FromUTF8(sJson.c_str()));
}

void EntityDetailsView::OnRawToggled(wxCommandEvent& /*rEvent*/)
{
	const bool bShowRaw = m_pRawCheck->GetValue();
	m_pScroll->Show(!bShowRaw);
	m_pJsonText->Show(bShowRaw);
	Layout();
}

void EntityDetailsView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	Dismiss();
}
