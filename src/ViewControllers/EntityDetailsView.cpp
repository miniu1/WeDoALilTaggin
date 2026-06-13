#include "EntityDetailsView.h"

#include "EntityDetailsViewController.h"
#include "Detail/DetailWidgets.h"
#include "EntityJson.h"
#include "Localization.h"
#include "Theme.h"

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
	return wxString::Format(wxT("Entity #%lu"), pEntity->GetId());
}

} /* anonymous namespace */

EntityDetailsView::EntityDetailsView(wxWindow* pParent, IModelProvider* pModels, PEntity pEntity)
	: Base(pParent, AppView::EntityDetails),
	  m_pEntity(pEntity),
	  m_pScroll(NULL),
	  m_pTitleLabel(NULL),
	  m_pIdLabel(NULL),
	  m_pTagsSection(NULL),
	  m_pAttrsSection(NULL),
	  m_pSubsSection(NULL),
	  m_pEntityTree(NULL),
	  m_pJsonText(NULL),
	  m_pRawCheck(NULL),
	  m_pOkBtn(NULL)
{
	SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	m_pRawCheck = new wxCheckBox(
		this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_DETAIL_SHOW_RAW));
	pRootSizer->Add(m_pRawCheck, 0, wxALL, 5);

	m_pScroll = new wxScrolledWindow(this, wxID_ANY);
	m_pScroll->SetScrollRate(0, 10);
	m_pScroll->SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

	wxBoxSizer* const pScrollSizer = new wxBoxSizer(wxVERTICAL);

	wxFont titleFont = m_pScroll->GetFont();
	titleFont.MakeBold();
	titleFont.SetPointSize(titleFont.GetPointSize() + 2);
	m_pTitleLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	m_pTitleLabel->SetFont(titleFont);
	m_pTitleLabel->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
	pScrollSizer->Add(m_pTitleLabel, 0, wxALL, 5);

	m_pIdLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	m_pIdLabel->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
	pScrollSizer->Add(m_pIdLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, 5);

	m_pTagsSection = new DetailWidgets::DetailSection(
		m_pScroll,
		Localization::instance().GetString(STRING_ID::STR_DETAIL_SECTION_TAGS));
	pScrollSizer->Add(m_pTagsSection, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

	m_pAttrsSection = new DetailWidgets::DetailSection(
		m_pScroll,
		Localization::instance().GetString(STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES));
	pScrollSizer->Add(m_pAttrsSection, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

	m_pSubsSection = new DetailWidgets::DetailSection(
		m_pScroll,
		Localization::instance().GetString(STRING_ID::STR_DETAIL_SECTION_SUBENTITIES));
	pScrollSizer->Add(m_pSubsSection, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

	m_pScroll->SetSizer(pScrollSizer);
	pRootSizer->Add(m_pScroll, 1, wxEXPAND);

	m_pJsonText = new wxTextCtrl(
		this, wxID_ANY, wxString(),
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pJsonText->SetFont(wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	m_pJsonText->Hide();
	pRootSizer->Add(m_pJsonText, 1, wxEXPAND | wxLEFT | wxRIGHT, 5);

	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();
	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT | wxALL, 5);

	SetSizer(pRootSizer);
	Layout();

	m_pRawCheck->Bind(wxEVT_CHECKBOX, &EntityDetailsView::OnRawToggled, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &EntityDetailsView::OnOkClicked, this);

	Rebuild();

	EntityDetailsViewController* const pController =
		new EntityDetailsViewController(this, pModels);
	SetController(pController);
	pController->Init();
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
				Localization::instance().GetString(STRING_ID::STR_DETAIL_ID_LABEL)
				+ wxString::Format(wxT("%lu"), m_pEntity->GetId()));
		}
		else
		{
			m_pIdLabel->SetLabel(wxString());
		}
	}

	const Localization& loc = Localization::instance();

	if (NULL != m_pTagsSection)
	{
		DetailWidgets::PopulateTagChips(
			m_pTagsSection,
			m_pTagsSection->GetContentSizer(),
			(NULL != m_pEntity) ? m_pEntity->GetTags() : std::vector<PTag>(),
			m_fnNavigate,
			loc.GetString(STRING_ID::STR_DETAIL_NO_TAGS));
	}

	if (NULL != m_pAttrsSection)
	{
		DetailWidgets::PopulateAttributeRows(
			m_pAttrsSection,
			m_pAttrsSection->GetContentSizer(),
			(NULL != m_pEntity) ? m_pEntity->GetAttributes() : std::vector<PAttr>(),
			m_fnNavigate,
			loc.GetString(STRING_ID::STR_DETAIL_NO_ATTRIBUTES));
	}

	if (NULL != m_pSubsSection && NULL != m_pEntityTree)
	{
		wxSizer* const pSubsContent = m_pSubsSection->GetContentSizer();
		DetailWidgets::ClearSizerChildren(pSubsContent);
		std::vector<PEntity> subs;
		if (NULL != m_pEntity)
		{
			const std::vector<Entity*>& rSubs = m_pEntity->GetSubEntities();
			subs.assign(rSubs.begin(), rSubs.end());
		}
		if (subs.empty())
		{
			wxStaticText* const pEmpty = new wxStaticText(
				m_pSubsSection, wxID_ANY,
				loc.GetString(STRING_ID::STR_DETAIL_NO_ENTITIES));
			pEmpty->SetForegroundColour(Theme::instance().Get(ColorRole::Text));
			pSubsContent->Add(pEmpty, 0, wxALL, 2);
			m_pEntityTree = NULL;
		}
		else
		{
			m_pEntityTree = new DetailWidgets::EntityTree(m_pSubsSection, m_fnNavigate);
			m_pEntityTree->LoadMany(subs);
			pSubsContent->Add(m_pEntityTree, 1, wxEXPAND);
		}
	}

	UpdateJson();
	m_pScroll->FitInside();
	Layout();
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
