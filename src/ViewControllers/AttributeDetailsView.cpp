#include "AttributeDetailsView.h"

#include "AttributeDetailsViewController.h"
#include "EntityJson.h"

#include <wx/button.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

AttributeDetailsView::AttributeDetailsView(wxWindow* pParent, IModelProvider* pModels, PAttr pAttr)
	: Base(pParent, AppView::AttributeDetails),
	  m_pAttr(pAttr),
	  m_pJsonText(NULL),
	  m_pOkBtn(NULL)
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	/* ---------------- JSON (read-only, monospace) ---------------- */
	m_pJsonText = new wxTextCtrl(
		this, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pJsonText->SetFont(
		wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	pRootSizer->Add(m_pJsonText, 1, wxEXPAND | wxALL, 5);

	/* ---------------- OK (bottom-right) ---------------- */
	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();
	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT | wxALL, 5);

	SetSizer(pRootSizer);
	Layout();

	m_pOkBtn->Bind(wxEVT_BUTTON, &AttributeDetailsView::OnOkClicked, this);

	UpdateJson();

	AttributeDetailsViewController* const pController =
		new AttributeDetailsViewController(this, pModels);
	SetController(pController);
	pController->Init();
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
	UpdateJson();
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

void AttributeDetailsView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	Dismiss();
}
