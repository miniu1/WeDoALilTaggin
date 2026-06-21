#include "SettingsView.h"

#include "Localization.h"
#include "SettingsViewController.h"
#include "Theme.h"
#include "UiIds.h"

#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/simplebook.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

namespace {

wxBoxSizer* AddLabeledField(
	wxWindow* pParent,
	const wxString& sLabel,
	wxTextCtrl** ppCtrl,
	int nId)
{
	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
	pRow->Add(new wxStaticText(pParent, wxID_ANY, sLabel),
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
	*ppCtrl = new wxTextCtrl(pParent, nId, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	pRow->Add(*ppCtrl, 1, wxEXPAND);
	return pRow;
}

} // namespace

SettingsView::SettingsView(wxWindow* pParent)
	: Base(pParent, AppView::Settings),
	  m_pCategoryList(NULL),
	  m_pBook(NULL),
	  m_pLanguageChoice(NULL),
	  m_pRestartNote(NULL),
	  m_pDdRoot(NULL),
	  m_pDdProject(NULL),
	  m_pDdPython(NULL),
	  m_pDdDatabase(NULL),
	  m_pDdImages(NULL),
	  m_pDdThreshold(NULL),
	  m_pDdAutoAdd(NULL)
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
	m_pCategoryList->Append(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL));
	m_pCategoryList->SetSelection(CATEGORY_INDEX_LANGUAGE);
	m_pCategoryList->Bind(wxEVT_LISTBOX, &SettingsView::OnCategorySelected, this);
	pRoot->Add(m_pCategoryList, 0, wxEXPAND | wxALL, 8);

	m_pBook = new wxSimplebook(this, wxID_ANY);
	BuildLanguagePage();
	BuildAiModelPage();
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

void SettingsView::BuildAiModelPage()
{
	Localization& loc = Localization::instance();
	wxPanel* const pPage = new wxPanel(m_pBook, wxID_ANY);
	pPage->SetBackgroundColour(Theme::instance().Get(ColorRole::PanelBg));

	wxBoxSizer* const pPageSizer = new wxBoxSizer(wxVERTICAL);
	pPageSizer->Add(AddLabeledField(
		pPage,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_ROOT_LABEL),
		&m_pDdRoot,
		GUI_ID_SETTINGS_DD_ROOT), 0, wxEXPAND | wxALL, 8);
	pPageSizer->Add(AddLabeledField(
		pPage,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL),
		&m_pDdProject,
		GUI_ID_SETTINGS_DD_PROJECT), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	pPageSizer->Add(AddLabeledField(
		pPage,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_PYTHON_LABEL),
		&m_pDdPython,
		GUI_ID_SETTINGS_DD_PYTHON), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	pPageSizer->Add(AddLabeledField(
		pPage,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_DATABASE_LABEL),
		&m_pDdDatabase,
		GUI_ID_SETTINGS_DD_DATABASE), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	pPageSizer->Add(AddLabeledField(
		pPage,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_IMAGES_LABEL),
		&m_pDdImages,
		GUI_ID_SETTINGS_DD_IMAGES), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	wxBoxSizer* const pThresholdRow = new wxBoxSizer(wxHORIZONTAL);
	pThresholdRow->Add(new wxStaticText(
		pPage,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_THRESHOLD_LABEL)),
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
	m_pDdThreshold = new wxSpinCtrlDouble(
		pPage,
		GUI_ID_SETTINGS_DD_THRESHOLD,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(100, -1),
		wxSP_ARROW_KEYS,
		0.0,
		1.0,
		0.5,
		0.01);
	pThresholdRow->Add(m_pDdThreshold, 0, wxALIGN_CENTER_VERTICAL);
	pPageSizer->Add(pThresholdRow, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);

	m_pDdAutoAdd = new wxCheckBox(
		pPage,
		GUI_ID_SETTINGS_DD_AUTO_ADD,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_AUTO_ADD_LABEL));
	pPageSizer->Add(m_pDdAutoAdd, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);

	pPageSizer->Add(new wxStaticText(
		pPage,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_NOTE)),
		0, wxALL, 8);

	const int aiIds[] = {
		GUI_ID_SETTINGS_DD_ROOT,
		GUI_ID_SETTINGS_DD_PROJECT,
		GUI_ID_SETTINGS_DD_PYTHON,
		GUI_ID_SETTINGS_DD_DATABASE,
		GUI_ID_SETTINGS_DD_IMAGES,
		GUI_ID_SETTINGS_DD_THRESHOLD,
		GUI_ID_SETTINGS_DD_AUTO_ADD
	};
	for (size_t i = 0; i < sizeof(aiIds) / sizeof(aiIds[0]); ++i)
	{
		wxWindow* const pWnd = pPage->FindWindow(aiIds[i]);
		if (NULL != pWnd)
		{
			pWnd->Bind(wxEVT_TEXT, &SettingsView::OnAiModelFieldChanged, this);
			pWnd->Bind(wxEVT_CHECKBOX, &SettingsView::OnAiModelFieldChanged, this);
			pWnd->Bind(wxEVT_SPINCTRLDOUBLE, &SettingsView::OnAiModelFieldChanged, this);
		}
	}

	pPage->SetSizer(pPageSizer);
	m_pBook->AddPage(pPage,
		loc.GetString(STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL));
}

void SettingsView::SetSelectedLanguageIndex(int nIndex)
{
	if (NULL != m_pLanguageChoice && nIndex >= 0
		&& nIndex < static_cast<int>(m_pLanguageChoice->GetCount()))
	{
		m_pLanguageChoice->SetSelection(nIndex);
	}
}

void SettingsView::SetDeepDanbooruRoot(const std::string& s)
{
	if (NULL != m_pDdRoot) { m_pDdRoot->SetValue(wxString(s.c_str(), wxConvUTF8)); }
}
void SettingsView::SetDeepDanbooruProject(const std::string& s)
{
	if (NULL != m_pDdProject) { m_pDdProject->SetValue(wxString(s.c_str(), wxConvUTF8)); }
}
void SettingsView::SetDeepDanbooruPython(const std::string& s)
{
	if (NULL != m_pDdPython) { m_pDdPython->SetValue(wxString(s.c_str(), wxConvUTF8)); }
}
void SettingsView::SetDeepDanbooruDatabase(const std::string& s)
{
	if (NULL != m_pDdDatabase) { m_pDdDatabase->SetValue(wxString(s.c_str(), wxConvUTF8)); }
}
void SettingsView::SetDeepDanbooruImagesDir(const std::string& s)
{
	if (NULL != m_pDdImages) { m_pDdImages->SetValue(wxString(s.c_str(), wxConvUTF8)); }
}
void SettingsView::SetDeepDanbooruThreshold(float f)
{
	if (NULL != m_pDdThreshold) { m_pDdThreshold->SetValue(f); }
}
void SettingsView::SetDeepDanbooruAutoAdd(bool b)
{
	if (NULL != m_pDdAutoAdd) { m_pDdAutoAdd->SetValue(b); }
}

std::string SettingsView::GetDeepDanbooruRoot() const
{
	return (NULL != m_pDdRoot) ? m_pDdRoot->GetValue().ToStdString() : std::string();
}
std::string SettingsView::GetDeepDanbooruProject() const
{
	return (NULL != m_pDdProject) ? m_pDdProject->GetValue().ToStdString() : std::string();
}
std::string SettingsView::GetDeepDanbooruPython() const
{
	return (NULL != m_pDdPython) ? m_pDdPython->GetValue().ToStdString() : std::string();
}
std::string SettingsView::GetDeepDanbooruDatabase() const
{
	return (NULL != m_pDdDatabase) ? m_pDdDatabase->GetValue().ToStdString() : std::string();
}
std::string SettingsView::GetDeepDanbooruImagesDir() const
{
	return (NULL != m_pDdImages) ? m_pDdImages->GetValue().ToStdString() : std::string();
}
float SettingsView::GetDeepDanbooruThreshold() const
{
	return (NULL != m_pDdThreshold) ? static_cast<float>(m_pDdThreshold->GetValue()) : 0.5f;
}
bool SettingsView::GetDeepDanbooruAutoAdd() const
{
	return (NULL != m_pDdAutoAdd) && m_pDdAutoAdd->GetValue();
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

void SettingsView::OnAiModelFieldChanged(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnAiModelChanged)
	{
		m_fnOnAiModelChanged();
	}
}
