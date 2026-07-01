#include "LibraryEditDialog.h"

#include "Models/ILocalizationModel.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

namespace {

const int LIBRARY_EDIT_DIALOG_WIDTH_PX  = 480;
const int LIBRARY_EDIT_DIALOG_HEIGHT_PX = 420;

} // namespace

LibraryEditDialog::LibraryEditDialog(wxWindow*       pParent,
                                     IModelProvider* pModels,
                                     const wxString& sKind,
                                     const wxString& sName,
                                     const wxString& sDetails)
	: BaseForm(pParent, pModels, wxID_ANY, wxEmptyString,
	           wxDefaultPosition, wxSize(LIBRARY_EDIT_DIALOG_WIDTH_PX, LIBRARY_EDIT_DIALOG_HEIGHT_PX),
	           wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_sKind(sKind),
	  m_pNameLabel(NULL),
	  m_pDetailsLabel(NULL),
	  m_pNoteLabel(NULL),
	  m_pNameInput(NULL),
	  m_pDetailsInput(NULL),
	  m_languageListenerId(0)
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	m_pNameLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pRoot->Add(m_pNameLabel, 0, wxLEFT | wxRIGHT | wxTOP, UI_FORM_MARGIN_PX);
	m_pNameInput = new wxTextCtrl(this, wxID_ANY, sName);
	pRoot->Add(m_pNameInput, 0, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);

	m_pDetailsLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	pRoot->Add(m_pDetailsLabel, 0, wxLEFT | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pDetailsInput = new wxTextCtrl(this, wxID_ANY, sDetails,
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_DONTWRAP);
	m_pDetailsInput->SetFont(wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	pRoot->Add(m_pDetailsInput, 1, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);

	m_pNoteLabel = new wxStaticText(this, wxID_ANY, wxEmptyString);
	wxFont noteFont = m_pNoteLabel->GetFont();
	noteFont.MakeItalic();
	m_pNoteLabel->SetFont(noteFont);
	pRoot->Add(m_pNoteLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_FORM_MARGIN_PX);

	wxSizer* const pButtons = CreateButtonSizer(wxOK | wxCANCEL);
	if (NULL != pButtons)
	{
		pRoot->Add(pButtons, 0, wxALIGN_RIGHT | wxALL, UI_FORM_MARGIN_PX);
	}

	SetSizer(pRoot);

	m_languageListenerId = Loc().AddLanguageChangedListener(
		[this]() { UpdateLabels(); });
	UpdateLabels();
}

LibraryEditDialog::~LibraryEditDialog()
{
	if (0 != m_languageListenerId)
	{
		Loc().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
}

void LibraryEditDialog::UpdateLabels()
{
	const ILocalizationModel& loc = Loc();
	SetTitle(wxString::Format(
		loc.GetString(STRING_ID::STR_LIBRARY_EDIT_TITLE_FMT),
		m_sKind));
	if (NULL != m_pNameLabel)
	{
		m_pNameLabel->SetLabel(loc.GetString(STRING_ID::STR_LIBRARY_EDIT_NAME));
	}
	if (NULL != m_pDetailsLabel)
	{
		m_pDetailsLabel->SetLabel(loc.GetString(STRING_ID::STR_LIBRARY_EDIT_DETAILS));
	}
	if (NULL != m_pNoteLabel)
	{
		m_pNoteLabel->SetLabel(loc.GetString(STRING_ID::STR_LIBRARY_EDIT_NOTE));
	}
}

wxString LibraryEditDialog::GetEditedName() const
{
	return (NULL != m_pNameInput) ? m_pNameInput->GetValue() : wxString();
}

wxString LibraryEditDialog::GetEditedDetails() const
{
	return (NULL != m_pDetailsInput) ? m_pDetailsInput->GetValue() : wxString();
}
