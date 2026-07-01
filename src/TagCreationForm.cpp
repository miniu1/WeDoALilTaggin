#include "TagCreationForm.h"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "Models/ILocalizationModel.h"
#include "Models/IModelProvider.h"
#include "Tag.h"
#include "UiIds.h"
#include "UiLayout.h"

BEGIN_EVENT_TABLE(TagCreationForm, BaseForm)
	EVT_TEXT_ENTER(GUI_ID_TAG_ENTER, TagCreationForm::OnTagEnter)
END_EVENT_TABLE()

TagCreationForm::TagCreationForm() : TagCreationForm(NULL, NULL, NULL)
{
}

TagCreationForm::TagCreationForm(wxWindow* pParent, PFile /*pSelectedFile*/, IModelProvider* pModels)
	: BaseForm(pParent, pModels, wxID_ANY, wxEmptyString),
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

	if (NULL != Models())
	{
		wxArrayString options;
		const std::vector<PTag>& rTags = Models()->Files().AllTags();
		for (size_t i = 0; i < rTags.size(); i++)
		{
			if (NULL != rTags.at(i))
			{
				options.Add(rTags.at(i)->getName());
			}
		}
		m_pTagInput->AutoComplete(options);
	}

	wxBoxSizer* const pInputSizer = new wxBoxSizer(wxHORIZONTAL);
	pInputSizer->Add(m_pTagInputLabel, 0, wxALL | wxALIGN_CENTER_VERTICAL, UI_FORM_COMPACT_MARGIN_PX);
	pInputSizer->Add(m_pTagInput, 1, wxEXPAND | wxALL, UI_FORM_COMPACT_MARGIN_PX);

	wxSizer* const pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);

	wxBoxSizer* const pDiagSizer = new wxBoxSizer(wxVERTICAL);
	pDiagSizer->Add(pInputSizer, 0, wxEXPAND);
	pDiagSizer->Add(pButtonsSizer, 0, wxALIGN_RIGHT | wxALL, UI_FORM_COMPACT_MARGIN_PX);

	SetSizer(pDiagSizer);
	Fit();
	Bind(wxEVT_SHOW, &TagCreationForm::OnShow, this);

	m_languageListenerId = Loc().AddLanguageChangedListener(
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
		Loc().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
}

void TagCreationForm::UpdateLabels()
{
	const ILocalizationModel& loc = Loc();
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
