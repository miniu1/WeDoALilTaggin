#include "DeepDanbooruTrainDialog.h"

#include "Localization.h"
#include "Theme.h"
#include "UiIds.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/checklst.h>
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/statbox.h>
#include <vector>

namespace {

wxString ToWx(const std::string& s)
{
	return wxString(s.c_str(), wxConvUTF8);
}

const int PENDING_LIST_MIN_HEIGHT_PX  = 128;
const int COVERAGE_LIST_MIN_HEIGHT_PX = 112;
const int OUTCOME_LIST_MIN_HEIGHT_PX  = 96;
const int TRAIN_DIALOG_WIDTH_PX       = 760;
const int TRAIN_DIALOG_HEIGHT_PX      = 680;
const int TRAIN_DIALOG_MIN_WIDTH_PX   = 720;
const int TRAIN_DIALOG_MIN_HEIGHT_PX  = 480;
const int CONTENT_MARGIN_PX           = 12;
const int TRAIN_DIALOG_SCROLL_RATE_PX = 12;

const int ASSESSMENT_BADGE_MIN_HEIGHT_PX    = 56;
const int ASSESSMENT_HELP_BTN_SIZE_PX       = 28;
const int EPOCH_SPIN_WIDTH_PX               = 100;
const int LR_SPIN_WIDTH_PX                  = 120;
const int DD_TRAIN_DEFAULT_MAX_EPOCHS       = 10;
const int DD_RECOMMENDED_TRAINING_DB_IMAGES = 100;
const int BADGE_WRAP_RIGHT_RESERVE_PX       = 220;
const int BADGE_WRAP_MIN_WIDTH_PX           = 240;
const int WRAP_EXTRA_INSET_PX               = 16;

const int LISTBOX_STYLE = wxLB_ALWAYS_SB | wxLB_HSCROLL;
const int FILE_CHECKLIST_STYLE = wxLB_ALWAYS_SB;

const double TRAIN_LR_SPIN_MIN  = 0.00001;
const double TRAIN_LR_SPIN_MAX  = 10.0;
const double TRAIN_LR_SPIN_STEP = 0.01;

wxStaticText* NewWrapStaticText(wxWindow* pParent, const wxString& sLabel = wxEmptyString)
{
	return new wxStaticText(
		pParent,
		wxID_ANY,
		sLabel,
		wxDefaultPosition,
		wxDefaultSize,
		wxST_NO_AUTORESIZE);
}

void WrapStaticText(wxStaticText* pText, const wxString& sUnwrapped, int nMaxWidth)
{
	if (NULL != pText && nMaxWidth > 0)
	{
		pText->SetLabel(sUnwrapped);
		pText->Wrap(nMaxWidth);
		const wxSize best = pText->GetBestSize();
		pText->SetMinSize(wxSize(nMaxWidth, best.GetHeight()));
	}
}

wxListBox* NewScrollListBox(wxWindow* pParent, int nMinHeightPx)
{
	wxListBox* const pList = new wxListBox(
		pParent,
		wxID_ANY,
		wxDefaultPosition,
		wxDefaultSize,
		0,
		NULL,
		LISTBOX_STYLE);
	pList->SetMinSize(wxSize(-1, nMinHeightPx));
	return pList;
}

wxString ModeLabel(const DeepDanbooruTrainMode mode)
{
	switch (mode)
	{
	case DeepDanbooruTrainMode::FullFinetune:
		return wxString("Full fine-tune");
	case DeepDanbooruTrainMode::PartialIdealButUnavailable:
		return wxString("Partial (ideal, unavailable)");
	case DeepDanbooruTrainMode::HeadOnly:
	default:
		return wxString("Head-only");
	}
}

void AssessmentBadgeColours(
	const DeepDanbooruTrainReadinessLevel level,
	const bool bDark,
	wxColour* pBackground,
	wxColour* pForeground)
{
	switch (level)
	{
	case DeepDanbooruTrainReadinessLevel::Blocked:
		*pBackground = bDark ? wxColour(92, 36, 36) : wxColour(255, 220, 220);
		*pForeground = bDark ? wxColour(255, 190, 190) : wxColour(120, 20, 20);
		break;
	case DeepDanbooruTrainReadinessLevel::Insufficient:
		*pBackground = bDark ? wxColour(92, 52, 20) : wxColour(255, 232, 200);
		*pForeground = bDark ? wxColour(255, 210, 150) : wxColour(120, 60, 0);
		break;
	case DeepDanbooruTrainReadinessLevel::Marginal:
		*pBackground = bDark ? wxColour(88, 76, 20) : wxColour(255, 248, 200);
		*pForeground = bDark ? wxColour(255, 235, 140) : wxColour(100, 80, 0);
		break;
	case DeepDanbooruTrainReadinessLevel::Good:
	default:
		*pBackground = bDark ? wxColour(24, 72, 44) : wxColour(210, 245, 220);
		*pForeground = bDark ? wxColour(170, 240, 190) : wxColour(20, 90, 40);
		break;
	}
}

wxString AssessmentTierLabel(
	Localization& loc,
	const DeepDanbooruTrainReadinessLevel level)
{
	switch (level)
	{
	case DeepDanbooruTrainReadinessLevel::Blocked:
		return loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_BLOCKED);
	case DeepDanbooruTrainReadinessLevel::Insufficient:
		return loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_INSUFFICIENT);
	case DeepDanbooruTrainReadinessLevel::Marginal:
		return loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_MARGINAL);
	case DeepDanbooruTrainReadinessLevel::Good:
	default:
		return loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_GOOD);
	}
}

bool IsTagCoverageAttentionWorthy(const PendingTagCoverage& row)
{
	if (row.bIsNewTag)
	{
		return row.nPositivePendingFiles > 0;
	}
	return row.nPositivePendingFiles > 0
		&& row.nPositivePendingFiles < DD_FINETUNE_GOOD_POSITIVES_PER_TAG;
}

int CountDeferredNewTagsOnSelection(
	const std::vector<PendingTagCoverage>& rCoverage)
{
	int nDeferred = 0;
	for (size_t i = 0; i < rCoverage.size(); ++i)
	{
		const PendingTagCoverage& row = rCoverage[i];
		if (row.bIsNewTag && 0 == row.nPositivePendingFiles)
		{
			++nDeferred;
		}
	}
	return nDeferred;
}

wxString FormatTagCoverageRow(
	Localization& loc,
	const PendingTagCoverage& row,
	const int nPendingFiles)
{
	wxString sSuffix;
	if (row.bIsNewTag)
	{
		sSuffix += loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NEW_SUFFIX);
		if (row.nPositivePendingFiles < DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG)
		{
			sSuffix += loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_BELOW_MIN_SUFFIX);
		}
	}
	else if (row.nPositivePendingFiles < DD_FINETUNE_MIN_POSITIVES_PER_TAG)
	{
		sSuffix += loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_BELOW_MIN_SUFFIX);
	}
	else if (row.nPositivePendingFiles < DD_FINETUNE_GOOD_POSITIVES_PER_TAG)
	{
		sSuffix += loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_EXISTING_THIN_SUFFIX);
	}
	return wxString::Format(
		loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_FMT),
		ToWx(row.sTag),
		row.nPositivePendingFiles,
		nPendingFiles,
		sSuffix);
}

wxString FormatOutcomeRow(
	Localization& loc,
	const DeepDanbooruTrainTagOutcomeRow& row)
{
	return wxString::Format(
		loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_TAG_ROW_FMT),
		ToWx(row.sTag),
		row.nSelectedImages);
}

class TrainFileCheckListBox : public wxCheckListBox
{
public:
	TrainFileCheckListBox(
		wxWindow*          pParent,
		wxWindowID         id,
		const wxPoint&     pos = wxDefaultPosition,
		const wxSize&      size = wxDefaultSize,
		int                nStrings = 0,
		const wxString*    rChoices = NULL,
		long               style = 0,
		const wxValidator& validator = wxDefaultValidator,
		const wxString&    name = wxListBoxNameStr)
		: wxCheckListBox(
			pParent,
			id,
			pos,
			size,
			nStrings,
			rChoices,
			style,
			validator,
			name),
		  m_bAllowUnsafeCheck(false),
		  m_nHoverItem(-1)
	{
		Bind(wxEVT_MOTION, &TrainFileCheckListBox::OnMotion, this);
		Bind(wxEVT_LEAVE_WINDOW, &TrainFileCheckListBox::OnLeaveWindow, this);
	}

	void SetItemSelectable(unsigned int item, bool selectable)
	{
		if (item >= m_itemSelectable.size())
		{
			m_itemSelectable.resize(item + 1, true);
		}
		m_itemSelectable[item] = selectable;
	}

	bool IsItemSelectable(unsigned int item) const
	{
		return item >= m_itemSelectable.size() || m_itemSelectable[item];
	}

	void SetAllowUnsafeCheck(bool allow)
	{
		m_bAllowUnsafeCheck = allow;
	}

	virtual void Check(unsigned int item, bool check = true) wxOVERRIDE
	{
		if (check && !m_bAllowUnsafeCheck && !IsItemSelectable(item))
		{
			wxCheckListBox::Check(item, false);
			return;
		}
		wxCheckListBox::Check(item, check);
	}

	void OnMotion(wxMouseEvent& rEvent)
	{
		const int nHit = HitTest(rEvent.GetPosition());
		if (nHit == m_nHoverItem)
		{
			rEvent.Skip();
			return;
		}

		m_nHoverItem = nHit;
		if (nHit >= 0 && static_cast<unsigned int>(nHit) < GetCount())
		{
			SetToolTip(GetString(static_cast<unsigned int>(nHit)));
		}
		else
		{
			UnsetToolTip();
		}
		rEvent.Skip();
	}

	void OnLeaveWindow(wxMouseEvent& rEvent)
	{
		m_nHoverItem = -1;
		UnsetToolTip();
		rEvent.Skip();
	}

private:
	std::vector<bool> m_itemSelectable;
	bool              m_bAllowUnsafeCheck;
	int               m_nHoverItem;
};

wxCheckListBox* NewFileCheckListBox(wxWindow* pParent, int nMinHeightPx)
{
	TrainFileCheckListBox* const pList = new TrainFileCheckListBox(
		pParent,
		GUI_ID_DD_TRAIN_FILE_LIST,
		wxDefaultPosition,
		wxDefaultSize,
		0,
		NULL,
		FILE_CHECKLIST_STYLE);
	pList->SetMinSize(wxSize(-1, nMinHeightPx));
	return pList;
}

wxString FormatFileChecklistLabel(
	Localization& loc,
	const PendingFileTrainEntry& entry,
	bool bSelectable)
{
	wxString sLabel = ToWx(entry.sDisplayLine) + wxS(" — ");
	switch (entry.status)
	{
	case PendingFileTrainStatus::BlockedNewTagCoverage:
		sLabel += wxString::Format(
			loc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_BLOCKED_FMT),
			ToWx(entry.sStatusNote));
		break;
	case PendingFileTrainStatus::NoTrainingData:
		sLabel += loc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_NO_DATA);
		break;
	case PendingFileTrainStatus::NotSelected:
		sLabel += loc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_NOT_SELECTED);
		break;
	case PendingFileTrainStatus::Ready:
	default:
		sLabel += loc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_READY);
		break;
	}

	if (!bSelectable)
	{
		sLabel = wxS("◌ ") + sLabel;
	}
	return sLabel;
}

bool IsFileChecklistItemSelectable(
	const PendingFileTrainEntry& entry,
	bool                         bOverrideSafeguards)
{
	if (NULL == entry.file)
	{
		return false;
	}
	if (bOverrideSafeguards)
	{
		return true;
	}
	return PendingFileTrainStatus::NoTrainingData != entry.status
		&& PendingFileTrainStatus::BlockedNewTagCoverage != entry.status;
}

} // namespace

DeepDanbooruTrainDialog::DeepDanbooruTrainDialog(
	wxWindow* pParent,
	const DeepDanbooruTrainPreview& rPreview)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		Localization::instance().GetString(STRING_ID::STR_DD_TRAIN_TITLE),
		wxDefaultPosition,
		wxSize(TRAIN_DIALOG_WIDTH_PX, TRAIN_DIALOG_HEIGHT_PX),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_preview(rPreview),
	  m_recommended(rPreview.recommended),
	  m_readiness(rPreview.readiness),
	  m_pScroll(NULL),
	  m_pScrollContent(NULL),
	  m_pIntro(NULL),
	  m_pReadinessBanner(NULL),
	  m_pSupervisionWarning(NULL),
	  m_pAssessmentBadge(NULL),
	  m_pAssessmentTier(NULL),
	  m_pAssessmentDetail(NULL),
	  m_pAssessmentHelpBtn(NULL),
	  m_pModelStatus(NULL),
	  m_pFileCheckList(NULL),
	  m_pTagList(NULL),
	  m_pTagCoverageList(NULL),
	  m_pTagCoverageIntro(NULL),
	  m_pTagCoverageHiddenNote(NULL),
	  m_pPendingSummary(NULL),
	  m_pFeedbackSummary(NULL),
	  m_pFeedbackList(NULL),
	  m_pModeRecommended(NULL),
	  m_pModeNote(NULL),
	  m_pParamsRationale(NULL),
	  m_pEpochSpin(NULL),
	  m_pLrSpin(NULL),
	  m_pHeadOnlyCheck(NULL),
	  m_pNewImagesOnlyCheck(NULL),
	  m_pOverrideSafeguardsCheck(NULL),
	  m_pResetParamsBtn(NULL),
	  m_pStepsNote(NULL),
	  m_pOutcomeSummary(NULL),
	  m_pOutcomeIntro(NULL),
	  m_pOutcomeExpandNote(NULL),
	  m_pOutcomeNewTagsList(NULL),
	  m_pOutcomeFineTuneTagsList(NULL),
	  m_pStartBtn(NULL)
{
	Localization& loc = Localization::instance();
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);

	m_pScroll = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
	m_pScroll->SetScrollRate(0, TRAIN_DIALOG_SCROLL_RATE_PX);
	m_pScroll->SetBackgroundColour(GetBackgroundColour());

	m_pScrollContent = new wxPanel(m_pScroll, wxID_ANY);
	m_pScrollContent->SetBackgroundColour(GetBackgroundColour());

	wxBoxSizer* const pContent = new wxBoxSizer(wxVERTICAL);

	m_pIntro = NewWrapStaticText(m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_INTRO));
	pContent->Add(m_pIntro, 0, wxEXPAND | wxALL, CONTENT_MARGIN_PX);

	m_pReadinessBanner = NewWrapStaticText(m_pScrollContent);
	pContent->Add(m_pReadinessBanner, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	m_pSupervisionWarning = NewWrapStaticText(m_pScrollContent);
	m_pSupervisionWarning->Hide();
	pContent->Add(m_pSupervisionWarning, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	wxStaticBoxSizer* const pProjectBox = new wxStaticBoxSizer(
		wxVERTICAL, m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_PROJECT_SECTION));
	AddPathRow(pProjectBox, loc.GetString(STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL), rPreview.sProjectPath, NULL);
	AddPathRow(pProjectBox, loc.GetString(STRING_ID::STR_DD_TRAIN_MODEL_LABEL), rPreview.sModelPath, &m_pModelStatus);
	if (NULL != m_pModelStatus)
	{
		const STRING_ID kStatusId = rPreview.bModelExists
			? STRING_ID::STR_DD_TRAIN_MODEL_EXISTS
			: STRING_ID::STR_DD_TRAIN_MODEL_MISSING;
		const wxString sStatus = m_pModelStatus->GetLabel()
			+ wxS("  ") + loc.GetString(kStatusId);
		m_pModelStatus->SetLabel(sStatus);
		if (!m_pathValueSources.empty())
		{
			m_pathValueSources.back() = std::string(sStatus.utf8_str());
		}
	}
	pContent->Add(pProjectBox, 0, wxEXPAND | wxLEFT | wxRIGHT, CONTENT_MARGIN_PX);

	wxStaticBoxSizer* const pPendingBox = new wxStaticBoxSizer(
		wxVERTICAL, m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_PENDING_SECTION));
	m_pPendingSummary = NewWrapStaticText(m_pScrollContent);
	pPendingBox->Add(m_pPendingSummary, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);

	wxBoxSizer* const pListsRow = new wxBoxSizer(wxHORIZONTAL);
	m_pFileCheckList = NewFileCheckListBox(m_pScrollContent, PENDING_LIST_MIN_HEIGHT_PX);
	for (size_t i = 0; i < m_preview.pendingFiles.size(); ++i)
	{
		const bool bSelectable = IsFileChecklistItemSelectable(
			m_preview.pendingFiles[i],
			false);
		m_pFileCheckList->Append(FormatFileChecklistLabel(
			loc,
			m_preview.pendingFiles[i],
			bSelectable));
	}
	wxBoxSizer* const pFilesCol = new wxBoxSizer(wxVERTICAL);
	pFilesCol->Add(new wxStaticText(m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_FILES_LABEL)), 0, wxBOTTOM, UI_LABEL_BOTTOM_MARGIN_PX);
	wxBoxSizer* const pFileSelectBtns = new wxBoxSizer(wxHORIZONTAL);
	pFileSelectBtns->Add(new wxButton(m_pScrollContent, GUI_ID_DD_TRAIN_SELECT_ALL,
		loc.GetString(STRING_ID::STR_DD_TRAIN_SELECT_ALL_BTN)), 0, wxRIGHT, UI_LABEL_BOTTOM_MARGIN_PX);
	pFileSelectBtns->Add(new wxButton(m_pScrollContent, GUI_ID_DD_TRAIN_SELECT_NONE,
		loc.GetString(STRING_ID::STR_DD_TRAIN_SELECT_NONE_BTN)), 0, wxRIGHT, UI_LABEL_BOTTOM_MARGIN_PX);
	pFileSelectBtns->Add(new wxButton(m_pScrollContent, GUI_ID_DD_TRAIN_SELECT_TRAINABLE,
		loc.GetString(STRING_ID::STR_DD_TRAIN_SELECT_TRAINABLE_BTN)), 0);
	pFilesCol->Add(pFileSelectBtns, 0, wxBOTTOM, UI_LABEL_BOTTOM_MARGIN_PX);
	m_pOverrideSafeguardsCheck = new wxCheckBox(
		m_pScrollContent,
		GUI_ID_DD_TRAIN_OVERRIDE_SAFEGUARDS,
		loc.GetString(STRING_ID::STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_LABEL));
	m_pOverrideSafeguardsCheck->SetToolTip(
		loc.GetString(STRING_ID::STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_TOOLTIP));
	pFilesCol->Add(m_pOverrideSafeguardsCheck, 0, wxBOTTOM, UI_LABEL_BOTTOM_MARGIN_PX);
	pFilesCol->Add(m_pFileCheckList, 1, wxEXPAND);
	pListsRow->Add(pFilesCol, 1, wxEXPAND | wxRIGHT, UI_LIST_COLUMN_GAP_PX);
	Bind(wxEVT_CHECKLISTBOX, &DeepDanbooruTrainDialog::OnFileCheck, this, GUI_ID_DD_TRAIN_FILE_LIST);
	Bind(wxEVT_BUTTON, &DeepDanbooruTrainDialog::OnSelectAllFiles, this, GUI_ID_DD_TRAIN_SELECT_ALL);
	Bind(wxEVT_BUTTON, &DeepDanbooruTrainDialog::OnSelectNoFiles, this, GUI_ID_DD_TRAIN_SELECT_NONE);
	Bind(wxEVT_BUTTON, &DeepDanbooruTrainDialog::OnSelectTrainableFiles, this, GUI_ID_DD_TRAIN_SELECT_TRAINABLE);
	Bind(wxEVT_CHECKBOX, &DeepDanbooruTrainDialog::OnOverrideSafeguardsToggle, this, GUI_ID_DD_TRAIN_OVERRIDE_SAFEGUARDS);

	m_pTagList = NewScrollListBox(m_pScrollContent, PENDING_LIST_MIN_HEIGHT_PX);
	for (size_t i = 0; i < rPreview.pendingTagNames.size(); ++i)
	{
		m_pTagList->Append(ToWx(rPreview.pendingTagNames[i]));
	}
	wxBoxSizer* const pTagsCol = new wxBoxSizer(wxVERTICAL);
	pTagsCol->Add(new wxStaticText(m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_TAGS_LABEL)), 0, wxBOTTOM, UI_LABEL_BOTTOM_MARGIN_PX);
	pTagsCol->Add(m_pTagList, 1, wxEXPAND);
	pListsRow->Add(pTagsCol, 1, wxEXPAND);
	pPendingBox->Add(pListsRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	if (!rPreview.pendingTagCoverage.empty())
	{
		pPendingBox->Add(new wxStaticText(
			m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_SECTION)),
			0, wxLEFT | wxRIGHT | wxTOP, UI_STATIC_BOX_INSET_PX);

		m_pTagCoverageIntro = NewWrapStaticText(m_pScrollContent);
		pPendingBox->Add(m_pTagCoverageIntro, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

		m_pTagCoverageList = NewScrollListBox(m_pScrollContent, COVERAGE_LIST_MIN_HEIGHT_PX);
		const int nSelectedFiles = m_readiness.nPendingFiles;
		int nHiddenWellCovered = 0;
		for (size_t i = 0; i < rPreview.pendingTagCoverage.size(); ++i)
		{
			const PendingTagCoverage& row = rPreview.pendingTagCoverage[i];
			if (IsTagCoverageAttentionWorthy(row))
			{
				m_pTagCoverageList->Append(FormatTagCoverageRow(loc, row, nSelectedFiles));
			}
			else
			{
				++nHiddenWellCovered;
			}
		}
		if (0 == m_pTagCoverageList->GetCount())
		{
			m_pTagCoverageList->Append(
				loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NONE_ON_SELECTION));
		}
		pPendingBox->Add(m_pTagCoverageList, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

		if (nHiddenWellCovered > 0)
		{
			m_sTagCoverageHiddenText = wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_HIDDEN_FMT),
				nHiddenWellCovered);
			m_pTagCoverageHiddenNote = NewWrapStaticText(m_pScrollContent, m_sTagCoverageHiddenText);
			pPendingBox->Add(m_pTagCoverageHiddenNote, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
		}
	}
	pContent->Add(pPendingBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	wxStaticBoxSizer* const pFeedbackBox = new wxStaticBoxSizer(
		wxVERTICAL, m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_FEEDBACK_SECTION));
	m_pFeedbackSummary = NewWrapStaticText(m_pScrollContent);
	pFeedbackBox->Add(m_pFeedbackSummary, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
	m_pFeedbackList = NewScrollListBox(m_pScrollContent, COVERAGE_LIST_MIN_HEIGHT_PX);
	for (size_t i = 0; i < rPreview.ddFeedbackFileLines.size(); ++i)
	{
		m_pFeedbackList->Append(ToWx(rPreview.ddFeedbackFileLines[i]));
	}
	if (rPreview.ddFeedbackFileLines.empty())
	{
		m_pFeedbackList->Append(loc.GetString(STRING_ID::STR_DD_TRAIN_NO_PENDING));
		m_pFeedbackList->Enable(false);
	}
	pFeedbackBox->Add(m_pFeedbackList, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	pContent->Add(pFeedbackBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	wxStaticBoxSizer* const pParamsBox = new wxStaticBoxSizer(
		wxVERTICAL, m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_PARAMS_SECTION));

	m_pModeRecommended = NewWrapStaticText(m_pScrollContent);
	pParamsBox->Add(m_pModeRecommended, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
	m_pModeNote = NewWrapStaticText(m_pScrollContent);
	pParamsBox->Add(m_pModeNote, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	m_pParamsRationale = NewWrapStaticText(m_pScrollContent);
	pParamsBox->Add(m_pParamsRationale, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	const int nEpochMax = (m_recommended.nMaxEpochCount > 0) ? m_recommended.nMaxEpochCount : DD_TRAIN_DEFAULT_MAX_EPOCHS;
	wxBoxSizer* const pEpochRow = new wxBoxSizer(wxHORIZONTAL);
	pEpochRow->Add(new wxStaticText(m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_EPOCHS_LABEL)),
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pEpochSpin = new wxSpinCtrl(m_pScrollContent, GUI_ID_DD_TRAIN_EPOCHS, wxEmptyString,
		wxDefaultPosition, wxSize(EPOCH_SPIN_WIDTH_PX, -1), wxSP_ARROW_KEYS, 1, nEpochMax, m_recommended.nEpochCount);
	pEpochRow->Add(m_pEpochSpin, 0, wxALIGN_CENTER_VERTICAL);
	pParamsBox->Add(pEpochRow, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	wxBoxSizer* const pLrRow = new wxBoxSizer(wxHORIZONTAL);
	pLrRow->Add(new wxStaticText(m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_LR_LABEL)),
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	m_pLrSpin = new wxSpinCtrlDouble(m_pScrollContent, GUI_ID_DD_TRAIN_LR, wxEmptyString,
		wxDefaultPosition, wxSize(LR_SPIN_WIDTH_PX, -1), wxSP_ARROW_KEYS,
		TRAIN_LR_SPIN_MIN, TRAIN_LR_SPIN_MAX, m_recommended.fLearningRate, TRAIN_LR_SPIN_STEP);
	m_pLrSpin->SetDigits(5);
	pLrRow->Add(m_pLrSpin, 0, wxALIGN_CENTER_VERTICAL);
	pParamsBox->Add(pLrRow, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	m_pHeadOnlyCheck = new wxCheckBox(m_pScrollContent, GUI_ID_DD_TRAIN_HEAD_ONLY,
		loc.GetString(STRING_ID::STR_DD_TRAIN_HEAD_ONLY_LABEL));
	m_pHeadOnlyCheck->SetValue(m_recommended.bHeadOnly);
	pParamsBox->Add(m_pHeadOnlyCheck, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	Bind(wxEVT_CHECKBOX, &DeepDanbooruTrainDialog::OnHeadOnlyToggle, this, GUI_ID_DD_TRAIN_HEAD_ONLY);

	m_pNewImagesOnlyCheck = new wxCheckBox(m_pScrollContent, GUI_ID_DD_TRAIN_NEW_IMAGES_ONLY,
		loc.GetString(STRING_ID::STR_DD_TRAIN_NEW_IMAGES_ONLY_LABEL));
	m_pNewImagesOnlyCheck->SetValue(m_recommended.bNewImagesOnly);
	pParamsBox->Add(m_pNewImagesOnlyCheck, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	Bind(wxEVT_CHECKBOX, &DeepDanbooruTrainDialog::OnNewImagesOnlyToggle, this, GUI_ID_DD_TRAIN_NEW_IMAGES_ONLY);

	m_pResetParamsBtn = new wxButton(m_pScrollContent, GUI_ID_DD_TRAIN_RESET_PARAMS,
		loc.GetString(STRING_ID::STR_DD_TRAIN_RESET_PARAMS_BTN));
	pParamsBox->Add(m_pResetParamsBtn, 0, wxALIGN_LEFT | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	Bind(wxEVT_BUTTON, &DeepDanbooruTrainDialog::OnResetParams, this, GUI_ID_DD_TRAIN_RESET_PARAMS);
	pContent->Add(pParamsBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	m_pStepsNote = NewWrapStaticText(m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_STEPS_NOTE));
	pContent->Add(m_pStepsNote, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	wxStaticBoxSizer* const pOutcomeBox = new wxStaticBoxSizer(
		wxVERTICAL, m_pScrollContent, loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_SECTION));
	m_pOutcomeSummary = NewWrapStaticText(m_pScrollContent);
	pOutcomeBox->Add(m_pOutcomeSummary, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
	m_pOutcomeIntro = NewWrapStaticText(
		m_pScrollContent,
		loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_INTRO));
	pOutcomeBox->Add(m_pOutcomeIntro, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	m_pOutcomeExpandNote = NewWrapStaticText(m_pScrollContent);
	pOutcomeBox->Add(m_pOutcomeExpandNote, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);

	wxBoxSizer* const pOutcomeListsRow = new wxBoxSizer(wxHORIZONTAL);
	m_pOutcomeNewTagsList = NewScrollListBox(m_pScrollContent, OUTCOME_LIST_MIN_HEIGHT_PX);
	m_pOutcomeFineTuneTagsList = NewScrollListBox(m_pScrollContent, OUTCOME_LIST_MIN_HEIGHT_PX);
	wxBoxSizer* const pOutcomeNewCol = new wxBoxSizer(wxVERTICAL);
	pOutcomeNewCol->Add(
		new wxStaticText(m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NEW_LABEL)),
		0,
		wxBOTTOM,
		UI_LABEL_BOTTOM_MARGIN_PX);
	pOutcomeNewCol->Add(m_pOutcomeNewTagsList, 1, wxEXPAND);
	wxBoxSizer* const pOutcomeFineCol = new wxBoxSizer(wxVERTICAL);
	pOutcomeFineCol->Add(
		new wxStaticText(m_pScrollContent, wxID_ANY, loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_FINETUNE_LABEL)),
		0,
		wxBOTTOM,
		UI_LABEL_BOTTOM_MARGIN_PX);
	pOutcomeFineCol->Add(m_pOutcomeFineTuneTagsList, 1, wxEXPAND);
	pOutcomeListsRow->Add(pOutcomeNewCol, 1, wxEXPAND | wxRIGHT, UI_LIST_COLUMN_GAP_PX);
	pOutcomeListsRow->Add(pOutcomeFineCol, 1, wxEXPAND);
	pOutcomeBox->Add(pOutcomeListsRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	pContent->Add(pOutcomeBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, CONTENT_MARGIN_PX);

	m_pScrollContent->SetSizer(pContent);
	m_pScroll->SetSizer(new wxBoxSizer(wxVERTICAL));
	m_pScroll->GetSizer()->Add(m_pScrollContent, 1, wxEXPAND);
	pRoot->Add(m_pScroll, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, CONTENT_MARGIN_PX);

	m_pAssessmentBadge = new wxPanel(this, wxID_ANY);
	m_pAssessmentBadge->SetMinSize(wxSize(-1, ASSESSMENT_BADGE_MIN_HEIGHT_PX));
	wxBoxSizer* const pBadgeInner = new wxBoxSizer(wxVERTICAL);
	m_pAssessmentTier = new wxStaticText(m_pAssessmentBadge, wxID_ANY, wxEmptyString);
	{
		wxFont tierFont = m_pAssessmentTier->GetFont();
		tierFont.SetPointSize(tierFont.GetPointSize() + 2);
		tierFont.SetWeight(wxFONTWEIGHT_BOLD);
		m_pAssessmentTier->SetFont(tierFont);
	}
	m_pAssessmentDetail = NewWrapStaticText(m_pAssessmentBadge);
	pBadgeInner->Add(m_pAssessmentTier, 0, wxEXPAND);
	pBadgeInner->Add(m_pAssessmentDetail, 0, wxEXPAND | wxTOP, UI_LABEL_TIGHT_BOTTOM_PX);
	wxBoxSizer* const pBadgeOuter = new wxBoxSizer(wxVERTICAL);
	pBadgeOuter->Add(pBadgeInner, 1, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);
	m_pAssessmentBadge->SetSizer(pBadgeOuter);

	m_pAssessmentHelpBtn = new wxButton(
		this,
		wxID_ANY,
		loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_BTN),
		wxDefaultPosition,
		wxSize(ASSESSMENT_HELP_BTN_SIZE_PX, ASSESSMENT_HELP_BTN_SIZE_PX));
	m_pAssessmentHelpBtn->SetMinSize(wxSize(ASSESSMENT_HELP_BTN_SIZE_PX, ASSESSMENT_HELP_BTN_SIZE_PX));
	m_pAssessmentHelpBtn->SetMaxSize(wxSize(ASSESSMENT_HELP_BTN_SIZE_PX, ASSESSMENT_HELP_BTN_SIZE_PX));

	wxStdDialogButtonSizer* const pButtons = new wxStdDialogButtonSizer();
	pButtons->AddButton(new wxButton(this, wxID_OK));
	pButtons->AddButton(new wxButton(this, wxID_CANCEL));
	pButtons->Realize();
	m_pStartBtn = pButtons->GetAffirmativeButton();
	if (NULL != m_pStartBtn)
	{
		m_pStartBtn->SetLabel(loc.GetString(STRING_ID::STR_DD_TRAIN_START_BTN));
	}

	wxBoxSizer* const pFooter = new wxBoxSizer(wxHORIZONTAL);
	pFooter->Add(m_pAssessmentBadge, 1, wxEXPAND | wxRIGHT, UI_FORM_MARGIN_PX);
	pFooter->Add(m_pAssessmentHelpBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	pFooter->Add(pButtons, 0, wxALIGN_CENTER_VERTICAL);
	pRoot->Add(pFooter, 0, wxEXPAND | wxALL, UI_DIALOG_MARGIN_PX);

	SetSizer(pRoot);
	SetMinSize(wxSize(TRAIN_DIALOG_MIN_WIDTH_PX, TRAIN_DIALOG_MIN_HEIGHT_PX));
	Bind(wxEVT_SIZE, &DeepDanbooruTrainDialog::OnDialogSize, this);
	Bind(wxEVT_SHOW, &DeepDanbooruTrainDialog::OnDialogShow, this);

	Layout();
	ConstrainScrollLayout();
	ConstrainPendingListWidths();
	m_selectionCoverage = m_preview.pendingTagCoverage;
	{
		wxCommandEvent initSelect(wxEVT_BUTTON, GUI_ID_DD_TRAIN_SELECT_TRAINABLE);
		OnSelectTrainableFiles(initSelect);
	}
	Centre();
}

void DeepDanbooruTrainDialog::RefreshSelectionState()
{
	int nScrollX = 0;
	int nScrollY = 0;
	if (NULL != m_pScroll)
	{
		m_pScroll->GetViewStart(&nScrollX, &nScrollY);
	}

	const std::set<std::string> selectedPaths = GetSelectedFilePaths();
	const std::vector<PFile> selectedFiles = GetSelectedFiles();

	BuildPendingTagCoverage(
		selectedFiles,
		m_preview.pendingTagNames,
		m_selectionCoverage);

	UpdatePendingFileTrainEntries(
		m_preview.pendingFiles,
		selectedPaths,
		m_selectionCoverage,
		m_preview.pendingTagNames);

	RefreshFileChecklistLabels();
	RefreshFileChecklistItemStates();
	if (EnforceFileChecklistSafeguards())
	{
		const std::set<std::string> adjustedPaths = GetSelectedFilePaths();
		const std::vector<PFile> adjustedFiles = GetSelectedFiles();
		BuildPendingTagCoverage(
			adjustedFiles,
			m_preview.pendingTagNames,
			m_selectionCoverage);
		UpdatePendingFileTrainEntries(
			m_preview.pendingFiles,
			adjustedPaths,
			m_selectionCoverage,
			m_preview.pendingTagNames);
		RefreshFileChecklistLabels();
	}
	RefreshTagCoverageList();
	RefreshTrainOutcomeUi();
	UpdateReadinessUi();
	ConstrainPendingListWidths();

	if (NULL != m_pScroll)
	{
		m_pScroll->Scroll(nScrollX, nScrollY);
	}
}

void DeepDanbooruTrainDialog::RefreshFileChecklistLabels()
{
	if (NULL == m_pFileCheckList)
	{
		return;
	}

	Localization& loc = Localization::instance();
	const bool bOverrideSafeguards = (NULL != m_pOverrideSafeguardsCheck)
		&& m_pOverrideSafeguardsCheck->GetValue();
	const unsigned int nCount = m_pFileCheckList->GetCount();
	const int nTopItem = m_pFileCheckList->GetTopItem();

	m_pFileCheckList->Freeze();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			break;
		}
		const bool bSelectable = IsFileChecklistItemSelectable(
			m_preview.pendingFiles[i],
			bOverrideSafeguards);
		const wxString sNewLabel = FormatFileChecklistLabel(
			loc,
			m_preview.pendingFiles[i],
			bSelectable);
		if (m_pFileCheckList->GetString(i) != sNewLabel)
		{
			const bool bChecked = m_pFileCheckList->IsChecked(i);
			m_pFileCheckList->SetString(i, sNewLabel);
			m_pFileCheckList->Check(i, bChecked);
		}
	}
	m_pFileCheckList->Thaw();

	if (nTopItem >= 0 && static_cast<unsigned int>(nTopItem) < nCount)
	{
		m_pFileCheckList->EnsureVisible(static_cast<unsigned int>(nTopItem));
	}
}

void DeepDanbooruTrainDialog::RefreshFileChecklistItemStates()
{
	if (NULL == m_pFileCheckList)
	{
		return;
	}

	TrainFileCheckListBox* const pList =
		dynamic_cast<TrainFileCheckListBox*>(m_pFileCheckList);
	if (NULL == pList)
	{
		return;
	}

	const bool bOverrideSafeguards = (NULL != m_pOverrideSafeguardsCheck)
		&& m_pOverrideSafeguardsCheck->GetValue();
	const unsigned int nCount = pList->GetCount();

	pList->SetAllowUnsafeCheck(bOverrideSafeguards);
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			break;
		}

		const PendingFileTrainEntry& entry = m_preview.pendingFiles[i];
		const bool bSelectable = IsFileChecklistItemSelectable(entry, bOverrideSafeguards);
		pList->SetItemSelectable(i, bSelectable);
	}
}

void DeepDanbooruTrainDialog::ApplyTheme()
{
	ThemedDialog::ApplyTheme();
	RefreshFileChecklistItemStates();
}

bool DeepDanbooruTrainDialog::EnforceFileChecklistSafeguards()
{
	if (NULL == m_pFileCheckList)
	{
		return false;
	}

	const bool bOverrideSafeguards = (NULL != m_pOverrideSafeguardsCheck)
		&& m_pOverrideSafeguardsCheck->GetValue();
	const unsigned int nCount = m_pFileCheckList->GetCount();
	bool bSelectionChanged = false;

	m_pFileCheckList->Freeze();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			break;
		}

		const PendingFileTrainEntry& entry = m_preview.pendingFiles[i];
		if (!IsFileChecklistItemSelectable(entry, bOverrideSafeguards)
			&& m_pFileCheckList->IsChecked(i))
		{
			m_pFileCheckList->Check(i, false);
			bSelectionChanged = true;
		}
	}
	m_pFileCheckList->Thaw();

	return bSelectionChanged;
}

void DeepDanbooruTrainDialog::RefreshTagCoverageList()
{
	if (NULL == m_pTagCoverageList)
	{
		return;
	}

	Localization& loc = Localization::instance();
	m_pTagCoverageList->Clear();
	const int nSelectedFiles = static_cast<int>(GetSelectedFiles().size());
	int nHiddenWellCovered = 0;

	for (size_t i = 0; i < m_selectionCoverage.size(); ++i)
	{
		const PendingTagCoverage& row = m_selectionCoverage[i];
		if (IsTagCoverageAttentionWorthy(row))
		{
			m_pTagCoverageList->Append(FormatTagCoverageRow(loc, row, nSelectedFiles));
		}
		else
		{
			++nHiddenWellCovered;
		}
	}

	if (0 == m_pTagCoverageList->GetCount())
	{
		m_pTagCoverageList->Append(
			loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NONE_ON_SELECTION));
	}

	if (NULL != m_pTagCoverageHiddenNote)
	{
		if (nHiddenWellCovered > 0)
		{
			m_sTagCoverageHiddenText = wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_HIDDEN_FMT),
				nHiddenWellCovered);
			m_pTagCoverageHiddenNote->Show(true);
		}
		else
		{
			m_pTagCoverageHiddenNote->Show(false);
		}
	}
}

void DeepDanbooruTrainDialog::RefreshTrainOutcomeUi()
{
	Localization& loc = Localization::instance();
	const std::vector<PFile> selectedFiles = GetSelectedFiles();
	DeepDanbooruTrainOutcome outcome;
	BuildDeepDanbooruTrainOutcome(
		selectedFiles,
		m_preview.pendingTagNames,
		outcome);

	if (NULL != m_pOutcomeSummary)
	{
		if (selectedFiles.empty())
		{
			m_sOutcomeSummaryText = loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NONE);
		}
		else
		{
			m_sOutcomeSummaryText = wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_SUMMARY_FMT),
				static_cast<int>(outcome.newTags.size()),
				static_cast<int>(outcome.fineTunedTags.size()),
				static_cast<int>(selectedFiles.size()));
		}
		m_pOutcomeSummary->SetLabel(m_sOutcomeSummaryText);
	}

	if (NULL != m_pOutcomeExpandNote)
	{
		if (outcome.bWillAppendTagsTxt)
		{
			m_sOutcomeExpandNoteText =
				loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_EXPAND_NOTE);
			m_pOutcomeExpandNote->SetLabel(m_sOutcomeExpandNoteText);
			m_pOutcomeExpandNote->Show(true);
		}
		else
		{
			m_pOutcomeExpandNote->Show(false);
		}
	}

	if (NULL != m_pOutcomeNewTagsList)
	{
		m_pOutcomeNewTagsList->Clear();
		if (outcome.newTags.empty())
		{
			m_pOutcomeNewTagsList->Append(
				loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NO_NEW));
		}
		else
		{
			for (size_t i = 0; i < outcome.newTags.size(); ++i)
			{
				m_pOutcomeNewTagsList->Append(FormatOutcomeRow(loc, outcome.newTags[i]));
			}
		}
	}

	if (NULL != m_pOutcomeFineTuneTagsList)
	{
		m_pOutcomeFineTuneTagsList->Clear();
		if (outcome.fineTunedTags.empty())
		{
			m_pOutcomeFineTuneTagsList->Append(
				loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NO_FINETUNE));
		}
		else
		{
			for (size_t i = 0; i < outcome.fineTunedTags.size(); ++i)
			{
				m_pOutcomeFineTuneTagsList->Append(
					FormatOutcomeRow(loc, outcome.fineTunedTags[i]));
			}
		}
	}
}

std::vector<PFile> DeepDanbooruTrainDialog::GetSelectedFiles() const
{
	std::vector<PFile> selected;
	if (NULL == m_pFileCheckList)
	{
		return selected;
	}

	const unsigned int nCount = m_pFileCheckList->GetCount();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (!m_pFileCheckList->IsChecked(i)
			|| static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			continue;
		}
		PFile pFile = m_preview.pendingFiles[i].file;
		if (NULL != pFile)
		{
			selected.push_back(pFile);
		}
	}
	return selected;
}

std::set<std::string> DeepDanbooruTrainDialog::GetSelectedFilePaths() const
{
	std::set<std::string> paths;
	if (NULL == m_pFileCheckList)
	{
		return paths;
	}

	const unsigned int nCount = m_pFileCheckList->GetCount();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (!m_pFileCheckList->IsChecked(i)
			|| static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			continue;
		}
		paths.insert(m_preview.pendingFiles[i].sFilePath);
	}
	return paths;
}

void DeepDanbooruTrainDialog::UpdateReadinessUi()
{
	Localization& loc = Localization::instance();
	const bool bWantFull = (NULL != m_pHeadOnlyCheck) && !m_pHeadOnlyCheck->GetValue();
	const std::vector<PFile> selectedFiles = GetSelectedFiles();
	m_readiness = AssessDeepDanbooruTrainReadiness(m_preview, selectedFiles, bWantFull);

	const int nTotalPendingFiles = static_cast<int>(m_preview.pendingFiles.size());
	if (NULL != m_pPendingSummary)
	{
		if (DeepDanbooruTrainReadinessLevel::Blocked == m_readiness.level
			&& 0 == nTotalPendingFiles)
		{
			m_sPendingSummaryText = loc.GetString(STRING_ID::STR_DD_TRAIN_BLOCKED);
		}
		else if (selectedFiles.empty())
		{
			m_sPendingSummaryText = loc.GetString(STRING_ID::STR_DD_TRAIN_NO_FILES_SELECTED);
		}
		else
		{
			m_sPendingSummaryText = wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_SELECTED_SUMMARY_FMT),
				m_readiness.nPendingFiles,
				nTotalPendingFiles,
				m_readiness.nPendingTags);
		}
	}

	if (NULL != m_pFeedbackSummary)
	{
		m_sFeedbackSummaryText = wxString::Format(
			loc.GetString(STRING_ID::STR_DD_TRAIN_FEEDBACK_SUMMARY_FMT),
			m_preview.ddFeedback.nUniqueImages,
			m_preview.ddFeedback.nAcceptedPairs,
			m_preview.ddFeedback.nRejectedPairs,
			m_preview.ddFeedback.nSinceLastTrain);
	}

	if (NULL != m_pReadinessBanner)
	{
		switch (m_readiness.level)
		{
		case DeepDanbooruTrainReadinessLevel::Blocked:
			m_sReadinessBannerText = selectedFiles.empty() && nTotalPendingFiles > 0
				? loc.GetString(STRING_ID::STR_DD_TRAIN_NO_FILES_SELECTED)
				: loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_BLOCKED);
			break;
		case DeepDanbooruTrainReadinessLevel::Insufficient:
			if (m_readiness.nPendingTags > 0 && !m_readiness.sWorstTagName.empty())
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FMT),
					ToWx(m_readiness.sWorstTagName),
					m_readiness.nWorstTagPositives,
					DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
			}
			else if (m_readiness.bModelExists
				&& m_readiness.nPendingFiles < DD_MIN_PENDING_FILES_FINETUNE)
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FILES_FMT),
					DD_MIN_PENDING_FILES_FINETUNE,
					m_readiness.nPendingFiles);
			}
			else if (0 == m_readiness.nPendingTags
				&& m_readiness.nPendingExistingTags > 0
				&& !m_readiness.sWorstExistingTagName.empty())
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_EXISTING_FMT),
					ToWx(m_readiness.sWorstExistingTagName),
					m_readiness.nWorstExistingTagPositives,
					DD_FINETUNE_MIN_POSITIVES_PER_TAG);
			}
			else
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FMT),
					ToWx(m_readiness.sWorstTagName.empty() ? "?" : m_readiness.sWorstTagName),
					m_readiness.nWorstTagPositives,
					DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
			}
			break;
		case DeepDanbooruTrainReadinessLevel::Marginal:
			if (m_readiness.nPendingFiles >= DD_PARTIAL_BATCH_MIN
				&& m_readiness.nPendingFiles < DD_FULL_BATCH_MIN)
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_FMT),
					m_readiness.nPendingFiles);
			}
			else if (m_readiness.nPendingFiles < DD_RECOMMENDED_PENDING_FILES)
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_SMALL_FMT),
					m_readiness.nPendingFiles,
					DD_RECOMMENDED_PENDING_FILES);
			}
			else if (m_readiness.bModelExists && m_readiness.nTrainingDbImages < DD_RECOMMENDED_TRAINING_DB_IMAGES)
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_DB_FMT),
					m_readiness.nPendingFiles,
					m_readiness.nTrainingDbImages);
			}
			else if (m_readiness.nPendingTags > 0 && !m_readiness.sWorstTagName.empty())
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_NEW_TAG_FMT),
					m_readiness.nPendingFiles,
					ToWx(m_readiness.sWorstTagName),
					m_readiness.nWorstTagPositives,
					DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG);
			}
			else if (0 == m_readiness.nPendingTags
				&& m_readiness.nPendingExistingTags > 0
				&& !m_readiness.sWorstExistingTagName.empty())
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_EXISTING_FMT),
					m_readiness.nPendingFiles,
					ToWx(m_readiness.sWorstExistingTagName),
					m_readiness.nWorstExistingTagPositives,
					DD_FINETUNE_GOOD_POSITIVES_PER_TAG);
			}
			else
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_SMALL_FMT),
					m_readiness.nPendingFiles,
					DD_RECOMMENDED_PENDING_FILES);
			}
			break;
		case DeepDanbooruTrainReadinessLevel::Good:
		default:
			if (m_readiness.nPendingTags > 0)
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_GOOD_FMT),
					m_readiness.nPendingFiles,
					m_readiness.nWorstTagPositives);
			}
			else
			{
				m_sReadinessBannerText = wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_GOOD_FINETUNE_FMT),
					m_readiness.nPendingFiles,
					m_readiness.nWorstExistingTagPositives);
			}
			break;
		}
	}

	const DeepDanbooruTrainSupervision supervision =
		AssessDeepDanbooruTrainSupervision(selectedFiles);
	if (NULL != m_pSupervisionWarning)
	{
		if (supervision.bWeakModelOnlyLabels
			&& !selectedFiles.empty()
			&& DeepDanbooruTrainReadinessLevel::Insufficient != m_readiness.level
			&& DeepDanbooruTrainReadinessLevel::Blocked != m_readiness.level)
		{
			m_sSupervisionWarningText =
				loc.GetString(STRING_ID::STR_DD_TRAIN_SUPERVISION_WARNING);
			m_pSupervisionWarning->Show(true);
		}
		else
		{
			m_sSupervisionWarningText.clear();
			m_pSupervisionWarning->Show(false);
		}
	}

	if (NULL != m_pModeRecommended)
	{
		m_sModeRecommendedText = wxString::Format(
			loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_RECOMMENDED_FMT),
			ModeLabel(m_readiness.recommendedMode),
			ToWx(m_readiness.sModelType));
	}

	if (NULL != m_pModeNote)
	{
		wxString sNote;
		if (m_readiness.recommendedMode == DeepDanbooruTrainMode::PartialIdealButUnavailable)
		{
			sNote = loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_PARTIAL_ADVISORY);
		}
		if (NULL != m_pHeadOnlyCheck && m_pHeadOnlyCheck->GetValue())
		{
			if (!sNote.empty()) { sNote += wxS("\n"); }
			sNote += loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_HEAD_ONLY_NOTE);
		}
		else if (bWantFull
			&& (m_readiness.nPendingFiles < DD_FULL_BATCH_MIN
				|| (m_readiness.nPendingTags > 0
					? m_readiness.nWorstTagPositives < DD_FULL_MIN_POSITIVES_PER_TAG
					: (m_readiness.nPendingExistingTags > 0
						&& m_readiness.nWorstExistingTagPositives
							< DD_FINETUNE_FULL_MIN_POSITIVES_PER_TAG))))
		{
			if (!sNote.empty()) { sNote += wxS("\n"); }
			sNote += wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_FULL_WARNING),
				DD_FULL_BATCH_MIN,
				DD_FULL_MIN_POSITIVES_PER_TAG);
		}
		m_sModeNoteText = sNote;
	}

	if (NULL != m_pParamsRationale)
	{
		m_sParamsRationaleText = wxString::Format(
			loc.GetString(STRING_ID::STR_DD_TRAIN_PARAMS_RATIONALE_FMT),
			m_readiness.nPendingFiles,
			m_readiness.nPendingTags,
			m_readiness.nTrainingDbImages);
	}

	if (NULL != m_pTagCoverageIntro)
	{
		wxString sIntro = wxString::Format(
			loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_INTRO_FMT),
			DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG,
			DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG,
			DD_FINETUNE_MIN_POSITIVES_PER_TAG,
			DD_FINETUNE_GOOD_POSITIVES_PER_TAG);
		const int nDeferredNewTags = CountDeferredNewTagsOnSelection(m_selectionCoverage);
		if (nDeferredNewTags > 0)
		{
			sIntro += wxS("\n");
			sIntro += wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_DEFERRED_FMT),
				nDeferredNewTags);
		}
		if (m_readiness.nPendingTags > 0 && !m_readiness.sWorstTagName.empty())
		{
			sIntro += wxS("\n");
			sIntro += wxString::Format(
				loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_WORST_FMT),
				ToWx(m_readiness.sWorstTagName),
				m_readiness.nWorstTagPositives,
				static_cast<int>(selectedFiles.size()),
				DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
		}
		else if (!selectedFiles.empty() && 0 == m_readiness.nPendingTags)
		{
			sIntro += wxS("\n");
			if (!m_readiness.sWorstExistingTagName.empty())
			{
				sIntro += wxString::Format(
					loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_WORST_EXISTING_FMT),
					ToWx(m_readiness.sWorstExistingTagName),
					m_readiness.nWorstExistingTagPositives,
					static_cast<int>(selectedFiles.size()),
					DD_FINETUNE_MIN_POSITIVES_PER_TAG);
			}
			else
			{
				sIntro += loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NO_NEW_ON_SELECTION);
			}
		}
		m_sTagCoverageIntroText = sIntro;
	}

	const bool bBlockedParams = (DeepDanbooruTrainReadinessLevel::Blocked == m_readiness.level);
	if (NULL != m_pEpochSpin) { m_pEpochSpin->Enable(!bBlockedParams); }
	if (NULL != m_pLrSpin) { m_pLrSpin->Enable(!bBlockedParams); }
	if (NULL != m_pHeadOnlyCheck) { m_pHeadOnlyCheck->Enable(!bBlockedParams); }
	if (NULL != m_pNewImagesOnlyCheck) { m_pNewImagesOnlyCheck->Enable(!bBlockedParams); }
	if (NULL != m_pResetParamsBtn) { m_pResetParamsBtn->Enable(!bBlockedParams); }

	if (NULL != m_pStartBtn)
	{
		m_pStartBtn->Enable(!IsTrainingBlocked());
	}

	WrapAllStaticTexts();
}

void DeepDanbooruTrainDialog::RefreshAssessmentBadge()
{
	if (NULL == m_pAssessmentBadge
		|| NULL == m_pAssessmentTier
		|| NULL == m_pAssessmentDetail)
	{
		return;
	}

	Localization& loc = Localization::instance();
	const wxString sTier = AssessmentTierLabel(loc, m_readiness.level);
	m_pAssessmentTier->SetLabel(sTier);

	const int nBadgeWrap = wxMax(GetClientSize().GetWidth() - BADGE_WRAP_RIGHT_RESERVE_PX, BADGE_WRAP_MIN_WIDTH_PX);
	WrapStaticText(m_pAssessmentDetail, m_sReadinessBannerText, nBadgeWrap);

	wxColour bg;
	wxColour fg;
	AssessmentBadgeColours(
		m_readiness.level,
		Theme::instance().IsDark(),
		&bg,
		&fg);
	m_pAssessmentBadge->SetBackgroundStyle(wxBG_STYLE_COLOUR);
	m_pAssessmentBadge->SetBackgroundColour(bg);
	m_pAssessmentTier->SetBackgroundColour(bg);
	m_pAssessmentDetail->SetBackgroundColour(bg);
	m_pAssessmentTier->SetForegroundColour(fg);
	m_pAssessmentDetail->SetForegroundColour(fg);
	m_pAssessmentBadge->Layout();
	m_pAssessmentBadge->Refresh();
	RefreshAssessmentHelpTooltip();
}

void DeepDanbooruTrainDialog::RefreshAssessmentHelpTooltip()
{
	if (NULL == m_pAssessmentHelpBtn)
	{
		return;
	}

	Localization& loc = Localization::instance();
	wxString sTooltip = loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_GUIDE);
	sTooltip += wxS("\n\n");
	sTooltip += wxString::Format(
		loc.GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_CURRENT_FMT),
		AssessmentTierLabel(loc, m_readiness.level),
		m_sReadinessBannerText);
	m_pAssessmentHelpBtn->SetToolTip(sTooltip);
}

void DeepDanbooruTrainDialog::WrapAllStaticTexts()
{
	if (NULL != m_pScrollContent)
	{
		const int nWrapWidth = ComputeWrapWidth();
		if (nWrapWidth > 0)
		{
			const int nBoxWrap = wxMax(nWrapWidth - (2 * UI_STATIC_BOX_INSET_PX), UI_TEXT_WRAP_MIN_WIDTH_PX);

			Localization& loc = Localization::instance();

			WrapStaticText(m_pIntro, loc.GetString(STRING_ID::STR_DD_TRAIN_INTRO), nWrapWidth);
			WrapStaticText(m_pReadinessBanner, m_sReadinessBannerText, nWrapWidth);
			if (NULL != m_pSupervisionWarning && m_pSupervisionWarning->IsShown())
			{
				WrapStaticText(m_pSupervisionWarning, m_sSupervisionWarningText, nWrapWidth);
			}
			WrapStaticText(m_pPendingSummary, m_sPendingSummaryText, nBoxWrap);
			WrapStaticText(m_pFeedbackSummary, m_sFeedbackSummaryText, nBoxWrap);
			WrapStaticText(m_pModeRecommended, m_sModeRecommendedText, nBoxWrap);
			WrapStaticText(m_pModeNote, m_sModeNoteText, nBoxWrap);
			WrapStaticText(m_pParamsRationale, m_sParamsRationaleText, nBoxWrap);
			WrapStaticText(m_pTagCoverageIntro, m_sTagCoverageIntroText, nBoxWrap);
			WrapStaticText(m_pTagCoverageHiddenNote, m_sTagCoverageHiddenText, nBoxWrap);
			WrapStaticText(m_pStepsNote, loc.GetString(STRING_ID::STR_DD_TRAIN_STEPS_NOTE), nWrapWidth);
			WrapStaticText(m_pOutcomeSummary, m_sOutcomeSummaryText, nBoxWrap);
			WrapStaticText(m_pOutcomeIntro, loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_INTRO), nBoxWrap);
			WrapStaticText(m_pOutcomeExpandNote, m_sOutcomeExpandNoteText, nBoxWrap);

			for (size_t i = 0; i < m_pathValueLabels.size(); ++i)
			{
				if (i < m_pathValueSources.size())
				{
					WrapStaticText(m_pathValueLabels[i], ToWx(m_pathValueSources[i]), nBoxWrap);
				}
			}

			m_pScrollContent->Layout();
			if (NULL != m_pScroll)
			{
				m_pScroll->FitInside();
			}
			ConstrainPendingListWidths();
		}
	}

	RefreshAssessmentBadge();
}

int DeepDanbooruTrainDialog::ComputeWrapWidth() const
{
	int nContentWidth = 0;
	if (NULL != m_pScrollContent)
	{
		nContentWidth = m_pScrollContent->GetClientSize().GetWidth();
	}
	if (nContentWidth <= 0 && NULL != m_pScroll)
	{
		nContentWidth = m_pScroll->GetClientSize().GetWidth();
	}
	if (nContentWidth <= 0)
	{
		nContentWidth = GetClientSize().GetWidth();
	}
	if (nContentWidth <= 0)
	{
		nContentWidth = TRAIN_DIALOG_WIDTH_PX;
	}

	// Content panel width already matches the viewport; leave dialog margins only.
	int nWrapWidth = nContentWidth - (2 * CONTENT_MARGIN_PX) - WRAP_EXTRA_INSET_PX;
	return wxMax(nWrapWidth, UI_TEXT_WRAP_MIN_WIDTH_PX);
}

void DeepDanbooruTrainDialog::ConstrainPendingListWidths()
{
	if (NULL == m_pFileCheckList || NULL == m_pTagList)
	{
		return;
	}

	int nContentWidth = 0;
	if (NULL != m_pScrollContent)
	{
		nContentWidth = m_pScrollContent->GetClientSize().GetWidth();
	}
	if (nContentWidth <= 0 && NULL != m_pScroll)
	{
		nContentWidth = m_pScroll->GetClientSize().GetWidth();
	}
	if (nContentWidth <= 0)
	{
		nContentWidth = TRAIN_DIALOG_WIDTH_PX - (2 * CONTENT_MARGIN_PX);
	}

	const int nListsRowWidth = wxMax(
		nContentWidth - (2 * CONTENT_MARGIN_PX) - (2 * UI_STATIC_BOX_INSET_PX),
		360);
	const int nColWidth = wxMax(
		(nListsRowWidth - UI_LIST_COLUMN_GAP_PX) / 2,
		160);

	const wxSize listSize(nColWidth, PENDING_LIST_MIN_HEIGHT_PX);
	m_pFileCheckList->SetMinSize(listSize);
	m_pFileCheckList->SetMaxSize(wxSize(nColWidth, wxDefaultCoord));
	m_pTagList->SetMinSize(listSize);
	m_pTagList->SetMaxSize(wxSize(nColWidth, wxDefaultCoord));

	if (NULL != m_pOutcomeNewTagsList && NULL != m_pOutcomeFineTuneTagsList)
	{
		const wxSize outcomeListSize(nColWidth, OUTCOME_LIST_MIN_HEIGHT_PX);
		m_pOutcomeNewTagsList->SetMinSize(outcomeListSize);
		m_pOutcomeNewTagsList->SetMaxSize(wxSize(nColWidth, wxDefaultCoord));
		m_pOutcomeFineTuneTagsList->SetMinSize(outcomeListSize);
		m_pOutcomeFineTuneTagsList->SetMaxSize(wxSize(nColWidth, wxDefaultCoord));
	}
}

void DeepDanbooruTrainDialog::ConstrainScrollLayout()
{
	if (NULL == m_pScroll || NULL == m_pScrollContent)
	{
		return;
	}

	Layout();

	const int nClientWidth = m_pScroll->GetClientSize().GetWidth();
	if (nClientWidth <= 0)
	{
		return;
	}

	int nScrollbarWidth = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X, m_pScroll);
	if (nScrollbarWidth <= 0)
	{
		nScrollbarWidth = 17;
	}

	auto applyContentWidth = [&](const int nWidth)
	{
		m_pScrollContent->SetMinSize(wxSize(nWidth, -1));
		m_pScrollContent->SetMaxSize(wxSize(nWidth, -1));
		m_pScrollContent->Layout();
		m_pScroll->FitInside();
	};

	applyContentWidth(nClientWidth);
	if (m_pScroll->GetVirtualSize().GetHeight() > m_pScroll->GetClientSize().GetHeight())
	{
		applyContentWidth(wxMax(nClientWidth - nScrollbarWidth, TRAIN_DIALOG_MIN_WIDTH_PX / 2));
	}

	ConstrainPendingListWidths();
}

void DeepDanbooruTrainDialog::OnDialogSize(wxSizeEvent& rEvent)
{
	rEvent.Skip();
	ConstrainScrollLayout();
	WrapAllStaticTexts();
}

void DeepDanbooruTrainDialog::OnDialogShow(wxShowEvent& rEvent)
{
	rEvent.Skip();
	if (rEvent.IsShown())
	{
		RefreshFileChecklistItemStates();
		ConstrainScrollLayout();
		WrapAllStaticTexts();
	}
}

DeepDanbooruTrainParams DeepDanbooruTrainDialog::GetTrainParams() const
{
	DeepDanbooruTrainParams params = m_recommended;
	params.bBlocked = false;
	if (NULL != m_pEpochSpin)
	{
		params.nEpochCount = m_pEpochSpin->GetValue();
	}
	if (NULL != m_pLrSpin)
	{
		params.fLearningRate = static_cast<float>(m_pLrSpin->GetValue());
	}
	if (NULL != m_pHeadOnlyCheck)
	{
		params.bHeadOnly = m_pHeadOnlyCheck->GetValue();
	}
	if (NULL != m_pNewImagesOnlyCheck)
	{
		params.bNewImagesOnly = m_pNewImagesOnlyCheck->GetValue();
	}

	const std::set<std::string> selectedPaths = GetSelectedFilePaths();
	params.selectedFilePaths.assign(selectedPaths.begin(), selectedPaths.end());
	return params;
}

bool DeepDanbooruTrainDialog::IsTrainingBlocked() const
{
	if (GetSelectedFiles().empty())
	{
		return true;
	}
	if (DeepDanbooruTrainReadinessLevel::Blocked == m_readiness.level)
	{
		return true;
	}
	const bool bOverrideSafeguards = (NULL != m_pOverrideSafeguardsCheck)
		&& m_pOverrideSafeguardsCheck->GetValue();
	if (bOverrideSafeguards)
	{
		return false;
	}
	return DeepDanbooruTrainReadinessLevel::Insufficient == m_readiness.level;
}

void DeepDanbooruTrainDialog::ApplyRecommendedParams()
{
	if (NULL != m_pEpochSpin)
	{
		m_pEpochSpin->SetValue(m_recommended.nEpochCount);
	}
	if (NULL != m_pLrSpin)
	{
		m_pLrSpin->SetValue(m_recommended.fLearningRate);
	}
	if (NULL != m_pHeadOnlyCheck)
	{
		m_pHeadOnlyCheck->SetValue(m_recommended.bHeadOnly);
	}
	if (NULL != m_pNewImagesOnlyCheck)
	{
		m_pNewImagesOnlyCheck->SetValue(m_recommended.bNewImagesOnly);
	}
	UpdateReadinessUi();
}

void DeepDanbooruTrainDialog::OnResetParams(wxCommandEvent& rEvent)
{
	(void)rEvent;
	ApplyRecommendedParams();
}

void DeepDanbooruTrainDialog::OnHeadOnlyToggle(wxCommandEvent& rEvent)
{
	(void)rEvent;
	UpdateReadinessUi();
}

void DeepDanbooruTrainDialog::OnNewImagesOnlyToggle(wxCommandEvent& rEvent)
{
	(void)rEvent;
	UpdateReadinessUi();
}

void DeepDanbooruTrainDialog::OnFileCheck(wxCommandEvent& rEvent)
{
	if (NULL != m_pFileCheckList)
	{
		const unsigned int nIndex = rEvent.GetInt();
		const bool bOverrideSafeguards = (NULL != m_pOverrideSafeguardsCheck)
			&& m_pOverrideSafeguardsCheck->GetValue();
		if (static_cast<size_t>(nIndex) < m_preview.pendingFiles.size()
			&& !IsFileChecklistItemSelectable(
				m_preview.pendingFiles[nIndex],
				bOverrideSafeguards))
		{
			m_pFileCheckList->Check(nIndex, false);
		}
	}
	RefreshSelectionState();
}

void DeepDanbooruTrainDialog::OnSelectAllFiles(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pFileCheckList)
	{
		return;
	}
	const bool bOverrideSafeguards = (NULL != m_pOverrideSafeguardsCheck)
		&& m_pOverrideSafeguardsCheck->GetValue();
	const unsigned int nCount = m_pFileCheckList->GetCount();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			break;
		}
		const bool bSelectable = IsFileChecklistItemSelectable(
			m_preview.pendingFiles[i],
			bOverrideSafeguards);
		m_pFileCheckList->Check(i, bSelectable);
	}
	RefreshSelectionState();
}

void DeepDanbooruTrainDialog::OnSelectNoFiles(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pFileCheckList)
	{
		return;
	}
	const unsigned int nCount = m_pFileCheckList->GetCount();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		m_pFileCheckList->Check(i, false);
	}
	RefreshSelectionState();
}

void DeepDanbooruTrainDialog::OnSelectTrainableFiles(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pFileCheckList)
	{
		return;
	}

	const unsigned int nCount = m_pFileCheckList->GetCount();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		m_pFileCheckList->Check(i, false);
	}

	std::vector<PFile> selected;
	for (unsigned int i = 0; i < nCount; ++i)
	{
		if (static_cast<size_t>(i) >= m_preview.pendingFiles.size())
		{
			break;
		}
		PFile pFile = m_preview.pendingFiles[i].file;
		if (NULL == pFile)
		{
			continue;
		}

		selected.push_back(pFile);
		std::vector<PendingTagCoverage> coverage;
		BuildPendingTagCoverage(
			selected,
			m_preview.pendingTagNames,
			coverage);

		std::string sNote;
		const bool bEligible = IsPendingFileEligibleForTraining(
			pFile,
			coverage,
			m_preview.pendingTagNames,
			&sNote);

		if (bEligible)
		{
			m_pFileCheckList->Check(i, true);
		}
		else
		{
			selected.pop_back();
		}
	}

	RefreshSelectionState();
}

void DeepDanbooruTrainDialog::OnOverrideSafeguardsToggle(wxCommandEvent& rEvent)
{
	(void)rEvent;
	RefreshSelectionState();
}

void DeepDanbooruTrainDialog::AddPathRow(
	wxSizer* pParentSizer,
	const wxString& sLabel,
	const std::string& sValue,
	wxStaticText** ppValueOut)
{
	wxWindow* const pParent = (NULL != m_pScrollContent)
		? static_cast<wxWindow*>(m_pScrollContent)
		: static_cast<wxWindow*>(this);
	wxBoxSizer* const pRow = new wxBoxSizer(wxVERTICAL);
	pRow->Add(new wxStaticText(pParent, wxID_ANY, sLabel), 0, wxBOTTOM, UI_LABEL_TIGHT_BOTTOM_PX);
	wxStaticText* const pValue = NewWrapStaticText(pParent, ToWx(sValue));
	pRow->Add(pValue, 0, wxEXPAND);
	pParentSizer->Add(pRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_STATIC_BOX_INSET_PX);
	m_pathValueLabels.push_back(pValue);
	m_pathValueSources.push_back(sValue);
	if (NULL != ppValueOut)
	{
		*ppValueOut = pValue;
	}
}
