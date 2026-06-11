#include "TagDetailsView.h"

#include "Localization.h"
#include "Tag.h"
#include "TagDetailsViewController.h"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/wx.h>

TagDetailsView::TagDetailsView(wxWindow* pParent, IModelProvider* pModels, PTag pTag)
	: Base(pParent, AppView::TagDetails),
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

	m_pModifyBtn = new wxButton(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_DETAILS_MODIFY));
	pActionSizer->Add(m_pModifyBtn, 0, wxALL, 5);

	m_pDeleteBtn = new wxButton(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_DETAILS_DELETE));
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

	m_pModifyBtn->Bind(wxEVT_BUTTON, &TagDetailsView::OnModifyClicked, this);
	m_pDeleteBtn->Bind(wxEVT_BUTTON, &TagDetailsView::OnDeleteClicked, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &TagDetailsView::OnOkClicked, this);

	UpdateTagLabel();

	TagDetailsViewController* const pController = new TagDetailsViewController(this, pModels);
	SetController(pController);
	pController->Init();
}

void TagDetailsView::Activate(const ViewArgs* pArgs)
{
	/* Pick up the tag to display from the activation payload (when supplied).
	   A NULL payload re-shows the view with whatever tag it already holds,
	   so returning to this view without re-specifying the tag is harmless. */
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
}

void TagDetailsView::UpdateTagLabel()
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
		m_pTagLabel->SetLabel(
			Localization::instance().GetString(STRING_ID::STR_TAG_DETAILS_LABEL_PREFIX)
			+ m_pTag->getName());
	}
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
