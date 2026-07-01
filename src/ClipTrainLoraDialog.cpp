#include "ClipTrainLoraDialog.h"

#include "BufferSizes.h"
#include "Localization.h"
#include "Theme.h"
#include "UiLayout.h"

#include <cstdio>

#include <wx/button.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/statbox.h>

namespace {

wxString ToWx(const std::string& s)
{
	return wxString(s.c_str(), wxConvUTF8);
}

const int CLIP_TRAIN_DIALOG_WIDTH_PX       = 720;
const int CLIP_TRAIN_DIALOG_HEIGHT_PX      = 640;
const int CLIP_TRAIN_DIALOG_MIN_WIDTH_PX   = 680;
const int CLIP_TRAIN_DIALOG_MIN_HEIGHT_PX  = 520;
const int CLIP_TRAIN_LIST_MIN_HEIGHT_PX    = 96;
const int CLIP_TRAIN_LIST_COLUMN_MIN_WIDTH = 280;

void WrapStaticText(wxStaticText* pText, int nMaxWidth)
{
	if (NULL != pText && nMaxWidth > 0)
	{
		pText->Wrap(nMaxWidth);
	}
}

} // namespace

ClipTrainLoraDialog::ClipTrainLoraDialog(
	wxWindow* pParent,
	const ClipTrainLoraPreview& rPreview)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_CLIP_TRAIN_TITLE),
		wxDefaultPosition,
		wxSize(CLIP_TRAIN_DIALOG_WIDTH_PX, CLIP_TRAIN_DIALOG_HEIGHT_PX),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_preview(rPreview),
	  m_pIntro(NULL),
	  m_pSummary(NULL),
	  m_pSkippedNote(NULL),
	  m_pParamsNote(NULL),
	  m_pStepsNote(NULL),
	  m_pPairList(NULL),
	  m_pTagList(NULL),
	  m_pStartBtn(NULL)
{
	Localization& loc = Localization::instance();

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	m_pIntro = new wxStaticText(
		this,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_INTRO));
	pRoot->Add(m_pIntro, 0, wxEXPAND | wxALL, UI_DIALOG_MARGIN_PX);

	wxStaticBoxSizer* const pPathsBox = new wxStaticBoxSizer(
		wxVERTICAL,
		this,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_PATHS_SECTION));

	AddPathRow(
		pPathsBox,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_FEEDBACK_DB_LABEL),
		m_preview.sFeedbackDbPath);
	AddPathRow(
		pPathsBox,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_PYTHON_LABEL),
		m_preview.sPythonPath);
	AddPathRow(
		pPathsBox,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_SCRIPT_LABEL),
		m_preview.sScriptPath);
	AddPathRow(
		pPathsBox,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_OUTPUT_LABEL),
		m_preview.sOutputPath);

	char szModel[CLIP_TRAIN_MODEL_PATH_BUF_SIZE];
	snprintf(
		szModel,
		sizeof(szModel),
		"%s / %s",
		m_preview.sClipModel.c_str(),
		m_preview.sClipPretrained.c_str());
	AddPathRow(
		pPathsBox,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_MODEL_LABEL),
		szModel);

	pRoot->Add(pPathsBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DIALOG_MARGIN_PX);

	wxStaticBoxSizer* const pDataBox = new wxStaticBoxSizer(
		wxVERTICAL,
		this,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_DATA_SECTION));

	const int nPairCount = static_cast<int>(m_preview.pairLines.size());
	m_pSummary = new wxStaticText(this, wxID_ANY, wxEmptyString);
	if (m_preview.bBlocked && !m_preview.bScriptExists)
	{
		m_pSummary->SetLabel(loc.GetString(STRING_ID::STR_CLIP_TRAIN_SCRIPT_MISSING));
	}
	else if (m_preview.bBlocked)
	{
		m_pSummary->SetLabel(
			wxString::Format(
				loc.GetString(STRING_ID::STR_CLIP_TRAIN_BLOCKED_FMT),
				nPairCount,
				ClipTrainLoraPreview::MIN_PAIRS));
	}
	else
	{
		m_pSummary->SetLabel(
			wxString::Format(
				loc.GetString(STRING_ID::STR_CLIP_TRAIN_SUMMARY_FMT),
				nPairCount,
				m_preview.nUniqueImages,
				static_cast<int>(m_preview.tagSummaries.size())));
	}
	pDataBox->Add(m_pSummary, 0, wxEXPAND | wxBOTTOM, UI_SECTION_SPACING_PX);

	if (m_preview.nRejectedRows > 0 || m_preview.nMissingFileRows > 0)
	{
		m_pSkippedNote = new wxStaticText(this, wxID_ANY, wxEmptyString);
		m_pSkippedNote->SetLabel(
			wxString::Format(
				loc.GetString(STRING_ID::STR_CLIP_TRAIN_SKIPPED_FMT),
				m_preview.nRejectedRows,
				m_preview.nMissingFileRows));
		pDataBox->Add(m_pSkippedNote, 0, wxEXPAND | wxBOTTOM, UI_SECTION_SPACING_PX);
	}

	wxBoxSizer* const pLists = new wxBoxSizer(wxHORIZONTAL);

	wxBoxSizer* const pPairCol = new wxBoxSizer(wxVERTICAL);
	pPairCol->Add(
		new wxStaticText(
			this,
			wxID_ANY,
			loc.GetString(STRING_ID::STR_CLIP_TRAIN_PAIRS_LABEL)),
		0,
		wxBOTTOM,
		UI_LABEL_BOTTOM_MARGIN_PX);
	m_pPairList = new wxListBox(
		this,
		wxID_ANY,
		wxDefaultPosition,
		wxSize(CLIP_TRAIN_LIST_COLUMN_MIN_WIDTH, CLIP_TRAIN_LIST_MIN_HEIGHT_PX));
	for (size_t i = 0; i < m_preview.pairLines.size(); ++i)
	{
		m_pPairList->Append(ToWx(m_preview.pairLines[i]));
	}
	if (0 == m_preview.pairLines.size())
	{
		m_pPairList->Append(loc.GetString(STRING_ID::STR_CLIP_TRAIN_NO_PAIRS));
		m_pPairList->Disable();
	}
	pPairCol->Add(m_pPairList, 1, wxEXPAND);
	pLists->Add(pPairCol, 1, wxEXPAND | wxRIGHT, UI_LIST_COLUMN_GAP_PX);

	wxBoxSizer* const pTagCol = new wxBoxSizer(wxVERTICAL);
	pTagCol->Add(
		new wxStaticText(
			this,
			wxID_ANY,
			loc.GetString(STRING_ID::STR_CLIP_TRAIN_TAGS_LABEL)),
		0,
		wxBOTTOM,
		UI_LABEL_BOTTOM_MARGIN_PX);
	m_pTagList = new wxListBox(
		this,
		wxID_ANY,
		wxDefaultPosition,
		wxSize(CLIP_TRAIN_LIST_COLUMN_MIN_WIDTH, CLIP_TRAIN_LIST_MIN_HEIGHT_PX));
	for (size_t i = 0; i < m_preview.tagSummaries.size(); ++i)
	{
		const ClipTrainLoraTagSummary& tag = m_preview.tagSummaries[i];
		m_pTagList->Append(
			wxString::Format(
				wxT("%s (%d)"),
				ToWx(tag.sTag),
				tag.nPairCount));
	}
	if (0 == m_preview.tagSummaries.size())
	{
		m_pTagList->Append(loc.GetString(STRING_ID::STR_CLIP_TRAIN_NO_TAGS));
		m_pTagList->Disable();
	}
	pTagCol->Add(m_pTagList, 1, wxEXPAND);
	pLists->Add(pTagCol, 1, wxEXPAND);

	pDataBox->Add(pLists, 1, wxEXPAND);
	pRoot->Add(pDataBox, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DIALOG_MARGIN_PX);

	wxStaticBoxSizer* const pParamsBox = new wxStaticBoxSizer(
		wxVERTICAL,
		this,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_PARAMS_SECTION));

	m_pParamsNote = new wxStaticText(this, wxID_ANY, wxEmptyString);
	m_pParamsNote->SetLabel(
		wxString::Format(
			loc.GetString(STRING_ID::STR_CLIP_TRAIN_PARAMS_FMT),
			m_preview.nEpochs,
			static_cast<double>(m_preview.fLearningRate)));
	pParamsBox->Add(m_pParamsNote, 0, wxEXPAND | wxBOTTOM, UI_SECTION_SPACING_PX);

	m_pStepsNote = new wxStaticText(
		this,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_CLIP_TRAIN_STEPS_NOTE));
	pParamsBox->Add(m_pStepsNote, 0, wxEXPAND);
	pRoot->Add(pParamsBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DIALOG_MARGIN_PX);

	wxStdDialogButtonSizer* const pButtons = new wxStdDialogButtonSizer();
	pButtons->AddButton(new wxButton(this, wxID_OK));
	pButtons->AddButton(new wxButton(this, wxID_CANCEL));
	pButtons->Realize();
	m_pStartBtn = pButtons->GetAffirmativeButton();
	if (NULL != m_pStartBtn)
	{
		m_pStartBtn->SetLabel(loc.GetString(STRING_ID::STR_CLIP_TRAIN_START_BTN));
		if (m_preview.bBlocked)
		{
			m_pStartBtn->Disable();
		}
	}
	pRoot->Add(pButtons, 0, wxEXPAND | wxALL, UI_DIALOG_MARGIN_PX);

	SetSizer(pRoot);
	SetMinSize(wxSize(CLIP_TRAIN_DIALOG_MIN_WIDTH_PX, CLIP_TRAIN_DIALOG_MIN_HEIGHT_PX));
	Layout();

	WrapIntroTexts(GetClientSize().GetWidth() - UI_WRAP_CLIENT_INSET_PX);
	Layout();

	Centre();
}

bool ClipTrainLoraDialog::IsTrainingBlocked() const
{
	return m_preview.bBlocked;
}

void ClipTrainLoraDialog::AddPathRow(
	wxSizer* pParentSizer,
	const wxString& sLabel,
	const std::string& sValue)
{
	wxBoxSizer* const pRow = new wxBoxSizer(wxVERTICAL);
	pRow->Add(new wxStaticText(this, wxID_ANY, sLabel), 0, wxBOTTOM, UI_LABEL_TIGHT_BOTTOM_PX);
	wxStaticText* const pValue = new wxStaticText(this, wxID_ANY, ToWx(sValue));
	pRow->Add(pValue, 0, wxEXPAND);
	pParentSizer->Add(pRow, 0, wxEXPAND | wxBOTTOM, UI_SECTION_SPACING_PX);
	m_pathValueLabels.push_back(pValue);
}

void ClipTrainLoraDialog::WrapIntroTexts(int nMaxWidth)
{
	WrapStaticText(m_pIntro, nMaxWidth);
	WrapStaticText(m_pSummary, nMaxWidth);
	WrapStaticText(m_pSkippedNote, nMaxWidth);
	WrapStaticText(m_pParamsNote, nMaxWidth);
	WrapStaticText(m_pStepsNote, nMaxWidth);
	for (size_t i = 0; i < m_pathValueLabels.size(); ++i)
	{
		WrapStaticText(m_pathValueLabels[i], nMaxWidth);
	}
}
