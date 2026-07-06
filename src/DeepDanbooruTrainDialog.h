#ifndef DEEPDANBOORU_TRAIN_DIALOG_H
#define DEEPDANBOORU_TRAIN_DIALOG_H

#include "DeepDanbooru.h"
#include "ThemedDialog.h"
#include <set>
#include <vector>
#include <wx/wx.h>

class wxButton;
class wxCheckBox;
class wxCheckListBox;
class wxListBox;
class wxPanel;
class wxScrolledWindow;
class wxSpinCtrl;
class wxSpinCtrlDouble;
class wxStaticText;
class wxShowEvent;
class wxSizeEvent;

/* Modal review dialog shown before starting DeepDanbooru training. */
class DeepDanbooruTrainDialog : public ThemedDialog
{
public:
	DeepDanbooruTrainDialog(
		wxWindow* pParent,
		const DeepDanbooruTrainPreview& rPreview);

	DeepDanbooruTrainParams GetTrainParams() const;
	bool IsTrainingBlocked() const;

private:
	void AddPathRow(
		wxSizer* pParentSizer,
		const wxString& sLabel,
		const std::string& sValue,
		wxStaticText** ppValueOut);

	void ApplyRecommendedParams();
	void UpdateReadinessUi();
	void RefreshAssessmentBadge();
	void RefreshAssessmentHelpTooltip();
	void RefreshSelectionState();
	void RefreshFileChecklistLabels();
	void RefreshFileChecklistItemStates();
	bool EnforceFileChecklistSafeguards();
	void RefreshTagCoverageList();
	void RefreshTrainOutcomeUi();
	std::vector<PFile> GetSelectedFiles() const;
	std::set<std::string> GetSelectedFilePaths() const;

	void ConstrainScrollLayout();
	void ConstrainPendingListWidths();
	void WrapAllStaticTexts();
	int ComputeWrapWidth() const;
	void OnResetParams(wxCommandEvent& rEvent);
	void OnHeadOnlyToggle(wxCommandEvent& rEvent);
	void OnNewImagesOnlyToggle(wxCommandEvent& rEvent);
	void OnFileCheck(wxCommandEvent& rEvent);
	void OnSelectAllFiles(wxCommandEvent& rEvent);
	void OnSelectNoFiles(wxCommandEvent& rEvent);
	void OnSelectTrainableFiles(wxCommandEvent& rEvent);
	void OnOverrideSafeguardsToggle(wxCommandEvent& rEvent);
	void OnDialogSize(wxSizeEvent& rEvent);
	void OnDialogShow(wxShowEvent& rEvent);

	void ApplyTheme() override;

	wxScrolledWindow*          m_pScroll;
	wxPanel*                   m_pScrollContent;
	DeepDanbooruTrainPreview     m_preview;
	DeepDanbooruTrainParams      m_recommended;
	DeepDanbooruTrainReadiness   m_readiness;
	std::vector<PendingTagCoverage> m_selectionCoverage;

	wxString            m_sReadinessBannerText;
	wxString            m_sSupervisionWarningText;
	wxString            m_sPendingSummaryText;
	wxString            m_sFeedbackSummaryText;
	wxString            m_sModeRecommendedText;
	wxString            m_sModeNoteText;
	wxString            m_sParamsRationaleText;
	wxString            m_sTagCoverageIntroText;
	wxString            m_sTagCoverageHiddenText;
	wxString            m_sOutcomeSummaryText;
	wxString            m_sOutcomeExpandNoteText;

	wxStaticText*       m_pIntro;
	wxStaticText*       m_pReadinessBanner;
	wxStaticText*       m_pSupervisionWarning;
	wxPanel*            m_pAssessmentBadge;
	wxStaticText*       m_pAssessmentTier;
	wxStaticText*       m_pAssessmentDetail;
	wxButton*           m_pAssessmentHelpBtn;
	wxStaticText*       m_pModelStatus;
	wxCheckListBox*     m_pFileCheckList;
	wxListBox*          m_pTagList;
	wxListBox*          m_pTagCoverageList;
	wxStaticText*       m_pTagCoverageIntro;
	wxStaticText*       m_pTagCoverageHiddenNote;
	wxStaticText*       m_pPendingSummary;
	wxStaticText*       m_pFeedbackSummary;
	wxListBox*          m_pFeedbackList;
	wxStaticText*       m_pModeRecommended;
	wxStaticText*       m_pModeNote;
	wxStaticText*       m_pParamsRationale;
	wxSpinCtrl*         m_pEpochSpin;
	wxSpinCtrlDouble*   m_pLrSpin;
	wxCheckBox*         m_pHeadOnlyCheck;
	wxCheckBox*         m_pNewImagesOnlyCheck;
	wxCheckBox*         m_pOverrideSafeguardsCheck;
	wxButton*           m_pResetParamsBtn;
	wxStaticText*       m_pStepsNote;
	wxStaticText*       m_pOutcomeSummary;
	wxStaticText*       m_pOutcomeIntro;
	wxStaticText*       m_pOutcomeExpandNote;
	wxListBox*          m_pOutcomeNewTagsList;
	wxListBox*          m_pOutcomeFineTuneTagsList;
	wxButton*           m_pStartBtn;
	std::vector<wxStaticText*> m_pathValueLabels;
	std::vector<std::string>   m_pathValueSources;
};

#endif
