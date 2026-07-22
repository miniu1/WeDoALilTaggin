#ifndef AI_TRAIN_REVIEW_DIALOG_H
#define AI_TRAIN_REVIEW_DIALOG_H

#include "Ai/AiTrainReviewTypes.h"
#include "ThemedDialog.h"

#include <map>
#include <vector>

class CAiTrainFileCheckListBox;
class wxButton;
class wxCheckBox;
class wxCheckListBox;
class wxListBox;
class wxPanel;
class wxSpinCtrlDouble;
class wxStaticText;

class CAiTrainReviewDialog : public ThemedDialog
{
public:
	CAiTrainReviewDialog(wxWindow* pParent, IAiTrainReviewPresenter& rPresenter);
	static int ShowModal(wxWindow* pParent, IAiTrainReviewPresenter& rPresenter);

protected:
	void ApplyTheme() override;

private:
	void Build();
	void RefreshUi();
	void RefreshAssessmentBadge();
	void WrapAll();
	void OnAction(wxCommandEvent& rEvent);
	void OnFileCheck(wxCommandEvent& rEvent);
	void OnSize(wxSizeEvent& rEvent);

	IAiTrainReviewPresenter&              m_rPresenter;
	std::map<int, std::string>            m_actionIds;
	std::vector<CAiTrainFileCheckListBox*> m_fileCheckLists;
	std::vector<wxListBox*>               m_plainLists;
	std::vector<wxCheckBox*>              m_paramChecks;
	std::vector<wxSpinCtrlDouble*>        m_paramSpins;
	std::vector<wxStaticText*>            m_wrapTexts;
	wxPanel*                              m_pAssessmentBadge;
	wxStaticText*                         m_pAssessmentTier;
	wxStaticText*                         m_pAssessmentDetail;
	wxButton*                             m_pAssessmentHelpBtn;
	wxButton*                             m_pStartBtn;
	wxButton*                             m_pResetParamsBtn;
	bool                                  m_bRefreshingUi;
};

typedef CAiTrainReviewDialog AiTrainReviewDialog;

#endif
