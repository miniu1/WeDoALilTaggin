#include "AttributeDetailsView.h"

#include "AttributeDetailsViewController.h"
#include "Detail/DetailWidgets.h"
#include "EntityJson.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

AttributeDetailsView::AttributeDetailsView(wxWindow* pParent, PAttr pAttr)
	: Base(pParent, AppView::AttributeDetails),
	  m_pAttr(pAttr),
	  m_pNameLabel(NULL),
	  m_pAttrRow(NULL),
	  m_pVisualPanel(NULL),
	  m_pJsonText(NULL),
	  m_pRawCheck(NULL),
	  m_pOkBtn(NULL)
{
}

void AttributeDetailsView::BuildWidgets()
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	m_pRawCheck = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	pRootSizer->Add(m_pRawCheck, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pVisualPanel = new wxPanel(this);
	wxBoxSizer* const pVisualSizer = new wxBoxSizer(wxVERTICAL);

	wxFont titleFont = m_pVisualPanel->GetFont();
	titleFont.MakeBold();
	titleFont.SetPointSize(titleFont.GetPointSize() + 2);

	m_pNameLabel = new wxStaticText(m_pVisualPanel, wxID_ANY, wxString());
	m_pNameLabel->SetFont(titleFont);
	pVisualSizer->Add(m_pNameLabel, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pAttrRow = new DetailWidgets::AttributeRow(m_pVisualPanel, NULL, MakeNavigateCb());
	pVisualSizer->Add(m_pAttrRow, 0, wxEXPAND | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);

	m_pVisualPanel->SetSizer(pVisualSizer);
	pRootSizer->Add(m_pVisualPanel, 1, wxEXPAND);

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

	m_pRawCheck->Bind(wxEVT_CHECKBOX, &AttributeDetailsView::OnRawToggled, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &AttributeDetailsView::OnOkClicked, this);
}

ViewController* AttributeDetailsView::CreateViewController(IModelProvider* pModels)
{
	return new AttributeDetailsViewController(this, pModels);
}

void AttributeDetailsView::Activate(const ViewArgs* pArgs)
{
	const AttributeDetailsArgs* const pAttrArgs =
		dynamic_cast<const AttributeDetailsArgs*>(pArgs);
	if (NULL != pAttrArgs)
	{
		SetAttribute(pAttrArgs->pAttr);
	}
	BaseView::Activate(pArgs);
}

void AttributeDetailsView::SetAttribute(PAttr pAttr)
{
	m_pAttr = pAttr;
	Rebuild();
}

DetailWidgets::DetailNav AttributeDetailsView::MakeNavigateCb()
{
	return [this](ENTITY_TYPE_T kind, PGenEntity pObj) {
		AttributeDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleNavigate(kind, pObj);
		}
	};
}

DetailWidgets::DetailTextSubmit AttributeDetailsView::MakeAddTagCb()
{
	return [this](const wxString& sValue) {
		AttributeDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddTagValue(sValue);
		}
	};
}

DetailWidgets::DetailAutocompleteBind AttributeDetailsView::MakeTagAutocompleteBindCb()
{
	return [this](wxTextCtrl* pInput) {
		AttributeDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->BindTagAutocomplete(pInput);
		}
	};
}

void AttributeDetailsView::Rebuild()
{
	if (NULL != m_pNameLabel)
	{
		if (NULL == m_pAttr || NULL == m_pAttr->getName())
		{
			m_pNameLabel->SetLabel(wxString());
		}
		else
		{
			m_pNameLabel->SetLabel(
				wxString::FromUTF8(m_pAttr->getName()->getName().c_str()));
		}
	}

	if (NULL != m_pVisualPanel)
	{
		wxSizer* const pSizer = m_pVisualPanel->GetSizer();
		if (NULL != m_pAttrRow)
		{
			if (NULL != pSizer)
			{
				pSizer->Detach(m_pAttrRow);
			}
			m_pAttrRow->Destroy();
			m_pAttrRow = NULL;
		}
		m_pAttrRow = new DetailWidgets::AttributeRow(
			m_pVisualPanel,
			m_pAttr,
			MakeNavigateCb(),
			MakeAddTagCb(),
			MakeTagAutocompleteBindCb());
		if (NULL != pSizer)
		{
			pSizer->Add(m_pAttrRow, 0, wxEXPAND | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);
		}
	}

	UpdateJson();
	Layout();
	ApplyTheme();
}

void AttributeDetailsView::UpdateLabels()
{
	if (NULL != m_pRawCheck)
	{
		m_pRawCheck->SetLabel(GetString(STRING_ID::STR_DETAIL_SHOW_RAW));
	}
	Rebuild();
}

void AttributeDetailsView::UpdateJson()
{
	if (NULL == m_pJsonText)
	{
		return;
	}
	const std::string sJson = EntityJson::ToJson(m_pAttr);
	m_pJsonText->SetValue(wxString::FromUTF8(sJson.c_str()));
}

void AttributeDetailsView::OnRawToggled(wxCommandEvent& /*rEvent*/)
{
	const bool bShowRaw = m_pRawCheck->GetValue();
	m_pVisualPanel->Show(!bShowRaw);
	m_pJsonText->Show(bShowRaw);
	Layout();
}

void AttributeDetailsView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	Dismiss();
}
