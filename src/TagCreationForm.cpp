#include "TagCreationForm.h"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "Localization.h"
#include "TagManager.h"
#include "UiIds.h"

BEGIN_EVENT_TABLE(TagCreationForm, wxDialog)
	EVT_TEXT_ENTER(GUI_ID_TAG_ENTER, TagCreationForm::OnTagEnter)
END_EVENT_TABLE()

TagCreationForm::TagCreationForm() : TagCreationForm(NULL, NULL)
{
}

TagCreationForm::TagCreationForm(wxWindow* pParent, PFile /*pSelectedFile*/)
	: wxDialog(pParent, wxID_ANY, wxEmptyString),
	  m_pTagInputLabel(NULL),
	  m_pTagInput(NULL),
	  m_languageListenerId(0)
{
	m_pTagInputLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	m_pTagInput = new wxTextCtrl(
		this,
		GUI_ID_TAG_ENTER,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);

	wxArrayString options;
	for (size_t i = 0; i < TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pTagInput->AutoComplete(options);

	wxBoxSizer* const pInputSizer = new wxBoxSizer(wxHORIZONTAL);
	pInputSizer->Add(m_pTagInputLabel, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);
	pInputSizer->Add(m_pTagInput, 1, wxEXPAND | wxALL, 5);

	wxSizer* const pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);

	wxBoxSizer* const pDiagSizer = new wxBoxSizer(wxVERTICAL);
	pDiagSizer->Add(pInputSizer, 0, wxEXPAND);
	pDiagSizer->Add(pButtonsSizer, 0, wxALIGN_RIGHT | wxALL, 5);

	SetSizer(pDiagSizer);
	Fit();
	Bind(wxEVT_SHOW, &TagCreationForm::OnShow, this);

	m_languageListenerId = Localization::instance().AddLanguageChangedListener(
		[this]() { UpdateLabels(); });
	UpdateLabels();
}

void TagCreationForm::OnShow(wxShowEvent& rEvent)
{
	if (rEvent.IsShown() && NULL != m_pTagInput)
	{
		CallAfter([this]() {
			if (NULL != m_pTagInput)
			{
				m_pTagInput->SetFocus();
			}
		});
	}
	rEvent.Skip();
}

TagCreationForm::~TagCreationForm()
{
	if (0 != m_languageListenerId)
	{
		Localization::instance().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
}

void TagCreationForm::UpdateLabels()
{
	const Localization& loc = Localization::instance();
	SetTitle(loc.GetString(STRING_ID::STR_TAG_CREATION_TITLE));
	if (NULL != m_pTagInputLabel)
	{
		m_pTagInputLabel->SetLabel(
			loc.GetString(STRING_ID::STR_TAG_CREATION_ENTER_NEW_TAG));
	}
}

void TagCreationForm::OnTagEnter(wxCommandEvent& /*rEvent*/)
{
	EndModal(wxID_OK);
}

wxString TagCreationForm::GetInputTagValueAtIndex(int nIndex)
{
	if ((NULL != m_pTagInput) && (0 == nIndex))
	{
		return m_pTagInput->GetValue().Trim();
	}
	return wxString();
}

int TagCreationForm::GetNumInputTagValues(void)
{
	if (NULL == m_pTagInput)
	{
		return 0;
	}
	return m_pTagInput->GetValue().Trim().IsEmpty() ? 0 : 1;
}
