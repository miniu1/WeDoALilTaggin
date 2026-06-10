#include "LibraryEditDialog.h"

#include "Localization.h"

#include <wx/button.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

LibraryEditDialog::LibraryEditDialog(wxWindow*       pParent,
                                     const wxString& sKind,
                                     const wxString& sName,
                                     const wxString& sDetails)
	: wxDialog(pParent, wxID_ANY,
	           wxString::Format(
	               Localization::instance().GetString(STRING_ID::STR_LIBRARY_EDIT_TITLE_FMT),
	               sKind),
	           wxDefaultPosition, wxSize(480, 420),
	           wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_pNameInput(NULL),
	  m_pDetailsInput(NULL)
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	pRoot->Add(new wxStaticText(this, wxID_ANY,
			Localization::instance().GetString(STRING_ID::STR_LIBRARY_EDIT_NAME)),
		0, wxLEFT | wxRIGHT | wxTOP, 8);
	m_pNameInput = new wxTextCtrl(this, wxID_ANY, sName);
	pRoot->Add(m_pNameInput, 0, wxEXPAND | wxALL, 8);

	pRoot->Add(new wxStaticText(this, wxID_ANY,
			Localization::instance().GetString(STRING_ID::STR_LIBRARY_EDIT_DETAILS)),
		0, wxLEFT | wxRIGHT, 8);
	m_pDetailsInput = new wxTextCtrl(this, wxID_ANY, sDetails,
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_DONTWRAP);
	m_pDetailsInput->SetFont(wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	pRoot->Add(m_pDetailsInput, 1, wxEXPAND | wxALL, 8);

	wxStaticText* const pNote = new wxStaticText(this, wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_LIBRARY_EDIT_NOTE));
	wxFont noteFont = pNote->GetFont();
	noteFont.MakeItalic();
	pNote->SetFont(noteFont);
	pRoot->Add(pNote, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);

	wxSizer* const pButtons = CreateButtonSizer(wxOK | wxCANCEL);
	if (NULL != pButtons)
	{
		pRoot->Add(pButtons, 0, wxALIGN_RIGHT | wxALL, 8);
	}

	SetSizer(pRoot);
}

wxString LibraryEditDialog::GetEditedName() const
{
	return (NULL != m_pNameInput) ? m_pNameInput->GetValue() : wxString();
}

wxString LibraryEditDialog::GetEditedDetails() const
{
	return (NULL != m_pDetailsInput) ? m_pDetailsInput->GetValue() : wxString();
}
