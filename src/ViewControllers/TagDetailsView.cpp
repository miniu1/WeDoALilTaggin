#include "TagDetailsView.h"

#include "DependencyMapper.h"
#include "Detail/DetailWidgets.h"
#include "EntityJson.h"
#include "Tag.h"
#include "TagDetailsViewController.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

TagDetailsView::TagDetailsView(wxWindow* pParent, PTag pTag)
	: Base(pParent, AppView::TagDetails),
	  m_pTag(pTag),
	  m_pTagLabel(NULL),
	  m_pUsageSection(NULL),
	  m_pJsonText(NULL),
	  m_pRawCheck(NULL),
	  m_pModifyBtn(NULL),
	  m_pDeleteBtn(NULL),
	  m_pOkBtn(NULL)
{
}

void TagDetailsView::BuildWidgets()
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	m_pTagLabel = new wxStaticText(this, wxID_ANY, wxString());
	pRootSizer->Add(m_pTagLabel, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pUsageSection = new DetailWidgets::DetailSection(this, wxEmptyString);
	pRootSizer->Add(m_pUsageSection, 1, wxEXPAND | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);

	m_pRawCheck = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	pRootSizer->Add(m_pRawCheck, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pJsonText = new wxTextCtrl(
		this, wxID_ANY, wxString(),
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pJsonText->SetFont(wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	m_pJsonText->Hide();
	pRootSizer->Add(m_pJsonText, 1, wxEXPAND | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);

	wxBoxSizer* const pActionSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pModifyBtn = new wxButton(this, wxID_ANY, wxEmptyString);
	pActionSizer->Add(m_pModifyBtn, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pDeleteBtn = new wxButton(this, wxID_ANY, wxEmptyString);
	pActionSizer->Add(m_pDeleteBtn, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	pRootSizer->Add(pActionSizer, 0, wxEXPAND, UI_DETAIL_VIEW_MARGIN_PX);

	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();
	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT, UI_DETAIL_VIEW_MARGIN_PX);

	SetSizer(pRootSizer);
	Layout();

	m_pModifyBtn->Bind(wxEVT_BUTTON, &TagDetailsView::OnModifyClicked, this);
	m_pDeleteBtn->Bind(wxEVT_BUTTON, &TagDetailsView::OnDeleteClicked, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &TagDetailsView::OnOkClicked, this);
	m_pRawCheck->Bind(wxEVT_CHECKBOX, &TagDetailsView::OnRawToggled, this);
}

ViewController* TagDetailsView::CreateViewController(IModelProvider* pModels)
{
	return new TagDetailsViewController(this, pModels);
}

void TagDetailsView::Activate(const ViewArgs* pArgs)
{
	const TagDetailsArgs* const pTagArgs =
		dynamic_cast<const TagDetailsArgs*>(pArgs);
	if (NULL != pTagArgs)
	{
		SetTag(pTagArgs->pTag);
	}
	BaseView::Activate(pArgs);
}

void TagDetailsView::SetTag(PTag pTag)
{
	m_pTag = pTag;
	UpdateTagLabel();
	RefreshUsage();
	UpdateJson();
}

DetailWidgets::DetailNav TagDetailsView::MakeNavigateCb()
{
	return [this](ENTITY_TYPE_T kind, PGenEntity pObj) {
		TagDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleNavigate(kind, pObj);
		}
	};
}

void TagDetailsView::RefreshUsage()
{
	if (NULL == m_pUsageSection)
	{
		return;
	}
	const DependencyMapper::DependencyReport report =
		(NULL != m_pTag)
			? DependencyMapper::MapTagDependents(m_pTag)
			: DependencyMapper::DependencyReport();
	DetailWidgets::PopulateUsageChips(
		m_pUsageSection,
		m_pUsageSection->GetContentSizer(),
		report,
		MakeNavigateCb(),
		GetString(STRING_ID::STR_DETAIL_NOT_USED_YET));
	Layout();
	ApplyTheme();
}

void TagDetailsView::UpdateLabels()
{
	if (NULL != m_pUsageSection)
	{
		m_pUsageSection->SetTitle(
			GetString(STRING_ID::STR_DETAIL_SECTION_USED_BY));
	}
	if (NULL != m_pRawCheck)
	{
		m_pRawCheck->SetLabel(GetString(STRING_ID::STR_DETAIL_SHOW_RAW));
	}
	if (NULL != m_pModifyBtn)
	{
		m_pModifyBtn->SetLabel(GetString(STRING_ID::STR_DETAILS_MODIFY));
	}
	if (NULL != m_pDeleteBtn)
	{
		m_pDeleteBtn->SetLabel(GetString(STRING_ID::STR_DETAILS_DELETE));
	}
	UpdateTagLabel();
	RefreshUsage();
}

void TagDetailsView::UpdateTagLabel()
{
	if (NULL == m_pTagLabel)
	{
		return;
	}

	if (NULL == m_pTag)
	{
		m_pTagLabel->SetLabel(wxString());
	}
	else
	{
		m_pTagLabel->SetLabel(
			GetString(STRING_ID::STR_TAG_DETAILS_LABEL_PREFIX)
			+ wxString::FromUTF8(m_pTag->getName().c_str()));
	}
}

void TagDetailsView::UpdateJson()
{
	if (NULL == m_pJsonText)
	{
		return;
	}
	const std::string sJson = EntityJson::ToJson(m_pTag);
	m_pJsonText->SetValue(wxString::FromUTF8(sJson.c_str()));
}

void TagDetailsView::OnRawToggled(wxCommandEvent& /*rEvent*/)
{
	const bool bShowRaw = m_pRawCheck->GetValue();
	m_pUsageSection->Show(!bShowRaw);
	m_pJsonText->Show(bShowRaw);
	Layout();
}

void TagDetailsView::OnModifyClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnModify)
	{
		m_fnOnModify(m_pTag);
	}
}

void TagDetailsView::OnDeleteClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnDelete)
	{
		m_fnOnDelete(m_pTag);
	}
}

void TagDetailsView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	Dismiss();
}
