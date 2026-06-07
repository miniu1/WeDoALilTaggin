#include "EntityViewerView.h"

#include "EntityViewerViewController.h"
#include "EntityJson.h"

#include <wx/button.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

EntityViewerView::EntityViewerView(wxWindow* pParent, PEntity pEntity)
	: Base(pParent, wxID_ANY),
	  m_pEntity(pEntity),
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

	m_pOkBtn->Bind(wxEVT_BUTTON, &EntityViewerView::OnOkClicked, this);

	UpdateJson();

	EntityViewerViewController* const pController =
		new EntityViewerViewController(this);
	SetController(pController);
	pController->Init();
}

void EntityViewerView::Activate(const ViewArgs* pArgs)
{
	const EntityViewerArgs* const pEntityArgs =
		dynamic_cast<const EntityViewerArgs*>(pArgs);
	if (NULL != pEntityArgs)
	{
		SetEntity(pEntityArgs->pEntity);
	}
	BaseView::Activate(pArgs);
}

void EntityViewerView::SetEntity(PEntity pEntity)
{
	m_pEntity = pEntity;
	UpdateJson();
}

void EntityViewerView::UpdateJson()
{
	if (NULL == m_pJsonText)
	{
		return;
	}
	const std::string sJson = EntityJson::ToJson(m_pEntity);
	m_pJsonText->SetValue(wxString::FromUTF8(sJson.c_str()));
}

void EntityViewerView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnDismiss)
	{
		m_fnOnDismiss();
	}
	else
	{
		Deactivate();
	}
}
