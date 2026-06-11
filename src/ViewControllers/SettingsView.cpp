#include "SettingsView.h"

#include "Localization.h"
#include "SettingsViewController.h"
#include "Theme.h"

#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/simplebook.h>
#include <wx/stattext.h>
#include <wx/wx.h>

SettingsView::SettingsView(wxWindow* pParent, IModelProvider* pModels)
	: Base(pParent, AppView::Settings),
	  m_pCategoryList(NULL),
	  m_pBook(NULL),
	  m_pLanguageChoice(NULL),
	  m_pRestartNote(NULL)
{
	SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

	wxBoxSizer* const pRoot = new wxBoxSizer(wxHORIZONTAL);

	m_pCategoryList = new wxListBox(
		this,
		wxID_ANY,
		wxDefaultPosition,
		wxSize(160, -1),
		0,
		NULL,
		wxLB_SINGLE);
	m_pCategoryList->Append(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE));
	m_pCategoryList->SetSelection(CATEGORY_INDEX_LANGUAGE);
	m_pCategoryList->Bind(wxEVT_LISTBOX, &SettingsView::OnCategorySelected, this);
	pRoot->Add(m_pCategoryList, 0, wxEXPAND | wxALL, 8);

	m_pBook = new wxSimplebook(this, wxID_ANY);
	BuildLanguagePage();
	pRoot->Add(m_pBook, 1, wxEXPAND | wxALL, 8);

	SetSizer(pRoot);
	Layout();

	SettingsViewController* const pController = new SettingsViewController(this, pModels);
	SetController(pController);
	pController->Init();
}

void SettingsView::BuildLanguagePage()
{
	wxPanel* const pPage = new wxPanel(m_pBook, wxID_ANY);
	pPage->SetBackgroundColour(Theme::instance().Get(ColorRole::PanelBg));

	wxBoxSizer* const pPageSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
	pRow->Add(new wxStaticText(
			pPage,
			wxID_ANY,
			Localization::instance().GetString(STRING_ID::STR_SETTINGS_LANGUAGE_LABEL)),
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

	m_pLanguageChoice = new wxChoice(pPage, wxID_ANY);
	const std::vector<Language> langs =
		Localization::instance().AvailableLanguages();
	for (size_t i = 0; i < langs.size(); ++i)
	{
		m_pLanguageChoice->Append(
			Localization::instance().LanguageDisplayName(langs[i]));
	}
	m_pLanguageChoice->Bind(wxEVT_CHOICE, &SettingsView::OnLanguageChoice, this);
	pRow->Add(m_pLanguageChoice, 0, wxALIGN_CENTER_VERTICAL);
	pPageSizer->Add(pRow, 0, wxALL, 12);

	m_pRestartNote = new wxStaticText(
		pPage,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_RESTART_NOTE));
	pPageSizer->Add(m_pRestartNote, 0, wxLEFT | wxRIGHT | wxBOTTOM, 12);

	pPage->SetSizer(pPageSizer);
	m_pBook->AddPage(pPage,
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE));
}

void SettingsView::SetSelectedLanguageIndex(int nIndex)
{
	if (NULL != m_pLanguageChoice && nIndex >= 0
		&& nIndex < static_cast<int>(m_pLanguageChoice->GetCount()))
	{
		m_pLanguageChoice->SetSelection(nIndex);
	}
}

void SettingsView::OnCategorySelected(wxCommandEvent& rEvent)
{
	const int nIdx = rEvent.GetSelection();
	if (nIdx >= 0 && NULL != m_pBook)
	{
		m_pBook->SetSelection(nIdx);
	}
	if (m_fnOnCategoryChanged)
	{
		m_fnOnCategoryChanged(nIdx);
	}
}

void SettingsView::OnLanguageChoice(wxCommandEvent& rEvent)
{
	if (m_fnOnLanguageChanged)
	{
		m_fnOnLanguageChanged(rEvent.GetSelection());
	}
}
