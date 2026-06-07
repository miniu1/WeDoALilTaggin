#include "TagViewerView.h"

#include "Tag.h"
#include "TagViewerViewController.h"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/wx.h>

TagViewerView::TagViewerView(wxWindow* pParent, PTag pTag)
	: BaseView(pParent, wxID_ANY),
	  m_pTag(pTag),
	  m_pTagLabel(NULL),
	  m_pModifyBtn(NULL),
	  m_pDeleteBtn(NULL),
	  m_pOkBtn(NULL)
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	/* ---------------- Tag value ---------------- */
	m_pTagLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pRootSizer->Add(m_pTagLabel, 0, wxALL, 5);

	/* ---------------- Modify / Delete ---------------- */
	wxBoxSizer* const pActionSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pModifyBtn = new wxButton(this, wxID_ANY, "Modify");
	pActionSizer->Add(m_pModifyBtn, 0, wxALL, 5);

	m_pDeleteBtn = new wxButton(this, wxID_ANY, "Delete");
	pActionSizer->Add(m_pDeleteBtn, 0, wxALL, 5);

	pRootSizer->Add(pActionSizer, 1, wxEXPAND, 5);

	/* ---------------- OK (bottom-right) ---------------- */
	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();

	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT, 5);

	SetSizer(pRootSizer);
	Layout();

	m_pModifyBtn->Bind(wxEVT_BUTTON, &TagViewerView::OnModifyClicked, this);
	m_pDeleteBtn->Bind(wxEVT_BUTTON, &TagViewerView::OnDeleteClicked, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &TagViewerView::OnOkClicked, this);

	UpdateTagLabel();

	TagViewerViewController* const pController = new TagViewerViewController(this);
	SetController(pController);
	pController->Init();
}

void TagViewerView::Activate(const ViewArgs* pArgs)
{
	/* Pick up the tag to display from the activation payload (when supplied).
	   A NULL payload re-shows the view with whatever tag it already holds,
	   so returning to this view without re-specifying the tag is harmless. */
	const TagViewerArgs* const pTagArgs =
		dynamic_cast<const TagViewerArgs*>(pArgs);
	if (NULL != pTagArgs)
	{
		SetTag(pTagArgs->pTag);
	}
	BaseView::Activate(pArgs);
}

void TagViewerView::SetTag(PTag pTag)
{
	m_pTag = pTag;
	UpdateTagLabel();
}

void TagViewerView::UpdateTagLabel()
{
	if (NULL == m_pTagLabel)
	{
		return;
	}

	if (NULL == m_pTag)
	{
		m_pTagLabel->SetLabel(wxEmptyString);
	}
	else
	{
		m_pTagLabel->SetLabel("Tag: " + m_pTag->getName());
	}
	Layout();
}

void TagViewerView::OnModifyClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnModify)
	{
		m_fnOnModify(m_pTag);
	}
}

void TagViewerView::OnDeleteClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnDelete)
	{
		m_fnOnDelete(m_pTag);
	}
}

void TagViewerView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnDismiss)
	{
		m_fnOnDismiss();
	}
	else
	{
		/* No embedder-supplied behaviour: just hide ourselves. */
		Deactivate();
	}
}
