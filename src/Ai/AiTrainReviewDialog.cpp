#include "Ai/AiTrainReviewDialog.h"

#include "Ai/AiTrainFileCheckListBox.h"
#include "Ai/AiTrainReviewActionIds.h"
#include "Ai/AiTrainReviewDialogLayout.h"
#include "Localization.h"
#include "Theme.h"
#include "ThemeWidgets.h"
#include "UiLayout.h"

#include <cstdlib>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>

namespace
{
wxString ToWx(const std::string& sText)
{
	return wxString(sText.c_str(), wxConvUTF8);
}

const int FirstDynamicControlId = wxID_HIGHEST + 200;

void AssessmentBadgeColours(
	EAiTrainReadinessLevel eLevel,
	bool                   bDark,
	wxColour*              pBackground,
	wxColour*              pForeground)
{
	if (NULL == pBackground || NULL == pForeground)
	{
		return;
	}

	if (EAiTrainReadinessLevel::Blocked == eLevel)
	{
		*pBackground = bDark ? wxColour(92, 36, 36) : wxColour(255, 220, 220);
		*pForeground = bDark ? wxColour(255, 190, 190) : wxColour(120, 20, 20);
	}
	else if (EAiTrainReadinessLevel::Insufficient == eLevel)
	{
		*pBackground = bDark ? wxColour(92, 52, 20) : wxColour(255, 232, 200);
		*pForeground = bDark ? wxColour(255, 210, 150) : wxColour(120, 60, 0);
	}
	else if (EAiTrainReadinessLevel::Marginal == eLevel)
	{
		*pBackground = bDark ? wxColour(88, 76, 20) : wxColour(255, 248, 200);
		*pForeground = bDark ? wxColour(255, 235, 140) : wxColour(100, 80, 0);
	}
	else
	{
		*pBackground = bDark ? wxColour(24, 72, 44) : wxColour(210, 245, 220);
		*pForeground = bDark ? wxColour(170, 240, 190) : wxColour(20, 90, 40);
	}
}

void SyncListBoxRows(wxListBox* pList, const std::vector<std::string>& rRows, bool bEnabled)
{
	if (NULL == pList)
	{
		return;
	}

	pList->Freeze();
	pList->Clear();
	for (size_t nRowIndex = 0; nRowIndex < rRows.size(); ++nRowIndex)
	{
		pList->Append(ToWx(rRows[nRowIndex]));
	}
	pList->Enable(bEnabled);
	pList->Thaw();
}
}

CAiTrainReviewDialog::CAiTrainReviewDialog(
	wxWindow* pParent,
	IAiTrainReviewPresenter& rPresenter)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		ToWx(rPresenter.GetSpec().sTitle),
		wxDefaultPosition,
		wxSize(AiTrainReviewDialogLayout::DialogWidthPx, AiTrainReviewDialogLayout::DialogHeightPx),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_rPresenter(rPresenter),
	  m_pAssessmentBadge(NULL),
	  m_pAssessmentTier(NULL),
	  m_pAssessmentDetail(NULL),
	  m_pAssessmentHelpBtn(NULL),
	  m_pStartBtn(NULL),
	  m_pResetParamsBtn(NULL),
	  m_bRefreshingUi(false)
{
	Build();
	Centre();
}

int CAiTrainReviewDialog::ShowModal(wxWindow* pParent, IAiTrainReviewPresenter& rPresenter)
{
	CAiTrainReviewDialog Dialog(pParent, rPresenter);
	return Dialog.wxDialog::ShowModal();
}

void CAiTrainReviewDialog::ApplyTheme()
{
	ThemedDialog::ApplyTheme();
	RefreshAssessmentBadge();
}

void CAiTrainReviewDialog::Build()
{
	const CAiTrainReviewSpec& rSpec = m_rPresenter.GetSpec();
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	wxScrolledWindow* const pScroll = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition,
		wxDefaultSize, wxVSCROLL);
	pScroll->SetScrollRate(0, AiTrainReviewDialogLayout::ScrollRatePx);
	wxPanel* const pContent = new wxPanel(pScroll, wxID_ANY);
	wxBoxSizer* const pContentSizer = new wxBoxSizer(wxVERTICAL);
	int nControlId = FirstDynamicControlId;
	Localization& Loc = Localization::instance();

	for (size_t nSectionIndex = 0; nSectionIndex < rSpec.sections.size(); ++nSectionIndex)
	{
		const CAiTrainReviewSection& rSection = rSpec.sections[nSectionIndex];
		wxStaticBoxSizer* const pSection = ThemeWidgets::CreateLabeledStaticBoxSizer(
			pContent, wxVERTICAL, ToWx(rSection.sTitle));
		wxWindow* const pBoxParent = pSection->GetStaticBox();

		for (size_t nParagraphIndex = 0; nParagraphIndex < rSection.paragraphs.size(); ++nParagraphIndex)
		{
			const wxString sParagraph = ToWx(rSection.paragraphs[nParagraphIndex]);
			wxStaticText* const pText = AiTrainReviewDialogLayout::NewWrappingText(
				pBoxParent, sParagraph);
			pText->Show(!sParagraph.empty());
			pSection->Add(pText, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
			m_wrapTexts.push_back(pText);
		}
		for (size_t nPathIndex = 0; nPathIndex < rSection.paths.size(); ++nPathIndex)
		{
			const CAiTrainReviewPath& rPath = rSection.paths[nPathIndex];
			pSection->Add(new wxStaticText(pBoxParent, wxID_ANY, ToWx(rPath.sLabel)),
				0, wxLEFT | wxRIGHT | wxTOP, UI_STATIC_BOX_INSET_PX);
			wxStaticText* const pValue = AiTrainReviewDialogLayout::NewWrappingText(
				pBoxParent, ToWx(rPath.sValue));
			pSection->Add(pValue, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
				UI_STATIC_BOX_INSET_PX);
			m_wrapTexts.push_back(pValue);
		}
		for (size_t nListIndex = 0; nListIndex < rSection.lists.size(); ++nListIndex)
		{
			const CAiTrainReviewList& rList = rSection.lists[nListIndex];
			pSection->Add(new wxStaticText(pBoxParent, wxID_ANY, ToWx(rList.sLabel)),
				0, wxLEFT | wxRIGHT | wxTOP, UI_STATIC_BOX_INSET_PX);
			if (rList.bCheckable)
			{
				CAiTrainFileCheckListBox* const pList = new CAiTrainFileCheckListBox(
					pBoxParent, nControlId++);
				for (size_t nRowIndex = 0; nRowIndex < rList.rows.size(); ++nRowIndex)
				{
					pList->Append(ToWx(rList.rows[nRowIndex]));
					const bool bSelectable = nRowIndex >= rList.selectable.size()
						|| rList.selectable[nRowIndex];
					pList->SetItemSelectable(static_cast<unsigned int>(nRowIndex), bSelectable);
					pList->Check(
						static_cast<unsigned int>(nRowIndex),
						nRowIndex < rList.checked.size() && rList.checked[nRowIndex]);
				}
				pList->Enable(rList.bEnabled);
				pList->SetMinSize(wxSize(-1, AiTrainReviewDialogLayout::ListMinHeightPx));
				pList->Bind(wxEVT_CHECKLISTBOX, &CAiTrainReviewDialog::OnFileCheck, this);
				pSection->Add(pList, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
				m_fileCheckLists.push_back(pList);
				wxBoxSizer* const pSelectionButtons = new wxBoxSizer(wxHORIZONTAL);
				const int nAllId = nControlId++;
				const int nNoneId = nControlId++;
				const int nTrainableId = nControlId++;
				m_actionIds[nAllId] = AiTrainReviewActionIds::SelectAll;
				m_actionIds[nNoneId] = AiTrainReviewActionIds::SelectNone;
				m_actionIds[nTrainableId] = AiTrainReviewActionIds::SelectTrainable;
				pSelectionButtons->Add(
					new wxButton(pBoxParent, nAllId,
						Loc.GetString(STRING_ID::STR_DD_TRAIN_SELECT_ALL_BTN)),
					0, wxRIGHT, AiTrainReviewDialogLayout::ContentMarginPx);
				pSelectionButtons->Add(
					new wxButton(pBoxParent, nNoneId,
						Loc.GetString(STRING_ID::STR_DD_TRAIN_SELECT_NONE_BTN)),
					0, wxRIGHT, AiTrainReviewDialogLayout::ContentMarginPx);
				pSelectionButtons->Add(
					new wxButton(pBoxParent, nTrainableId,
						Loc.GetString(STRING_ID::STR_DD_TRAIN_SELECT_TRAINABLE_BTN)));
				pSection->Add(pSelectionButtons, 0, wxLEFT | wxRIGHT | wxBOTTOM,
					UI_STATIC_BOX_INSET_PX);
				Bind(wxEVT_BUTTON, &CAiTrainReviewDialog::OnAction, this, nAllId);
				Bind(wxEVT_BUTTON, &CAiTrainReviewDialog::OnAction, this, nNoneId);
				Bind(wxEVT_BUTTON, &CAiTrainReviewDialog::OnAction, this, nTrainableId);
			}
			else
			{
				wxListBox* const pList = new wxListBox(pBoxParent, wxID_ANY);
				for (size_t nRowIndex = 0; nRowIndex < rList.rows.size(); ++nRowIndex)
				{
					pList->Append(ToWx(rList.rows[nRowIndex]));
				}
				pList->Enable(rList.bEnabled);
				pList->SetMinSize(wxSize(-1, AiTrainReviewDialogLayout::ListMinHeightPx));
				pSection->Add(pList, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
				m_plainLists.push_back(pList);
			}
		}
		pContentSizer->Add(pSection, 0, wxEXPAND | wxALL, AiTrainReviewDialogLayout::ContentMarginPx);
	}

	if (!rSpec.parameters.empty())
	{
		wxStaticBoxSizer* const pParams = ThemeWidgets::CreateLabeledStaticBoxSizer(
			pContent,
			wxVERTICAL,
			Localization::instance().GetString(STRING_ID::STR_DD_TRAIN_PARAMS_SECTION));
		wxWindow* const pParamsParent = pParams->GetStaticBox();
		for (size_t nParamIndex = 0; nParamIndex < rSpec.parameters.size(); ++nParamIndex)
		{
			const CAiTrainReviewParameter& rParam = rSpec.parameters[nParamIndex];
			const int nId = nControlId++;
			m_actionIds[nId] = rParam.sId;
			if (rParam.bCheckBox)
			{
				wxCheckBox* const pCheck = new wxCheckBox(pParamsParent, nId, ToWx(rParam.sLabel));
				pCheck->SetValue(rParam.bChecked);
				pCheck->Enable(rParam.bEnabled);
				pParams->Add(pCheck, 0, wxEXPAND | wxALL, UI_STATIC_BOX_INSET_PX);
				Bind(wxEVT_CHECKBOX, &CAiTrainReviewDialog::OnAction, this, nId);
				m_paramChecks.push_back(pCheck);
				m_paramSpins.push_back(NULL);
			}
			else
			{
				wxBoxSizer* const pRow = new wxBoxSizer(wxHORIZONTAL);
				pRow->Add(new wxStaticText(pParamsParent, wxID_ANY, ToWx(rParam.sLabel)),
					0, wxALIGN_CENTER_VERTICAL | wxRIGHT, AiTrainReviewDialogLayout::ContentMarginPx);
				wxSpinCtrlDouble* const pSpin = new wxSpinCtrlDouble(
					pParamsParent,
					nId,
					ToWx(rParam.sValue),
					wxDefaultPosition,
					wxSize(AiTrainReviewDialogLayout::SpinWidthPx, -1),
					wxSP_ARROW_KEYS,
					rParam.dMinimum,
					rParam.dMaximum,
					atof(rParam.sValue.c_str()),
					rParam.dIncrement);
				pSpin->Enable(rParam.bEnabled);
				pRow->Add(pSpin, 0);
				pParams->Add(pRow, 0, wxALL, UI_STATIC_BOX_INSET_PX);
				Bind(wxEVT_SPINCTRLDOUBLE, &CAiTrainReviewDialog::OnAction, this, nId);
				m_paramChecks.push_back(NULL);
				m_paramSpins.push_back(pSpin);
			}
		}
		const int nResetId = nControlId++;
		m_actionIds[nResetId] = AiTrainReviewActionIds::ResetParameters;
		m_pResetParamsBtn = new wxButton(
			pParamsParent,
			nResetId,
			Loc.GetString(STRING_ID::STR_DD_TRAIN_RESET_PARAMS_BTN));
		pParams->Add(m_pResetParamsBtn, 0, wxALL, UI_STATIC_BOX_INSET_PX);
		Bind(wxEVT_BUTTON, &CAiTrainReviewDialog::OnAction, this, nResetId);
		pContentSizer->Add(pParams, 0, wxEXPAND | wxALL, AiTrainReviewDialogLayout::ContentMarginPx);
	}
	pContent->SetSizer(pContentSizer);
	pScroll->SetSizer(new wxBoxSizer(wxVERTICAL));
	pScroll->GetSizer()->Add(pContent, 1, wxEXPAND);
	pRoot->Add(pScroll, 1, wxEXPAND);

	wxStdDialogButtonSizer* const pButtons = new wxStdDialogButtonSizer();
	m_pStartBtn = new wxButton(this, wxID_OK, ToWx(rSpec.sStartLabel));
	m_pStartBtn->Enable(rSpec.bStartEnabled);
	pButtons->AddButton(m_pStartBtn);
	pButtons->AddButton(new wxButton(this, wxID_CANCEL));
	pButtons->Realize();

	wxBoxSizer* const pFooter = new wxBoxSizer(wxHORIZONTAL);
	if (rSpec.bShowAssessmentBadge)
	{
		m_pAssessmentBadge = new wxPanel(this, wxID_ANY);
		m_pAssessmentBadge->SetMinSize(
			wxSize(-1, AiTrainReviewDialogLayout::AssessmentBadgeMinHeightPx));
		wxBoxSizer* const pBadgeInner = new wxBoxSizer(wxVERTICAL);
		m_pAssessmentTier = new wxStaticText(m_pAssessmentBadge, wxID_ANY, wxEmptyString);
		{
			wxFont TierFont = m_pAssessmentTier->GetFont();
			TierFont.SetPointSize(TierFont.GetPointSize() + 2);
			TierFont.SetWeight(wxFONTWEIGHT_BOLD);
			m_pAssessmentTier->SetFont(TierFont);
		}
		m_pAssessmentDetail = AiTrainReviewDialogLayout::NewWrappingText(m_pAssessmentBadge);
		pBadgeInner->Add(m_pAssessmentTier, 0, wxEXPAND);
		pBadgeInner->Add(m_pAssessmentDetail, 0, wxEXPAND | wxTOP, UI_LABEL_TIGHT_BOTTOM_PX);
		wxBoxSizer* const pBadgeOuter = new wxBoxSizer(wxVERTICAL);
		pBadgeOuter->Add(pBadgeInner, 1, wxEXPAND | wxALL, UI_FORM_MARGIN_PX);
		m_pAssessmentBadge->SetSizer(pBadgeOuter);

		m_pAssessmentHelpBtn = new wxButton(
			this,
			wxID_ANY,
			Localization::instance().GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_BTN),
			wxDefaultPosition,
			wxSize(
				AiTrainReviewDialogLayout::AssessmentHelpBtnSizePx,
				AiTrainReviewDialogLayout::AssessmentHelpBtnSizePx));
		m_pAssessmentHelpBtn->SetMinSize(wxSize(
			AiTrainReviewDialogLayout::AssessmentHelpBtnSizePx,
			AiTrainReviewDialogLayout::AssessmentHelpBtnSizePx));
		m_pAssessmentHelpBtn->SetMaxSize(wxSize(
			AiTrainReviewDialogLayout::AssessmentHelpBtnSizePx,
			AiTrainReviewDialogLayout::AssessmentHelpBtnSizePx));

		pFooter->Add(m_pAssessmentBadge, 1, wxEXPAND | wxRIGHT, UI_FORM_MARGIN_PX);
		pFooter->Add(m_pAssessmentHelpBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_FORM_MARGIN_PX);
	}
	pFooter->Add(pButtons, 0, wxALIGN_CENTER_VERTICAL);
	pRoot->Add(pFooter, 0, wxEXPAND | wxALL, UI_DIALOG_MARGIN_PX);

	SetSizer(pRoot);
	SetMinSize(wxSize(AiTrainReviewDialogLayout::DialogMinWidthPx,
		AiTrainReviewDialogLayout::DialogMinHeightPx));
	Bind(wxEVT_SIZE, &CAiTrainReviewDialog::OnSize, this);
	RefreshUi();
	WrapAll();
}

void CAiTrainReviewDialog::RefreshAssessmentBadge()
{
	const CAiTrainReviewSpec& rSpec = m_rPresenter.GetSpec();
	if (NULL != m_pStartBtn)
	{
		m_pStartBtn->Enable(rSpec.bStartEnabled);
	}
	if (!rSpec.bShowAssessmentBadge
		|| NULL == m_pAssessmentBadge
		|| NULL == m_pAssessmentTier
		|| NULL == m_pAssessmentDetail)
	{
		return;
	}

	m_pAssessmentTier->SetLabel(ToWx(rSpec.sAssessmentTier));
	const int nBadgeWrap = wxMax(
		GetClientSize().GetWidth() - AiTrainReviewDialogLayout::BadgeWrapRightReservePx,
		AiTrainReviewDialogLayout::BadgeWrapMinWidthPx);
	AiTrainReviewDialogLayout::WrapText(
		m_pAssessmentDetail,
		ToWx(rSpec.sAssessmentDetail),
		nBadgeWrap);

	wxColour Bg;
	wxColour Fg;
	AssessmentBadgeColours(rSpec.eAssessmentLevel, Theme::instance().IsDark(), &Bg, &Fg);
	m_pAssessmentBadge->SetBackgroundStyle(wxBG_STYLE_COLOUR);
	m_pAssessmentBadge->SetBackgroundColour(Bg);
	m_pAssessmentTier->SetBackgroundColour(Bg);
	m_pAssessmentDetail->SetBackgroundColour(Bg);
	m_pAssessmentTier->SetForegroundColour(Fg);
	m_pAssessmentDetail->SetForegroundColour(Fg);
	m_pAssessmentBadge->Layout();
	m_pAssessmentBadge->Refresh();

	if (NULL != m_pAssessmentHelpBtn)
	{
		wxString sTooltip = Localization::instance().GetString(
			STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_GUIDE);
		if (!rSpec.sAssessmentHelp.empty())
		{
			sTooltip = ToWx(rSpec.sAssessmentHelp);
		}
		else
		{
			sTooltip += wxS("\n\n");
			sTooltip += wxString::Format(
				Localization::instance().GetString(STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_CURRENT_FMT),
				ToWx(rSpec.sAssessmentTier),
				ToWx(rSpec.sAssessmentDetail));
		}
		m_pAssessmentHelpBtn->SetToolTip(sTooltip);
	}
}

void CAiTrainReviewDialog::RefreshUi()
{
	if (m_bRefreshingUi)
	{
		return;
	}
	m_bRefreshingUi = true;

	const CAiTrainReviewSpec& rSpec = m_rPresenter.GetSpec();
	size_t nWrapIndex = 0;
	size_t nFileCheckIndex = 0;
	size_t nPlainListIndex = 0;
	bool bAllowUnsafeCheck = false;
	bool bParamsEnabled = !rSpec.parameters.empty();

	for (size_t nParamIndex = 0; nParamIndex < rSpec.parameters.size(); ++nParamIndex)
	{
		if (AiTrainReviewActionIds::OverrideSafeguards == rSpec.parameters[nParamIndex].sId
			&& rSpec.parameters[nParamIndex].bCheckBox)
		{
			bAllowUnsafeCheck = rSpec.parameters[nParamIndex].bChecked;
		}
		else if (!rSpec.parameters[nParamIndex].bEnabled
			&& AiTrainReviewActionIds::OverrideSafeguards != rSpec.parameters[nParamIndex].sId)
		{
			bParamsEnabled = false;
		}
	}

	for (size_t nSectionIndex = 0; nSectionIndex < rSpec.sections.size(); ++nSectionIndex)
	{
		const CAiTrainReviewSection& rSection = rSpec.sections[nSectionIndex];
		for (size_t nParagraphIndex = 0; nParagraphIndex < rSection.paragraphs.size(); ++nParagraphIndex)
		{
			if (nWrapIndex < m_wrapTexts.size() && NULL != m_wrapTexts[nWrapIndex])
			{
				const wxString sLabel = ToWx(rSection.paragraphs[nParagraphIndex]);
				m_wrapTexts[nWrapIndex]->SetLabel(sLabel);
				m_wrapTexts[nWrapIndex]->Show(!sLabel.empty());
			}
			++nWrapIndex;
		}
		for (size_t nPathIndex = 0; nPathIndex < rSection.paths.size(); ++nPathIndex)
		{
			if (nWrapIndex < m_wrapTexts.size() && NULL != m_wrapTexts[nWrapIndex])
			{
				m_wrapTexts[nWrapIndex]->SetLabel(ToWx(rSection.paths[nPathIndex].sValue));
				m_wrapTexts[nWrapIndex]->Show(true);
			}
			++nWrapIndex;
		}
		for (size_t nListIndex = 0; nListIndex < rSection.lists.size(); ++nListIndex)
		{
			const CAiTrainReviewList& rList = rSection.lists[nListIndex];
			if (rList.bCheckable)
			{
				if (nFileCheckIndex < m_fileCheckLists.size()
					&& NULL != m_fileCheckLists[nFileCheckIndex])
				{
					CAiTrainFileCheckListBox* const pList = m_fileCheckLists[nFileCheckIndex];
					pList->SetAllowUnsafeCheck(bAllowUnsafeCheck);
					pList->Freeze();
					const unsigned int unCount = pList->GetCount();
					for (unsigned int unRow = 0; unRow < unCount && unRow < rList.rows.size(); ++unRow)
					{
						pList->SetString(unRow, ToWx(rList.rows[unRow]));
						const bool bSelectable = unRow >= rList.selectable.size()
							|| rList.selectable[unRow];
						pList->SetItemSelectable(unRow, bSelectable);
						const bool bChecked = unRow < rList.checked.size() && rList.checked[unRow];
						pList->Check(unRow, bChecked);
					}
					pList->Enable(rList.bEnabled);
					pList->Thaw();
				}
				++nFileCheckIndex;
			}
			else
			{
				if (nPlainListIndex < m_plainLists.size())
				{
					SyncListBoxRows(m_plainLists[nPlainListIndex], rList.rows, rList.bEnabled);
				}
				++nPlainListIndex;
			}
		}
	}

	for (size_t nParamIndex = 0; nParamIndex < rSpec.parameters.size()
		&& nParamIndex < m_paramChecks.size()
		&& nParamIndex < m_paramSpins.size(); ++nParamIndex)
	{
		const CAiTrainReviewParameter& rParam = rSpec.parameters[nParamIndex];
		if (rParam.bCheckBox && NULL != m_paramChecks[nParamIndex])
		{
			m_paramChecks[nParamIndex]->SetValue(rParam.bChecked);
			m_paramChecks[nParamIndex]->Enable(rParam.bEnabled);
		}
		else if (!rParam.bCheckBox && NULL != m_paramSpins[nParamIndex])
		{
			m_paramSpins[nParamIndex]->SetValue(atof(rParam.sValue.c_str()));
			m_paramSpins[nParamIndex]->Enable(rParam.bEnabled);
		}
	}

	if (NULL != m_pResetParamsBtn)
	{
		m_pResetParamsBtn->Enable(bParamsEnabled);
	}

	RefreshAssessmentBadge();
	WrapAll();
	m_bRefreshingUi = false;
}

void CAiTrainReviewDialog::WrapAll()
{
	const int nWidth = GetClientSize().GetWidth() - (AiTrainReviewDialogLayout::ContentMarginPx * 4);
	for (size_t nIndex = 0; nIndex < m_wrapTexts.size(); ++nIndex)
	{
		if (NULL != m_wrapTexts[nIndex])
		{
			m_wrapTexts[nIndex]->Wrap(nWidth);
		}
	}
	Layout();
}

void CAiTrainReviewDialog::OnAction(wxCommandEvent& rEvent)
{
	if (m_bRefreshingUi)
	{
		return;
	}

	std::map<int, std::string>::const_iterator itAction = m_actionIds.find(rEvent.GetId());
	if (itAction != m_actionIds.end())
	{
		wxWindow* const pControl = FindWindow(rEvent.GetId());
		wxCheckBox* const pCheck = dynamic_cast<wxCheckBox*>(pControl);
		wxSpinCtrlDouble* const pSpin = dynamic_cast<wxSpinCtrlDouble*>(pControl);
		std::string sValue;
		if (NULL != pCheck)
		{
			sValue = pCheck->GetValue() ? "true" : "false";
		}
		else if (NULL != pSpin)
		{
			sValue = std::string(pSpin->GetTextValue().utf8_str());
		}
		m_rPresenter.HandleAction(itAction->second, sValue);
		RefreshUi();
	}
}

void CAiTrainReviewDialog::OnFileCheck(wxCommandEvent& rEvent)
{
	if (m_bRefreshingUi)
	{
		return;
	}

	wxCheckListBox* const pList = dynamic_cast<wxCheckListBox*>(rEvent.GetEventObject());
	if (NULL != pList)
	{
		std::string sValues;
		for (unsigned int nIndex = 0; nIndex < pList->GetCount(); ++nIndex)
		{
			if (pList->IsChecked(nIndex))
			{
				if (!sValues.empty()) { sValues += ","; }
				sValues += std::to_string(nIndex);
			}
		}
		m_rPresenter.HandleAction(AiTrainReviewActionIds::FileSelection, sValues);
		RefreshUi();
	}
}

void CAiTrainReviewDialog::OnSize(wxSizeEvent& rEvent)
{
	rEvent.Skip();
	WrapAll();
	RefreshAssessmentBadge();
}
