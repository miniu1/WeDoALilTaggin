#include "SettingsView.h"

#include "Ai/AiConfigTypes.h"
#include "Localization.h"
#include "SettingsViewController.h"
#include "ThemeWidgets.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/simplebook.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

namespace {

const int AI_MODEL_STATUS_MIN_HEIGHT_PX = 180;
const int SETTINGS_CATEGORY_LIST_WIDTH_PX = 160;
const int SETTINGS_SPIN_CTRL_WIDTH_PX = 100;

wxBoxSizer* AddLabeledField(
	wxWindow* pParent,
	const wxString& sLabel,
	wxStaticText** ppLabel,
	wxTextCtrl** ppCtrl,
	int nId)
{
	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
	*ppLabel = new wxStaticText(pParent, wxID_ANY, sLabel);
	pRow->Add(*ppLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	*ppCtrl = new wxTextCtrl(pParent, nId, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	pRow->Add(*ppCtrl, 1, wxEXPAND);
	return pRow;
}

} // namespace

SettingsView::SettingsView(wxWindow* pParent)
	: Base(pParent, AppView::Settings),
	  m_pCategoryList(NULL),
	  m_pBook(NULL),
	  m_pLanguageLabel(NULL),
	  m_pLanguageChoice(NULL),
	  m_pDdRootLabel(NULL),
	  m_pDdRoot(NULL),
	  m_pDdProjectLabel(NULL),
	  m_pDdProject(NULL),
	  m_pDdPythonLabel(NULL),
	  m_pDdPython(NULL),
	  m_pDdDatabaseLabel(NULL),
	  m_pDdDatabase(NULL),
	  m_pDdImagesLabel(NULL),
	  m_pDdImages(NULL),
	  m_pAiModelStatusLabel(NULL),
	  m_pDdSectionBox(NULL),
	  m_pClipSectionBox(NULL),
	  m_pDdThreshold(NULL),
	  m_pDdThresholdLabel(NULL),
	  m_pDdExpandedThreshold(NULL),
	  m_pDdExpandedThresholdLabel(NULL),
	  m_pDdAutoAdd(NULL),
	  m_pInterrogateBackendLabel(NULL),
	  m_pInterrogateBackend(NULL),
	  m_pPrimaryImageBackendLabel(NULL),
	  m_pPrimaryImageBackend(NULL),
	  m_pClipThreshold(NULL),
	  m_pClipThresholdLabel(NULL),
	  m_pClipInterrogateDebug(NULL),
	  m_pClipScriptsLabel(NULL),
	  m_pClipScripts(NULL),
	  m_pClipPromoteCount(NULL),
	  m_pClipPromoteCountLabel(NULL),
	  m_pClipAutoPromote(NULL),
	  m_pClipTrainLora(NULL),
	  m_pDdNoteLabel(NULL),
	  m_pAiModelStatus(NULL),
	  m_pRefreshAiModelStatus(NULL),
	  m_pResetAiModel(NULL)
{
}

void SettingsView::BuildWidgets()
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxHORIZONTAL);

	m_pCategoryList = new wxListBox(
		this,
		wxID_ANY,
		wxDefaultPosition,
		wxSize(SETTINGS_CATEGORY_LIST_WIDTH_PX, -1),
		0,
		NULL,
		wxLB_SINGLE);
	m_pCategoryList->Append(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE));
	m_pCategoryList->Append(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL));
	m_pCategoryList->SetSelection(CATEGORY_INDEX_LANGUAGE);
	m_pCategoryList->Bind(wxEVT_LISTBOX, &SettingsView::OnCategorySelected, this);
	pRoot->Add(m_pCategoryList, 0, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);

	m_pBook = new wxSimplebook(this, wxID_ANY);
	BuildLanguagePage();
	BuildAiModelPage();
	pRoot->Add(m_pBook, 1, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);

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

	wxBoxSizer* const pPageSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
	m_pLanguageLabel = new wxStaticText(
		pPage,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_LANGUAGE_LABEL));
	pRow->Add(m_pLanguageLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);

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
	pPageSizer->Add(pRow, 0, wxALL, UI_FORM_SECTION_GAP_PX);

	pPage->SetSizer(pPageSizer);
	m_pBook->AddPage(pPage,
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE));
}

void SettingsView::BuildAiModelPage()
{
	Localization& loc = Localization::instance();
	wxScrolledWindow* const pPage = new wxScrolledWindow(m_pBook, wxID_ANY);
	pPage->SetScrollRate(0, UI_DETAIL_VIEW_SCROLL_RATE_PX);

	wxBoxSizer* const pPageSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* const pBackendRow = new wxBoxSizer(wxHORIZONTAL);
	m_pInterrogateBackendLabel = new wxStaticText(
		pPage,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_LABEL));
	pBackendRow->Add(m_pInterrogateBackendLabel,
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pInterrogateBackend = new wxChoice(pPage, GUI_ID_SETTINGS_INTERROGATE_BACKEND);
	m_pInterrogateBackend->Append(loc.GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_BOTH));
	m_pInterrogateBackend->Append(loc.GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_DD));
	m_pInterrogateBackend->Append(loc.GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_CLIP));
	m_pInterrogateBackend->SetSelection(0);
	pBackendRow->Add(m_pInterrogateBackend, 1, wxEXPAND);
	pPageSizer->Add(pBackendRow, 0, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);

	wxBoxSizer* const pPrimaryRow = new wxBoxSizer(wxHORIZONTAL);
	m_pPrimaryImageBackendLabel = new wxStaticText(
		pPage,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_LABEL));
	pPrimaryRow->Add(m_pPrimaryImageBackendLabel,
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pPrimaryImageBackend = new wxChoice(pPage, GUI_ID_SETTINGS_PRIMARY_IMAGE_BACKEND);
	/* Order matches PrimaryImageBackend enum. */
	m_pPrimaryImageBackend->Append(
		loc.GetString(STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_DD));
	m_pPrimaryImageBackend->Append(
		loc.GetString(STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_WD));
	m_pPrimaryImageBackend->SetSelection(
		static_cast<int>(PrimaryImageBackend::WdV3));
	pPrimaryRow->Add(m_pPrimaryImageBackend, 1, wxEXPAND);
	pPageSizer->Add(pPrimaryRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_FORM_MARGIN_PX);

	wxBoxSizer* const pStatusHeader = new wxBoxSizer(wxHORIZONTAL);
	m_pAiModelStatusLabel = new wxStaticText(
		pPage,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_LABEL));
	pStatusHeader->Add(m_pAiModelStatusLabel,
		1,
		wxALIGN_CENTER_VERTICAL);
	m_pRefreshAiModelStatus = new wxButton(
		pPage,
		GUI_ID_SETTINGS_REFRESH_AI_MODEL_STATUS,
		loc.GetString(STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_REFRESH_BTN));
	m_pResetAiModel = new wxButton(
		pPage,
		GUI_ID_SETTINGS_AI_MODEL_RESET,
		loc.GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_BTN));
	pStatusHeader->Add(m_pRefreshAiModelStatus, 0, wxLEFT, UI_FORM_MARGIN_PX);
	pStatusHeader->Add(m_pResetAiModel, 0, wxLEFT, UI_SECTION_SPACING_PX);
	pPageSizer->Add(pStatusHeader, 0, wxEXPAND | wxLEFT | wxRIGHT, UI_FORM_MARGIN_PX);

	m_pAiModelStatus = new wxTextCtrl(
		pPage,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pAiModelStatus->SetFont(wxFont(9, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
	m_pAiModelStatus->SetMinSize(wxSize(-1, AI_MODEL_STATUS_MIN_HEIGHT_PX));
	pPageSizer->Add(m_pAiModelStatus, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_FORM_MARGIN_PX);
	m_pRefreshAiModelStatus->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*rEvent*/) {
		SettingsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleRefreshAiModelStatus();
		}
	});
	m_pResetAiModel->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*rEvent*/) {
		SettingsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleResetAiModel();
		}
	});

	wxStaticBoxSizer* const pDdSizer = ThemeWidgets::CreateLabeledStaticBoxSizer(
		pPage,
		wxVERTICAL,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_SECTION));
	m_pDdSectionBox = pDdSizer->GetStaticBox();
	wxWindow* const pDdParent = m_pDdSectionBox;

	pDdSizer->Add(AddLabeledField(
		pDdParent,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_ROOT_LABEL),
		&m_pDdRootLabel,
		&m_pDdRoot,
		GUI_ID_SETTINGS_DD_ROOT), 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
	pDdSizer->Add(AddLabeledField(
		pDdParent,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL),
		&m_pDdProjectLabel,
		&m_pDdProject,
		GUI_ID_SETTINGS_DD_PROJECT), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	pDdSizer->Add(AddLabeledField(
		pDdParent,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_PYTHON_LABEL),
		&m_pDdPythonLabel,
		&m_pDdPython,
		GUI_ID_SETTINGS_DD_PYTHON), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	pDdSizer->Add(AddLabeledField(
		pDdParent,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_DATABASE_LABEL),
		&m_pDdDatabaseLabel,
		&m_pDdDatabase,
		GUI_ID_SETTINGS_DD_DATABASE), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	pDdSizer->Add(AddLabeledField(
		pDdParent,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_IMAGES_LABEL),
		&m_pDdImagesLabel,
		&m_pDdImages,
		GUI_ID_SETTINGS_DD_IMAGES), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	wxBoxSizer* const pThresholdRow = new wxBoxSizer(wxHORIZONTAL);
	m_pDdThresholdLabel = new wxStaticText(
		pDdParent,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_THRESHOLD_LABEL));
	pThresholdRow->Add(m_pDdThresholdLabel,
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pDdThreshold = new wxSpinCtrlDouble(
		pDdParent,
		GUI_ID_SETTINGS_DD_THRESHOLD,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(SETTINGS_SPIN_CTRL_WIDTH_PX, -1),
		wxSP_ARROW_KEYS,
		0.0,
		1.0,
		0.5,
		0.01);
	pThresholdRow->Add(m_pDdThreshold, 0, wxALIGN_CENTER_VERTICAL);
	pDdSizer->Add(pThresholdRow, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	wxBoxSizer* const pExpandedThresholdRow = new wxBoxSizer(wxHORIZONTAL);
	m_pDdExpandedThresholdLabel = new wxStaticText(
		pDdParent,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_EXPANDED_THRESHOLD_LABEL));
	pExpandedThresholdRow->Add(m_pDdExpandedThresholdLabel,
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pDdExpandedThreshold = new wxSpinCtrlDouble(
		pDdParent,
		GUI_ID_SETTINGS_DD_EXPANDED_THRESHOLD,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(SETTINGS_SPIN_CTRL_WIDTH_PX, -1),
		wxSP_ARROW_KEYS,
		0.0,
		1.0,
		0.65,
		0.01);
	pExpandedThresholdRow->Add(m_pDdExpandedThreshold, 0, wxALIGN_CENTER_VERTICAL);
	pDdSizer->Add(pExpandedThresholdRow, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	m_pDdAutoAdd = new wxCheckBox(
		pDdParent,
		GUI_ID_SETTINGS_DD_AUTO_ADD,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_AUTO_ADD_LABEL));
	pDdSizer->Add(m_pDdAutoAdd, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	m_pDdNoteLabel = new wxStaticText(
		pDdParent,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_DD_NOTE));
	pDdSizer->Add(m_pDdNoteLabel, 0, wxALL, UI_STATIC_BOX_INSET_PX);
	pPageSizer->Add(pDdSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_FORM_MARGIN_PX);

	wxStaticBoxSizer* const pClipSizer = ThemeWidgets::CreateLabeledStaticBoxSizer(
		pPage,
		wxVERTICAL,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_SECTION));
	m_pClipSectionBox = pClipSizer->GetStaticBox();
	wxWindow* const pClipParent = m_pClipSectionBox;

	wxBoxSizer* const pClipThresholdRow = new wxBoxSizer(wxHORIZONTAL);
	m_pClipThresholdLabel = new wxStaticText(
		pClipParent,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_THRESHOLD_LABEL));
	pClipThresholdRow->Add(m_pClipThresholdLabel,
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pClipThreshold = new wxSpinCtrlDouble(
		pClipParent,
		GUI_ID_SETTINGS_CLIP_THRESHOLD,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(SETTINGS_SPIN_CTRL_WIDTH_PX, -1),
		wxSP_ARROW_KEYS,
		0.0,
		1.0,
		0.22,
		0.01);
	pClipThresholdRow->Add(m_pClipThreshold, 0, wxALIGN_CENTER_VERTICAL);
	pClipSizer->Add(pClipThresholdRow, 0, wxALL, UI_STATIC_BOX_INSET_PX);

	m_pClipInterrogateDebug = new wxCheckBox(
		pClipParent,
		GUI_ID_SETTINGS_CLIP_INTERROGATE_DEBUG,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_INTERROGATE_DEBUG_LABEL));
	pClipSizer->Add(m_pClipInterrogateDebug, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	pClipSizer->Add(AddLabeledField(
		pClipParent,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_SCRIPTS_LABEL),
		&m_pClipScriptsLabel,
		&m_pClipScripts,
		GUI_ID_SETTINGS_CLIP_SCRIPTS), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	wxBoxSizer* const pPromoteRow = new wxBoxSizer(wxHORIZONTAL);
	m_pClipPromoteCountLabel = new wxStaticText(
		pClipParent,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_PROMOTE_COUNT_LABEL));
	pPromoteRow->Add(m_pClipPromoteCountLabel,
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pClipPromoteCount = new wxSpinCtrl(
		pClipParent,
		GUI_ID_SETTINGS_CLIP_PROMOTE_COUNT,
		wxEmptyString,
		wxDefaultPosition,
		wxSize(SETTINGS_SPIN_CTRL_WIDTH_PX, -1),
		wxSP_ARROW_KEYS,
		1,
		1000,
		25);
	pPromoteRow->Add(m_pClipPromoteCount, 0, wxALIGN_CENTER_VERTICAL);
	pClipSizer->Add(pPromoteRow, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	m_pClipAutoPromote = new wxCheckBox(
		pClipParent,
		GUI_ID_SETTINGS_CLIP_AUTO_PROMOTE,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_AUTO_PROMOTE_LABEL));
	pClipSizer->Add(m_pClipAutoPromote, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	m_pClipTrainLora = new wxButton(
		pClipParent,
		GUI_ID_SETTINGS_CLIP_TRAIN_LORA,
		loc.GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_BTN));
	pClipSizer->Add(m_pClipTrainLora, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	m_pClipTrainLora->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*rEvent*/) {
		SettingsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleTrainClipLora();
		}
	});
	pPageSizer->Add(pClipSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_FORM_MARGIN_PX);

	const int aiIds[] = {
		GUI_ID_SETTINGS_DD_ROOT,
		GUI_ID_SETTINGS_DD_PROJECT,
		GUI_ID_SETTINGS_DD_PYTHON,
		GUI_ID_SETTINGS_DD_DATABASE,
		GUI_ID_SETTINGS_DD_IMAGES,
		GUI_ID_SETTINGS_DD_THRESHOLD,
		GUI_ID_SETTINGS_DD_EXPANDED_THRESHOLD,
		GUI_ID_SETTINGS_DD_AUTO_ADD,
		GUI_ID_SETTINGS_INTERROGATE_BACKEND,
		GUI_ID_SETTINGS_PRIMARY_IMAGE_BACKEND,
		GUI_ID_SETTINGS_CLIP_THRESHOLD,
		GUI_ID_SETTINGS_CLIP_SCRIPTS,
		GUI_ID_SETTINGS_CLIP_PROMOTE_COUNT,
		GUI_ID_SETTINGS_CLIP_AUTO_PROMOTE,
		GUI_ID_SETTINGS_CLIP_INTERROGATE_DEBUG
	};
	for (size_t i = 0; i < sizeof(aiIds) / sizeof(aiIds[0]); ++i)
	{
		wxWindow* const pWnd = pPage->FindWindow(aiIds[i]);
		if (NULL != pWnd)
		{
			pWnd->Bind(wxEVT_TEXT, &SettingsView::OnAiModelFieldChanged, this);
			pWnd->Bind(wxEVT_CHECKBOX, &SettingsView::OnAiModelFieldChanged, this);
			pWnd->Bind(wxEVT_SPINCTRLDOUBLE, &SettingsView::OnAiModelFieldChanged, this);
			pWnd->Bind(wxEVT_SPINCTRL, &SettingsView::OnAiModelFieldChanged, this);
			pWnd->Bind(wxEVT_CHOICE, &SettingsView::OnAiModelFieldChanged, this);
		}
	}

	pPage->SetSizer(pPageSizer);
	pPage->FitInside();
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

void SettingsView::UpdateLabels()
{
	if (NULL != m_pCategoryList)
	{
		const int nCategorySel = m_pCategoryList->GetSelection();
		m_pCategoryList->Clear();
		m_pCategoryList->Append(GetString(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE));
		m_pCategoryList->Append(GetString(STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL));
		if (nCategorySel >= 0
			&& nCategorySel < static_cast<int>(m_pCategoryList->GetCount()))
		{
			m_pCategoryList->SetSelection(nCategorySel);
		}
	}

	if (NULL != m_pBook)
	{
		if (m_pBook->GetPageCount() > CATEGORY_INDEX_LANGUAGE)
		{
			m_pBook->SetPageText(
				CATEGORY_INDEX_LANGUAGE,
				GetString(STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE));
		}
		if (m_pBook->GetPageCount() > CATEGORY_INDEX_AI_MODEL)
		{
			m_pBook->SetPageText(
				CATEGORY_INDEX_AI_MODEL,
				GetString(STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL));
		}
	}

	if (NULL != m_pLanguageLabel)
	{
		m_pLanguageLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_LANGUAGE_LABEL));
	}

	if (NULL != m_pLanguageChoice)
	{
		const int nLanguageSel = m_pLanguageChoice->GetSelection();
		m_pLanguageChoice->Clear();
		const std::vector<Language> langs =
			Localization::instance().AvailableLanguages();
		for (size_t i = 0; i < langs.size(); ++i)
		{
			m_pLanguageChoice->Append(
				Localization::instance().LanguageDisplayName(langs[i]));
		}
		if (nLanguageSel >= 0
			&& nLanguageSel < static_cast<int>(m_pLanguageChoice->GetCount()))
		{
			m_pLanguageChoice->SetSelection(nLanguageSel);
		}
	}

	if (NULL != m_pDdRootLabel)
	{
		m_pDdRootLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_ROOT_LABEL));
	}
	if (NULL != m_pDdProjectLabel)
	{
		m_pDdProjectLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL));
	}
	if (NULL != m_pDdPythonLabel)
	{
		m_pDdPythonLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_PYTHON_LABEL));
	}
	if (NULL != m_pDdDatabaseLabel)
	{
		m_pDdDatabaseLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_DATABASE_LABEL));
	}
	if (NULL != m_pDdImagesLabel)
	{
		m_pDdImagesLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_IMAGES_LABEL));
	}
	if (NULL != m_pAiModelStatusLabel)
	{
		m_pAiModelStatusLabel->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_LABEL));
	}
	if (NULL != m_pRefreshAiModelStatus)
	{
		m_pRefreshAiModelStatus->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_REFRESH_BTN));
	}
	if (NULL != m_pResetAiModel)
	{
		m_pResetAiModel->SetLabel(GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_BTN));
	}
	if (NULL != m_pDdThresholdLabel)
	{
		m_pDdThresholdLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_THRESHOLD_LABEL));
	}
	if (NULL != m_pDdExpandedThresholdLabel)
	{
		m_pDdExpandedThresholdLabel->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_DD_EXPANDED_THRESHOLD_LABEL));
	}
	if (NULL != m_pDdAutoAdd)
	{
		m_pDdAutoAdd->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_AUTO_ADD_LABEL));
	}
	if (NULL != m_pInterrogateBackendLabel)
	{
		m_pInterrogateBackendLabel->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_LABEL));
	}
	if (NULL != m_pInterrogateBackend)
	{
		const int nBackendSel = m_pInterrogateBackend->GetSelection();
		m_pInterrogateBackend->Clear();
		m_pInterrogateBackend->Append(
			GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_BOTH));
		m_pInterrogateBackend->Append(
			GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_DD));
		m_pInterrogateBackend->Append(
			GetString(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_CLIP));
		if (nBackendSel >= 0
			&& nBackendSel < static_cast<int>(m_pInterrogateBackend->GetCount()))
		{
			m_pInterrogateBackend->SetSelection(nBackendSel);
		}
	}
	if (NULL != m_pPrimaryImageBackendLabel)
	{
		m_pPrimaryImageBackendLabel->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_LABEL));
	}
	if (NULL != m_pPrimaryImageBackend)
	{
		const int nPrimarySel = m_pPrimaryImageBackend->GetSelection();
		m_pPrimaryImageBackend->Clear();
		m_pPrimaryImageBackend->Append(
			GetString(STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_DD));
		m_pPrimaryImageBackend->Append(
			GetString(STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_WD));
		if (nPrimarySel >= 0
			&& nPrimarySel < static_cast<int>(m_pPrimaryImageBackend->GetCount()))
		{
			m_pPrimaryImageBackend->SetSelection(nPrimarySel);
		}
	}
	if (NULL != m_pClipThresholdLabel)
	{
		m_pClipThresholdLabel->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_CLIP_THRESHOLD_LABEL));
	}
	if (NULL != m_pClipInterrogateDebug)
	{
		m_pClipInterrogateDebug->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_CLIP_INTERROGATE_DEBUG_LABEL));
	}
	if (NULL != m_pClipScriptsLabel)
	{
		m_pClipScriptsLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_CLIP_SCRIPTS_LABEL));
	}
	if (NULL != m_pClipPromoteCountLabel)
	{
		m_pClipPromoteCountLabel->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_CLIP_PROMOTE_COUNT_LABEL));
	}
	if (NULL != m_pClipAutoPromote)
	{
		m_pClipAutoPromote->SetLabel(
			GetString(STRING_ID::STR_SETTINGS_CLIP_AUTO_PROMOTE_LABEL));
	}
	if (NULL != m_pClipTrainLora)
	{
		m_pClipTrainLora->SetLabel(GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_BTN));
	}
	if (NULL != m_pDdNoteLabel)
	{
		m_pDdNoteLabel->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_NOTE));
	}
	if (NULL != m_pDdSectionBox)
	{
		m_pDdSectionBox->SetLabel(GetString(STRING_ID::STR_SETTINGS_DD_SECTION));
	}
	if (NULL != m_pClipSectionBox)
	{
		m_pClipSectionBox->SetLabel(GetString(STRING_ID::STR_SETTINGS_CLIP_SECTION));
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
void SettingsView::SetDeepDanbooruExpandedThreshold(float f)
{
	if (NULL != m_pDdExpandedThreshold) { m_pDdExpandedThreshold->SetValue(f); }
}
void SettingsView::SetDeepDanbooruAutoAdd(bool b)
{
	if (NULL != m_pDdAutoAdd) { m_pDdAutoAdd->SetValue(b); }
}
void SettingsView::SetInterrogateBackendIndex(int nIndex)
{
	if (NULL != m_pInterrogateBackend && nIndex >= 0
		&& nIndex < static_cast<int>(m_pInterrogateBackend->GetCount()))
	{
		m_pInterrogateBackend->SetSelection(nIndex);
	}
}
void SettingsView::SetPrimaryImageBackendIndex(int nIndex)
{
	if (NULL != m_pPrimaryImageBackend && nIndex >= 0
		&& nIndex < static_cast<int>(m_pPrimaryImageBackend->GetCount()))
	{
		m_pPrimaryImageBackend->SetSelection(nIndex);
	}
}
void SettingsView::SetClipThreshold(float f)
{
	if (NULL != m_pClipThreshold) { m_pClipThreshold->SetValue(f); }
}
void SettingsView::SetClipScriptsDir(const std::string& s)
{
	if (NULL != m_pClipScripts) { m_pClipScripts->SetValue(wxString(s.c_str(), wxConvUTF8)); }
}
void SettingsView::SetClipPromoteAcceptCount(int n)
{
	if (NULL != m_pClipPromoteCount) { m_pClipPromoteCount->SetValue(n); }
}
void SettingsView::SetClipAutoPromote(bool b)
{
	if (NULL != m_pClipAutoPromote) { m_pClipAutoPromote->SetValue(b); }
}
void SettingsView::SetClipInterrogateDebug(bool b)
{
	if (NULL != m_pClipInterrogateDebug) { m_pClipInterrogateDebug->SetValue(b); }
}

void SettingsView::SetAiModelStatusReport(const wxString& sReport)
{
	if (NULL != m_pAiModelStatus)
	{
		m_pAiModelStatus->SetValue(sReport);
	}
	wxScrolledWindow* const pScroll =
		wxDynamicCast(m_pAiModelStatus ? m_pAiModelStatus->GetParent() : NULL,
			wxScrolledWindow);
	if (NULL != pScroll)
	{
		pScroll->FitInside();
	}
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
float SettingsView::GetDeepDanbooruExpandedThreshold() const
{
	return (NULL != m_pDdExpandedThreshold) ? static_cast<float>(m_pDdExpandedThreshold->GetValue()) : 0.65f;
}
bool SettingsView::GetDeepDanbooruAutoAdd() const
{
	return (NULL != m_pDdAutoAdd) && m_pDdAutoAdd->GetValue();
}
int SettingsView::GetInterrogateBackendIndex() const
{
	return (NULL != m_pInterrogateBackend) ? m_pInterrogateBackend->GetSelection() : 0;
}
int SettingsView::GetPrimaryImageBackendIndex() const
{
	return (NULL != m_pPrimaryImageBackend) ? m_pPrimaryImageBackend->GetSelection() : 0;
}
float SettingsView::GetClipThreshold() const
{
	return (NULL != m_pClipThreshold) ? static_cast<float>(m_pClipThreshold->GetValue()) : 0.22f;
}
std::string SettingsView::GetClipScriptsDir() const
{
	return (NULL != m_pClipScripts) ? m_pClipScripts->GetValue().ToStdString() : std::string();
}
int SettingsView::GetClipPromoteAcceptCount() const
{
	return (NULL != m_pClipPromoteCount) ? m_pClipPromoteCount->GetValue() : 25;
}
bool SettingsView::GetClipAutoPromote() const
{
	return (NULL != m_pClipAutoPromote) && m_pClipAutoPromote->GetValue();
}
bool SettingsView::GetClipInterrogateDebug() const
{
	return (NULL != m_pClipInterrogateDebug) && m_pClipInterrogateDebug->GetValue();
}

void SettingsView::OnCategorySelected(wxCommandEvent& rEvent)
{
	const int nIdx = rEvent.GetSelection();
	if (nIdx >= 0 && NULL != m_pBook)
	{
		m_pBook->SetSelection(nIdx);
	}

	SettingsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleCategoryChanged(nIdx);
	}
}

void SettingsView::OnLanguageChoice(wxCommandEvent& rEvent)
{
	SettingsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleLanguageChoice(rEvent.GetSelection());
	}
}

void SettingsView::OnAiModelFieldChanged(wxCommandEvent& /*rEvent*/)
{
	SettingsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleAiModelChanged();
	}
}
