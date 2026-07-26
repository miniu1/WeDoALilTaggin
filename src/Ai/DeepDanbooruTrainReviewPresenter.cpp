#include "Ai/DeepDanbooruTrainReviewPresenter.h"

#include "Ai/AiTrainReviewActionIds.h"
#include "DeepDanbooru.h"
#include "Models/IAiTrainingModel.h"
#include "Localization.h"

#include <cstdlib>
#include <set>
#include <sstream>

namespace
{
std::string ToStd(const wxString& sText)
{
	return std::string(sText.utf8_str());
}

wxString ToWx(const std::string& sText)
{
	return wxString(sText.c_str(), wxConvUTF8);
}

std::string AssessmentTierLabel(Localization& rLoc, EAiTrainReadinessLevel eLevel)
{
	STRING_ID eId = STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_GOOD;
	if (EAiTrainReadinessLevel::Blocked == eLevel)
	{
		eId = STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_BLOCKED;
	}
	else if (EAiTrainReadinessLevel::Insufficient == eLevel)
	{
		eId = STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_INSUFFICIENT;
	}
	else if (EAiTrainReadinessLevel::Marginal == eLevel)
	{
		eId = STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_MARGINAL;
	}
	return ToStd(rLoc.GetString(eId));
}

std::string FormatReadinessDetail(
	Localization&              rLoc,
	const CAiTrainReadiness&   rReadiness,
	int                        nTotalPendingFiles,
	bool                       bSelectionEmpty)
{
	wxString sDetail;
	if (EAiTrainReadinessLevel::Blocked == rReadiness.eLevel)
	{
		if (bSelectionEmpty && nTotalPendingFiles > 0)
		{
			sDetail = rLoc.GetString(STRING_ID::STR_DD_TRAIN_NO_FILES_SELECTED);
		}
		else
		{
			sDetail = rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_BLOCKED);
		}
	}
	else if (EAiTrainReadinessLevel::Insufficient == rReadiness.eLevel)
	{
		if (rReadiness.nPendingTags > 0 && !rReadiness.sWorstTagName.empty())
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FMT),
				ToWx(rReadiness.sWorstTagName),
				rReadiness.nWorstTagPositives,
				DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
		}
		else if (rReadiness.bModelExists
			&& rReadiness.nPendingFiles < DD_MIN_PENDING_FILES_FINETUNE)
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FILES_FMT),
				DD_MIN_PENDING_FILES_FINETUNE,
				rReadiness.nPendingFiles);
		}
		else if (0 == rReadiness.nPendingTags
			&& rReadiness.nPendingExistingTags > 0
			&& !rReadiness.sWorstExistingTagName.empty())
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_EXISTING_FMT),
				ToWx(rReadiness.sWorstExistingTagName),
				rReadiness.nWorstExistingTagPositives,
				DD_FINETUNE_MIN_POSITIVES_PER_TAG);
		}
		else
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FMT),
				ToWx(rReadiness.sWorstTagName.empty() ? "?" : rReadiness.sWorstTagName),
				rReadiness.nWorstTagPositives,
				DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
		}
	}
	else if (EAiTrainReadinessLevel::Marginal == rReadiness.eLevel)
	{
		if (rReadiness.nPendingFiles >= DD_PARTIAL_BATCH_MIN
			&& rReadiness.nPendingFiles < DD_FULL_BATCH_MIN)
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_FMT),
				rReadiness.nPendingFiles);
		}
		else if (rReadiness.nPendingFiles < DD_RECOMMENDED_PENDING_FILES)
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_SMALL_FMT),
				rReadiness.nPendingFiles,
				DD_RECOMMENDED_PENDING_FILES);
		}
		else if (rReadiness.bModelExists
			&& rReadiness.nTrainingDbImages < DD_RECOMMENDED_TRAINING_DB_IMAGES)
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_DB_FMT),
				rReadiness.nPendingFiles,
				rReadiness.nTrainingDbImages);
		}
		else if (rReadiness.nPendingTags > 0 && !rReadiness.sWorstTagName.empty())
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_NEW_TAG_FMT),
				rReadiness.nPendingFiles,
				ToWx(rReadiness.sWorstTagName),
				rReadiness.nWorstTagPositives,
				DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG);
		}
		else if (0 == rReadiness.nPendingTags
			&& rReadiness.nPendingExistingTags > 0
			&& !rReadiness.sWorstExistingTagName.empty())
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_EXISTING_FMT),
				rReadiness.nPendingFiles,
				ToWx(rReadiness.sWorstExistingTagName),
				rReadiness.nWorstExistingTagPositives,
				DD_FINETUNE_GOOD_POSITIVES_PER_TAG);
		}
		else
		{
			sDetail = wxString::Format(
				rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_SMALL_FMT),
				rReadiness.nPendingFiles,
				DD_RECOMMENDED_PENDING_FILES);
		}
	}
	else if (rReadiness.nPendingTags > 0)
	{
		sDetail = wxString::Format(
			rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_GOOD_FMT),
			rReadiness.nPendingFiles,
			rReadiness.nWorstTagPositives);
	}
	else
	{
		sDetail = wxString::Format(
			rLoc.GetString(STRING_ID::STR_DD_TRAIN_READINESS_GOOD_FINETUNE_FMT),
			rReadiness.nPendingFiles,
			rReadiness.nWorstExistingTagPositives);
	}
	return ToStd(sDetail);
}

std::vector<unsigned int> ParseIndexes(const std::string& sValue)
{
	std::vector<unsigned int> indexes;
	std::stringstream Stream(sValue);
	std::string sToken;
	while (std::getline(Stream, sToken, ','))
	{
		if (!sToken.empty())
		{
			indexes.push_back(static_cast<unsigned int>(strtoul(sToken.c_str(), NULL, 10)));
		}
	}
	return indexes;
}

wxString ModeLabel(EAiTrainMode eMode)
{
	wxString sLabel = wxS("Head-only");
	if (EAiTrainMode::FullFinetune == eMode)
	{
		sLabel = wxS("Full fine-tune");
	}
	else if (EAiTrainMode::PartialIdealButUnavailable == eMode)
	{
		sLabel = wxS("Partial (ideal, unavailable)");
	}
	return sLabel;
}

bool IsTagCoverageAttentionWorthy(const CAiPendingTagCoverage& rRow)
{
	bool bWorthy = false;
	if (rRow.bIsNewTag)
	{
		bWorthy = rRow.nPositivePendingFiles > 0;
	}
	else
	{
		bWorthy = rRow.nPositivePendingFiles > 0
			&& rRow.nPositivePendingFiles < DD_FINETUNE_GOOD_POSITIVES_PER_TAG;
	}
	return bWorthy;
}

int CountDeferredNewTagsOnSelection(const std::vector<CAiPendingTagCoverage>& rCoverage)
{
	int nDeferred = 0;
	for (size_t nIndex = 0; nIndex < rCoverage.size(); ++nIndex)
	{
		if (rCoverage[nIndex].bIsNewTag && 0 == rCoverage[nIndex].nPositivePendingFiles)
		{
			++nDeferred;
		}
	}
	return nDeferred;
}

wxString FormatTagCoverageRow(
	Localization&                rLoc,
	const CAiPendingTagCoverage& rRow,
	int                          nPendingFiles)
{
	wxString sSuffix;
	if (rRow.bIsNewTag)
	{
		sSuffix += rLoc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NEW_SUFFIX);
		if (rRow.nPositivePendingFiles < DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG)
		{
			sSuffix += rLoc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_BELOW_MIN_SUFFIX);
		}
	}
	else if (rRow.nPositivePendingFiles < DD_FINETUNE_MIN_POSITIVES_PER_TAG)
	{
		sSuffix += rLoc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_BELOW_MIN_SUFFIX);
	}
	else if (rRow.nPositivePendingFiles < DD_FINETUNE_GOOD_POSITIVES_PER_TAG)
	{
		sSuffix += rLoc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_EXISTING_THIN_SUFFIX);
	}
	return wxString::Format(
		rLoc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_FMT),
		ToWx(rRow.sTag),
		rRow.nPositivePendingFiles,
		nPendingFiles,
		sSuffix);
}

wxString FormatOutcomeRow(Localization& rLoc, const CAiTrainTagOutcomeRow& rRow)
{
	return wxString::Format(
		rLoc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_TAG_ROW_FMT),
		ToWx(rRow.sTag),
		rRow.nSelectedImages);
}

bool IsFileChecklistItemSelectable(
	const CAiPendingFileTrainEntry& rEntry,
	bool                            bOverrideSafeguards)
{
	bool bSelectable = false;
	if (NULL == rEntry.pFile)
	{
		bSelectable = false;
	}
	else if (bOverrideSafeguards)
	{
		bSelectable = true;
	}
	else
	{
		bSelectable = EAiPendingFileTrainStatus::NoTrainingData != rEntry.eStatus
			&& EAiPendingFileTrainStatus::BlockedNewTagCoverage != rEntry.eStatus;
	}
	return bSelectable;
}

std::string FormatFileChecklistLabel(
	Localization&                   rLoc,
	const CAiPendingFileTrainEntry& rEntry,
	bool                            bSelectable)
{
	wxString sLabel = ToWx(rEntry.sDisplayLine) + wxS(" \u2014 ");
	if (EAiPendingFileTrainStatus::BlockedNewTagCoverage == rEntry.eStatus)
	{
		sLabel += wxString::Format(
			rLoc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_BLOCKED_FMT),
			ToWx(rEntry.sStatusNote));
	}
	else if (EAiPendingFileTrainStatus::NoTrainingData == rEntry.eStatus)
	{
		sLabel += rLoc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_NO_DATA);
	}
	else if (EAiPendingFileTrainStatus::NotSelected == rEntry.eStatus)
	{
		sLabel += rLoc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_NOT_SELECTED);
	}
	else
	{
		sLabel += rLoc.GetString(STRING_ID::STR_DD_TRAIN_FILE_STATUS_READY);
	}

	if (!bSelectable)
	{
		sLabel = wxString(wxUniChar(0x1F512)) + wxS(" ") + sLabel;
	}
	return ToStd(sLabel);
}
}

CDeepDanbooruTrainReviewPresenter::CDeepDanbooruTrainReviewPresenter(
	IAiTrainingModel& rTraining)
	: m_rTraining(rTraining),
	  m_preview(m_rTraining.BuildTrainPreview()),
	  m_params(m_preview.recommended),
	  m_readiness(m_preview.readiness),
	  m_bOverrideSafeguards(false)
{
	m_selected.resize(m_preview.pendingFiles.size(), false);
	HandleAction(AiTrainReviewActionIds::SelectTrainable, std::string());
}

const CAiTrainReviewSpec& CDeepDanbooruTrainReviewPresenter::GetSpec() const
{
	return m_spec;
}

void CDeepDanbooruTrainReviewPresenter::HandleAction(
	const std::string& sActionId,
	const std::string& sValue)
{
	if (AiTrainReviewActionIds::FileSelection == sActionId)
	{
		m_selected.assign(m_preview.pendingFiles.size(), false);
		const std::vector<unsigned int> indexes = ParseIndexes(sValue);
		for (size_t nIndex = 0; nIndex < indexes.size(); ++nIndex)
		{
			if (indexes[nIndex] < m_selected.size()
				&& indexes[nIndex] < m_preview.pendingFiles.size()
				&& IsFileChecklistItemSelectable(
					m_preview.pendingFiles[indexes[nIndex]], m_bOverrideSafeguards))
			{
				m_selected[indexes[nIndex]] = true;
			}
		}
	}
	else if (AiTrainReviewActionIds::SelectAll == sActionId)
	{
		for (size_t nIndex = 0; nIndex < m_selected.size(); ++nIndex)
		{
			if (nIndex < m_preview.pendingFiles.size())
			{
				m_selected[nIndex] = IsFileChecklistItemSelectable(
					m_preview.pendingFiles[nIndex], m_bOverrideSafeguards);
			}
			else
			{
				m_selected[nIndex] = false;
			}
		}
	}
	else if (AiTrainReviewActionIds::SelectNone == sActionId)
	{
		m_selected.assign(m_preview.pendingFiles.size(), false);
	}
	else if (AiTrainReviewActionIds::SelectTrainable == sActionId)
	{
		std::vector<PFile> selectedFiles;
		for (size_t nIndex = 0; nIndex < m_preview.pendingFiles.size(); ++nIndex)
		{
			PFile pFile = m_preview.pendingFiles[nIndex].pFile;
			bool bEligible = false;
			if (NULL != pFile)
			{
				selectedFiles.push_back(pFile);
				std::vector<CAiPendingTagCoverage> coverage;
				m_rTraining.BuildPendingTagCoverage(selectedFiles, m_preview.pendingTagNames, coverage);
				bEligible = m_rTraining.IsFileEligibleForTraining(
					pFile, coverage, m_preview.pendingTagNames);
				if (!bEligible)
				{
					selectedFiles.pop_back();
				}
			}
			m_selected[nIndex] = bEligible;
		}
	}
	else if (AiTrainReviewActionIds::OverrideSafeguards == sActionId)
	{
		m_bOverrideSafeguards = "true" == sValue;
	}
	else if (AiTrainReviewActionIds::EpochCount == sActionId)
	{
		m_params.nEpochCount = static_cast<int>(strtol(sValue.c_str(), NULL, 10));
	}
	else if (AiTrainReviewActionIds::LearningRate == sActionId)
	{
		m_params.fLearningRate = static_cast<float>(strtod(sValue.c_str(), NULL));
	}
	else if (AiTrainReviewActionIds::HeadOnly == sActionId)
	{
		m_params.bHeadOnly = "true" == sValue;
	}
	else if (AiTrainReviewActionIds::NewImagesOnly == sActionId)
	{
		m_params.bNewImagesOnly = "true" == sValue;
	}
	else if (AiTrainReviewActionIds::ResetParameters == sActionId)
	{
		m_params = m_preview.recommended;
	}
	RefreshSelection();
}

bool CDeepDanbooruTrainReviewPresenter::IsTrainingBlocked() const
{
	bool bBlocked = GetSelectedFiles().empty()
		|| EAiTrainReadinessLevel::Blocked == m_readiness.eLevel;
	if (!bBlocked && !m_bOverrideSafeguards)
	{
		bBlocked = EAiTrainReadinessLevel::Insufficient == m_readiness.eLevel;
	}
	return bBlocked;
}

CAiTrainParams CDeepDanbooruTrainReviewPresenter::GetPrimaryTrainParams() const
{
	CAiTrainParams Params = m_params;
	Params.bBlocked = IsTrainingBlocked();
	Params.selectedFilePaths.clear();
	for (size_t nIndex = 0; nIndex < m_selected.size(); ++nIndex)
	{
		if (m_selected[nIndex] && nIndex < m_preview.pendingFiles.size())
		{
			Params.selectedFilePaths.push_back(m_preview.pendingFiles[nIndex].sFilePath);
		}
	}
	return Params;
}

bool CDeepDanbooruTrainReviewPresenter::StartTraining(std::string* psError)
{
	bool bSuccess = false;
	if (IsTrainingBlocked())
	{
		if (NULL != psError) { *psError = "Training is blocked by the current review selection."; }
	}
	else
	{
		CAiTrainParams Params = GetPrimaryTrainParams();
		bSuccess = m_rTraining.Train(EAiBackendRole::Primary, Params, psError);
		if ((!bSuccess) && (NULL != psError) && (psError->empty()))
		{
			*psError = "DeepDanbooru training could not be started.";
		}
	}
	return bSuccess;
}

std::vector<PFile> CDeepDanbooruTrainReviewPresenter::GetSelectedFiles() const
{
	std::vector<PFile> Files;
	for (size_t nIndex = 0; nIndex < m_selected.size(); ++nIndex)
	{
		if (m_selected[nIndex] && nIndex < m_preview.pendingFiles.size()
			&& NULL != m_preview.pendingFiles[nIndex].pFile)
		{
			Files.push_back(m_preview.pendingFiles[nIndex].pFile);
		}
	}
	return Files;
}

void CDeepDanbooruTrainReviewPresenter::RefreshSelection()
{
	if (!m_bOverrideSafeguards)
	{
		for (size_t nIndex = 0; nIndex < m_selected.size() && nIndex < m_preview.pendingFiles.size();
			++nIndex)
		{
			if (m_selected[nIndex]
				&& !IsFileChecklistItemSelectable(m_preview.pendingFiles[nIndex], false))
			{
				m_selected[nIndex] = false;
			}
		}
	}

	const std::vector<PFile> selectedFiles = GetSelectedFiles();
	m_rTraining.BuildPendingTagCoverage(selectedFiles, m_preview.pendingTagNames, m_coverage);
	std::set<std::string> selectedPaths;
	for (size_t nIndex = 0; nIndex < m_selected.size(); ++nIndex)
	{
		if (m_selected[nIndex] && nIndex < m_preview.pendingFiles.size())
		{
			selectedPaths.insert(m_preview.pendingFiles[nIndex].sFilePath);
		}
	}
	m_rTraining.UpdateFileTrainEntries(
		m_preview.pendingFiles, selectedPaths, m_coverage, m_preview.pendingTagNames);

	if (!m_bOverrideSafeguards)
	{
		for (size_t nIndex = 0; nIndex < m_selected.size() && nIndex < m_preview.pendingFiles.size();
			++nIndex)
		{
			if (m_selected[nIndex]
				&& !IsFileChecklistItemSelectable(m_preview.pendingFiles[nIndex], false))
			{
				m_selected[nIndex] = false;
			}
		}
	}

	m_readiness = m_rTraining.AssessReadiness(m_preview, GetSelectedFiles(), !m_params.bHeadOnly);
	RebuildSpec();
}

void CDeepDanbooruTrainReviewPresenter::RebuildSpec()
{
	Localization& Loc = Localization::instance();
	const std::vector<PFile> selectedFiles = GetSelectedFiles();
	const int nTotalPendingFiles = static_cast<int>(m_preview.pendingFiles.size());
	const int nSelectedFiles = static_cast<int>(selectedFiles.size());
	const bool bWantFull = !m_params.bHeadOnly;
	const CAiTrainSupervision Supervision = m_rTraining.AssessSupervision(selectedFiles);
	CAiTrainOutcome Outcome;
	m_rTraining.BuildTrainOutcome(selectedFiles, m_preview.pendingTagNames, Outcome);

	m_spec = CAiTrainReviewSpec();
	m_spec.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_TITLE));
	m_spec.sStartLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_START_BTN));
	m_spec.bStartEnabled = !IsTrainingBlocked();
	m_spec.bShowAssessmentBadge = true;
	m_spec.eAssessmentLevel = m_readiness.eLevel;
	m_spec.sAssessmentTier = AssessmentTierLabel(Loc, m_readiness.eLevel);
	m_spec.sAssessmentDetail = FormatReadinessDetail(
		Loc,
		m_readiness,
		nTotalPendingFiles,
		selectedFiles.empty());
	m_spec.sAssessmentHelp.clear();

	CAiTrainReviewSection Paths;
	Paths.eKind = EAiTrainReviewSectionKind::Paths;
	Paths.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_PROJECT_SECTION));
	Paths.paths.push_back({
		ToStd(Loc.GetString(STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL)),
		m_preview.sProjectPath });
	{
		wxString sModelValue = ToWx(m_preview.sModelPath);
		sModelValue += wxS(" (");
		sModelValue += Loc.GetString(
			m_preview.bModelExists
				? STRING_ID::STR_DD_TRAIN_MODEL_EXISTS
				: STRING_ID::STR_DD_TRAIN_MODEL_MISSING);
		sModelValue += wxS(")");
		Paths.paths.push_back({
			ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_MODEL_LABEL)),
			ToStd(sModelValue) });
	}
	m_spec.sections.push_back(Paths);

	CAiTrainReviewSection Pending;
	Pending.eKind = EAiTrainReviewSectionKind::Lists;
	Pending.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_PENDING_SECTION));
	if (EAiTrainReadinessLevel::Blocked == m_readiness.eLevel && 0 == nTotalPendingFiles)
	{
		Pending.paragraphs.push_back(ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_BLOCKED)));
	}
	else if (selectedFiles.empty())
	{
		Pending.paragraphs.push_back(ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_NO_FILES_SELECTED)));
	}
	else
	{
		Pending.paragraphs.push_back(ToStd(wxString::Format(
			Loc.GetString(STRING_ID::STR_DD_TRAIN_SELECTED_SUMMARY_FMT),
			m_readiness.nPendingFiles,
			nTotalPendingFiles,
			m_readiness.nPendingTags)));
	}
	if (Supervision.bWeakModelOnlyLabels
		&& !selectedFiles.empty()
		&& EAiTrainReadinessLevel::Insufficient != m_readiness.eLevel
		&& EAiTrainReadinessLevel::Blocked != m_readiness.eLevel)
	{
		Pending.paragraphs.push_back(
			ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_SUPERVISION_WARNING)));
	}
	else
	{
		Pending.paragraphs.push_back(std::string());
	}

	CAiTrainReviewList Files;
	Files.sLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_FILES_LABEL));
	Files.bEnabled = true;
	Files.bCheckable = true;
	for (size_t nIndex = 0; nIndex < m_preview.pendingFiles.size(); ++nIndex)
	{
		const bool bSelectable = IsFileChecklistItemSelectable(
			m_preview.pendingFiles[nIndex], m_bOverrideSafeguards);
		Files.rows.push_back(FormatFileChecklistLabel(
			Loc, m_preview.pendingFiles[nIndex], bSelectable));
		Files.checked.push_back(nIndex < m_selected.size() && m_selected[nIndex]);
		Files.selectable.push_back(bSelectable);
	}
	Pending.lists.push_back(Files);

	CAiTrainReviewList Tags;
	Tags.sLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_TAGS_LABEL));
	Tags.rows = m_preview.pendingTagNames;
	Tags.bEnabled = !Tags.rows.empty();
	Tags.bCheckable = false;
	Pending.lists.push_back(Tags);
	m_spec.sections.push_back(Pending);

	CAiTrainReviewSection Coverage;
	Coverage.eKind = EAiTrainReviewSectionKind::Lists;
	Coverage.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_SECTION));
	{
		wxString sIntro = wxString::Format(
			Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_INTRO_FMT),
			DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG,
			DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG,
			DD_FINETUNE_MIN_POSITIVES_PER_TAG,
			DD_FINETUNE_GOOD_POSITIVES_PER_TAG);
		const int nDeferredNewTags = CountDeferredNewTagsOnSelection(m_coverage);
		if (nDeferredNewTags > 0)
		{
			sIntro += wxS("\n");
			sIntro += wxString::Format(
				Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_DEFERRED_FMT),
				nDeferredNewTags);
		}
		if (m_readiness.nPendingTags > 0 && !m_readiness.sWorstTagName.empty())
		{
			sIntro += wxS("\n");
			sIntro += wxString::Format(
				Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_WORST_FMT),
				ToWx(m_readiness.sWorstTagName),
				m_readiness.nWorstTagPositives,
				nSelectedFiles,
				DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
		}
		else if (!selectedFiles.empty() && 0 == m_readiness.nPendingTags)
		{
			sIntro += wxS("\n");
			if (!m_readiness.sWorstExistingTagName.empty())
			{
				sIntro += wxString::Format(
					Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_WORST_EXISTING_FMT),
					ToWx(m_readiness.sWorstExistingTagName),
					m_readiness.nWorstExistingTagPositives,
					nSelectedFiles,
					DD_FINETUNE_MIN_POSITIVES_PER_TAG);
			}
			else
			{
				sIntro += Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NO_NEW_ON_SELECTION);
			}
		}
		int nHiddenWellCovered = 0;
		CAiTrainReviewList CoverageList;
		CoverageList.sLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_TAGS_LABEL));
		CoverageList.bCheckable = false;
		for (size_t nIndex = 0; nIndex < m_coverage.size(); ++nIndex)
		{
			if (IsTagCoverageAttentionWorthy(m_coverage[nIndex]))
			{
				CoverageList.rows.push_back(ToStd(
					FormatTagCoverageRow(Loc, m_coverage[nIndex], nSelectedFiles)));
			}
			else
			{
				++nHiddenWellCovered;
			}
		}
		if (CoverageList.rows.empty())
		{
			CoverageList.rows.push_back(
				ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NONE_ON_SELECTION)));
			CoverageList.bEnabled = false;
		}
		else
		{
			CoverageList.bEnabled = true;
		}
		if (nHiddenWellCovered > 0)
		{
			sIntro += wxS("\n");
			sIntro += wxString::Format(
				Loc.GetString(STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_HIDDEN_FMT),
				nHiddenWellCovered);
		}
		Coverage.paragraphs.push_back(ToStd(sIntro));
		Coverage.lists.push_back(CoverageList);
	}
	m_spec.sections.push_back(Coverage);

	CAiTrainReviewSection Feedback;
	Feedback.eKind = EAiTrainReviewSectionKind::Lists;
	Feedback.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_FEEDBACK_SECTION));
	Feedback.paragraphs.push_back(ToStd(wxString::Format(
		Loc.GetString(STRING_ID::STR_DD_TRAIN_FEEDBACK_SUMMARY_FMT),
		m_preview.primaryFeedback.nUniqueImages,
		m_preview.primaryFeedback.nAcceptedPairs,
		m_preview.primaryFeedback.nRejectedPairs,
		m_preview.primaryFeedback.nSinceLastTrain)));
	CAiTrainReviewList FeedbackFiles;
	FeedbackFiles.sLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_FILES_LABEL));
	FeedbackFiles.rows = m_preview.primaryFeedbackFileLines;
	FeedbackFiles.bCheckable = false;
	if (FeedbackFiles.rows.empty())
	{
		FeedbackFiles.rows.push_back(ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_NO_PENDING)));
		FeedbackFiles.bEnabled = false;
	}
	else
	{
		FeedbackFiles.bEnabled = true;
	}
	Feedback.lists.push_back(FeedbackFiles);
	m_spec.sections.push_back(Feedback);

	CAiTrainReviewSection Mode;
	Mode.eKind = EAiTrainReviewSectionKind::Note;
	Mode.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_SECTION));
	Mode.paragraphs.push_back(ToStd(wxString::Format(
		Loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_RECOMMENDED_FMT),
		ModeLabel(m_readiness.eRecommendedMode),
		ToWx(m_readiness.sModelType))));
	{
		wxString sNote;
		if (EAiTrainMode::PartialIdealButUnavailable == m_readiness.eRecommendedMode)
		{
			sNote = Loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_PARTIAL_ADVISORY);
		}
		if (m_params.bHeadOnly)
		{
			if (!sNote.empty()) { sNote += wxS("\n"); }
			sNote += Loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_HEAD_ONLY_NOTE);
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
				Loc.GetString(STRING_ID::STR_DD_TRAIN_MODE_FULL_WARNING),
				DD_FULL_BATCH_MIN,
				DD_FULL_MIN_POSITIVES_PER_TAG);
		}
		Mode.paragraphs.push_back(ToStd(sNote));
	}
	Mode.paragraphs.push_back(ToStd(wxString::Format(
		Loc.GetString(STRING_ID::STR_DD_TRAIN_PARAMS_RATIONALE_FMT),
		m_readiness.nPendingFiles,
		m_readiness.nPendingTags,
		m_readiness.nTrainingDbImages)));
	Mode.paragraphs.push_back(ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_STEPS_NOTE)));
	m_spec.sections.push_back(Mode);

	CAiTrainReviewSection OutcomeSection;
	OutcomeSection.eKind = EAiTrainReviewSectionKind::Lists;
	OutcomeSection.sTitle = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_SECTION));
	OutcomeSection.paragraphs.push_back(
		ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_INTRO)));
	if (selectedFiles.empty())
	{
		OutcomeSection.paragraphs.push_back(
			ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NONE)));
	}
	else
	{
		OutcomeSection.paragraphs.push_back(ToStd(wxString::Format(
			Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_SUMMARY_FMT),
			static_cast<int>(Outcome.newTags.size()),
			static_cast<int>(Outcome.fineTunedTags.size()),
			nSelectedFiles)));
	}
	if (Outcome.bWillAppendTagsTxt)
	{
		OutcomeSection.paragraphs.push_back(
			ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_EXPAND_NOTE)));
	}
	else
	{
		OutcomeSection.paragraphs.push_back(std::string());
	}

	CAiTrainReviewList NewTags;
	NewTags.sLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NEW_LABEL));
	NewTags.bCheckable = false;
	if (Outcome.newTags.empty())
	{
		NewTags.rows.push_back(ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NO_NEW)));
		NewTags.bEnabled = false;
	}
	else
	{
		NewTags.bEnabled = true;
		for (size_t nIndex = 0; nIndex < Outcome.newTags.size(); ++nIndex)
		{
			NewTags.rows.push_back(ToStd(FormatOutcomeRow(Loc, Outcome.newTags[nIndex])));
		}
	}
	OutcomeSection.lists.push_back(NewTags);

	CAiTrainReviewList FineTuneTags;
	FineTuneTags.sLabel = ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_FINETUNE_LABEL));
	FineTuneTags.bCheckable = false;
	if (Outcome.fineTunedTags.empty())
	{
		FineTuneTags.rows.push_back(
			ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OUTCOME_NO_FINETUNE)));
		FineTuneTags.bEnabled = false;
	}
	else
	{
		FineTuneTags.bEnabled = true;
		for (size_t nIndex = 0; nIndex < Outcome.fineTunedTags.size(); ++nIndex)
		{
			FineTuneTags.rows.push_back(
				ToStd(FormatOutcomeRow(Loc, Outcome.fineTunedTags[nIndex])));
		}
	}
	OutcomeSection.lists.push_back(FineTuneTags);
	m_spec.sections.push_back(OutcomeSection);

	const bool bParamsEnabled = EAiTrainReadinessLevel::Blocked != m_readiness.eLevel;
	m_spec.parameters.push_back({ AiTrainReviewActionIds::EpochCount,
		ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_EPOCHS_LABEL)), std::to_string(m_params.nEpochCount),
		std::string(), bParamsEnabled, false, false, 1, m_params.nMaxEpochCount, 1.0,
		static_cast<double>(m_params.nMaxEpochCount), 1.0 });
	m_spec.parameters.push_back({ AiTrainReviewActionIds::LearningRate,
		ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_LR_LABEL)), std::to_string(m_params.fLearningRate),
		std::string(), bParamsEnabled, false, false, 0, 0, 0.00001, 10.0, 0.00001 });
	m_spec.parameters.push_back({ AiTrainReviewActionIds::HeadOnly,
		ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_HEAD_ONLY_LABEL)), std::string(),
		std::string(), bParamsEnabled, true, m_params.bHeadOnly, 0, 0, 0.0, 0.0, 0.0 });
	m_spec.parameters.push_back({ AiTrainReviewActionIds::NewImagesOnly,
		ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_NEW_IMAGES_ONLY_LABEL)), std::string(),
		std::string(), bParamsEnabled, true, m_params.bNewImagesOnly, 0, 0, 0.0, 0.0, 0.0 });
	m_spec.parameters.push_back({ AiTrainReviewActionIds::OverrideSafeguards,
		ToStd(Loc.GetString(STRING_ID::STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_LABEL)), std::string(),
		std::string(), true, true, m_bOverrideSafeguards, 0, 0, 0.0, 0.0, 0.0 });
}
