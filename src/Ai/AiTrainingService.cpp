#include "Ai/AiTrainingService.h"

#include "ClipInterrogator.h"
#include "ClipManualTags.h"
#include "DeepDanbooru.h"

CAiTrainPreview CAiTrainingService::BuildPrimaryTrainPreview() const
{
	return BuildDeepDanbooruTrainPreview();
}

CAiSecondaryTrainPreview CAiTrainingService::BuildSecondaryTrainPreview() const
{
	return Clip::BuildTrainLoraPreview();
}

bool CAiTrainingService::SyncAndTrainPrimary(const CAiTrainParams& params) const
{
	return CDeepDanbooruManager::instance().SyncAndTrain(params);
}

bool CAiTrainingService::TrainSecondaryFromFeedback(std::string* psError) const
{
	const CAiSecondaryTrainPreview preview = BuildSecondaryTrainPreview();
	bool bOk = false;

	if (preview.bBlocked)
	{
		if (NULL != psError)
		{
			*psError = "Secondary training is blocked (missing script or insufficient pairs).";
		}
	}
	else if (!ExportMergedClipTrainCsv(preview.sTempCsvPath))
	{
		if (NULL != psError)
		{
			*psError = "Failed to export merged training CSV.";
		}
	}
	else
	{
		bOk = Clip::TrainLoraFromFeedback(preview.sTempCsvPath, psError);
	}

	return bOk;
}

bool CAiTrainingService::ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) const
{
	return DeepDanbooruApplyTrainSnapshot(snapshot);
}

void CAiTrainingService::BuildPendingTagCoverage(
	const std::vector<PFile>&           rPendingFiles,
	const std::vector<std::string>&     rPendingNewTags,
	std::vector<CAiPendingTagCoverage>& rOutCoverage) const
{
	::BuildPendingTagCoverage(rPendingFiles, rPendingNewTags, rOutCoverage);
}

CAiTrainReadiness CAiTrainingService::AssessReadiness(
	const CAiTrainPreview&    rPreview,
	const std::vector<PFile>& rSelectedFiles,
	bool                      bUserWantsFullFinetune) const
{
	return AssessDeepDanbooruTrainReadiness(
		rPreview, rSelectedFiles, bUserWantsFullFinetune);
}

CAiTrainSupervision CAiTrainingService::AssessSupervision(
	const std::vector<PFile>& rSelectedFiles) const
{
	return AssessDeepDanbooruTrainSupervision(rSelectedFiles);
}

bool CAiTrainingService::IsFileEligibleForTraining(
	PFile                                     pFile,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut) const
{
	return IsPendingFileEligibleForTraining(
		pFile, rCoverage, rPendingNewTags, pStatusNoteOut);
}

EAiPendingFileTrainStatus CAiTrainingService::ComputeFileTrainStatus(
	PFile                                     pFile,
	bool                                      bSelected,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut) const
{
	return ComputePendingFileTrainStatus(
		pFile, bSelected, rCoverage, rPendingNewTags, pStatusNoteOut);
}

void CAiTrainingService::UpdateFileTrainEntries(
	std::vector<CAiPendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&              rSelectedPaths,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags) const
{
	UpdatePendingFileTrainEntries(
		rEntries, rSelectedPaths, rCoverage, rPendingNewTags);
}

std::vector<std::string> CAiTrainingService::CollectNewTagsOnFiles(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags) const
{
	return ::CollectNewTagsOnFiles(rSelectedFiles, rPendingNewTags);
}

void CAiTrainingService::BuildTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	CAiTrainOutcome&                rOut) const
{
	BuildDeepDanbooruTrainOutcome(rSelectedFiles, rPendingNewTags, rOut);
}

CAiTrainParams CAiTrainingService::ComputeRecommendedTrainParams(
	const CAiTrainPreview& rPreview) const
{
	return ::ComputeRecommendedTrainParams(rPreview);
}

CAiTrainParams CAiTrainingService::ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags) const
{
	return ::ComputeRecommendedTrainParams(nPendingFiles, nPendingTags);
}
