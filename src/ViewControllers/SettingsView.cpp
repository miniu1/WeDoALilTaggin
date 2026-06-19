#include "SettingsView.h"

#include "SettingsViewController.h"
#include "Theme.h"

#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/simplebook.h>
#include <wx/stattext.h>
#include <wx/wx.h>

SettingsView::SettingsView(wxWindow* pParent)
	: Base(pParent, AppView::Settings),
	  m_pCategoryList(NULL),
	  m_pBook(NULL),
	  m_pLanguageLabel(NULL),
	  m_pLanguageChoice(NULL)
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
	m_pCategoryList->Append(wxEmptyString);
	m_pCategoryList->SetSelection(CATEGORY_INDEX_LANGUAGE);
	m_pCategoryList->Bind(wxEVT_LISTBOX, &SettingsView::OnCategorySelected, this);
	pRoot->Add(m_pCategoryList, 0, wxEXPAND | wxALL, 8);

	m_pBook = new wxSimplebook(this, wxID_ANY);
	BuildLanguagePage();
	pRoot->Add(m_pBook, 1, wxEXPAND | wxALL, 8);

	SetSizer(pRoot);
	Layout();
}

ViewController* SettingsView::CreateViewController(IModelProvider* pModels)
{
	return new SettingsViewController(this, pModels);
}

void SettingsView::BuildLanguagePage()
{
	wxPanel* const pPage = new wxPanel(m_pBook, wxID_ANY);
	pPage->SetBackgroundColour(Theme::instance().Get(ColorRole::PanelBg));

	wxBoxSizer* const pPageSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
	m_pLanguageLabel = new wxStaticText(pPage, wxID_ANY, wxEmptyString);
	pRow->Add(m_pLanguageLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

	m_pLanguageChoice = new wxChoice(pPage, wxID_ANY);
	m_pLanguageChoice->Append(wxEmptyString);
	m_pLanguageChoice->Append(wxEmptyString);
	m_pLanguageChoice->Bind(wxEVT_CHOICE, &SettingsView::OnLanguageChoice, this);
	pRow->Add(m_pLanguageChoice, 0, wxALIGN_CENTER_VERTICAL);
	pPageSizer->Add(pRow, 0, wxALL, 12);

	pPage->SetSizer(pPageSizer);
	m_pBook->AddPage(pPage, wxEmptyString);
}

void SettingsView::UpdateLabels()
{
	SettingsViewController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}

	const wxString sCategory =
		pController->Tr(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE);

	if (NULL != m_pCategoryList)
	{
		if (m_pCategoryList->GetCount() > 0)
		{
			m_pCategoryList->SetString(CATEGORY_INDEX_LANGUAGE, sCategory);
		}
	}

	if (NULL != m_pLanguageLabel)
	{
		m_pLanguageLabel->SetLabel(
			pController->Tr(STRING_ID::STR_SETTINGS_LANGUAGE_LABEL));
	}

	if (NULL != m_pLanguageChoice)
	{
		const int nSel = m_pLanguageChoice->GetSelection();
		m_pLanguageChoice->Clear();
		m_pLanguageChoice->Append(pController->Tr(STRING_ID::STR_LANG_ENGLISH));
		m_pLanguageChoice->Append(pController->Tr(STRING_ID::STR_LANG_KOREAN));
		if (nSel >= 0 && nSel < static_cast<int>(m_pLanguageChoice->GetCount()))
		{
			m_pLanguageChoice->SetSelection(nSel);
		}
	}

	if (NULL != m_pBook && m_pBook->GetPageCount() > 0)
	{
		m_pBook->SetPageText(CATEGORY_INDEX_LANGUAGE, sCategory);
	}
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
