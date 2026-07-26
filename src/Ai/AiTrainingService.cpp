#include "Ai/AiTrainingService.h"

CAiTrainPreview CAiTrainingService::BuildCatalogTrainPreview(
	const IAiModelTrainingBackend* pTraining) const
{
	CAiTrainPreview preview;
	if (NULL != pTraining)
	{
		preview = pTraining->BuildCatalogTrainPreview();
	}
	return preview;
}

CAiSecondaryTrainPreview CAiTrainingService::BuildFeedbackTrainPreview(
	const IAiModelTrainingBackend* pTraining) const
{
	CAiSecondaryTrainPreview preview;
	preview.bBlocked = true;
	if (NULL != pTraining)
	{
		preview = pTraining->BuildFeedbackTrainPreview();
	}
	return preview;
}

bool CAiTrainingService::Train(
	IAiModelTrainingBackend* pTraining,
	CAiTrainParams&          rParams,
	std::string*             psError) const
{
	bool bOk = false;
	if (NULL == pTraining)
	{
		if (NULL != psError)
		{
			*psError = "No training backend available.";
		}
	}
	else
	{
		bOk = pTraining->Train(rParams, psError);
	}
	return bOk;
}

bool CAiTrainingService::ApplyTrainSnapshot(
	IAiModelTrainingBackend* pTraining,
	const CAiTrainSnapshot&  snapshot) const
{
	bool bOk = false;
	if (NULL != pTraining)
	{
		bOk = pTraining->ApplyTrainSnapshot(snapshot);
	}
	return bOk;
}

void CAiTrainingService::BuildPendingTagCoverage(
	const IAiModelTrainingBackend*      pTraining,
	const std::vector<PFile>&           rPendingFiles,
	const std::vector<std::string>&     rPendingNewTags,
	std::vector<CAiPendingTagCoverage>& rOutCoverage) const
{
	if (NULL == pTraining)
	{
		rOutCoverage.clear();
	}
	else
	{
		pTraining->BuildPendingTagCoverage(
			rPendingFiles, rPendingNewTags, rOutCoverage);
	}
}

CAiTrainReadiness CAiTrainingService::AssessReadiness(
	const IAiModelTrainingBackend* pTraining,
	const CAiTrainPreview&         rPreview,
	const std::vector<PFile>&      rSelectedFiles,
	bool                           bUserWantsFullFinetune) const
{
	CAiTrainReadiness readiness;
	if (NULL != pTraining)
	{
		readiness = pTraining->AssessReadiness(
			rPreview, rSelectedFiles, bUserWantsFullFinetune);
	}
	return readiness;
}

CAiTrainSupervision CAiTrainingService::AssessSupervision(
	const IAiModelTrainingBackend* pTraining,
	const std::vector<PFile>&      rSelectedFiles) const
{
	CAiTrainSupervision supervision;
	if (NULL != pTraining)
	{
		supervision = pTraining->AssessSupervision(rSelectedFiles);
	}
	return supervision;
}

bool CAiTrainingService::IsFileEligibleForTraining(
	const IAiModelTrainingBackend*            pTraining,
	PFile                                     pFile,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut) const
{
	bool bOk = false;
	if (NULL != pTraining)
	{
		bOk = pTraining->IsFileEligibleForTraining(
			pFile, rCoverage, rPendingNewTags, pStatusNoteOut);
	}
	return bOk;
}

EAiPendingFileTrainStatus CAiTrainingService::ComputeFileTrainStatus(
	const IAiModelTrainingBackend*            pTraining,
	PFile                                     pFile,
	bool                                      bSelected,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut) const
{
	EAiPendingFileTrainStatus eStatus = EAiPendingFileTrainStatus::NoTrainingData;
	if (NULL != pTraining)
	{
		eStatus = pTraining->ComputeFileTrainStatus(
			pFile, bSelected, rCoverage, rPendingNewTags, pStatusNoteOut);
	}
	return eStatus;
}

void CAiTrainingService::UpdateFileTrainEntries(
	const IAiModelTrainingBackend*            pTraining,
	std::vector<CAiPendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&              rSelectedPaths,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags) const
{
	if (NULL != pTraining)
	{
		pTraining->UpdateFileTrainEntries(
			rEntries, rSelectedPaths, rCoverage, rPendingNewTags);
	}
}

std::vector<std::string> CAiTrainingService::CollectNewTagsOnFiles(
	const IAiModelTrainingBackend*  pTraining,
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags) const
{
	std::vector<std::string> tags;
	if (NULL != pTraining)
	{
		tags = pTraining->CollectNewTagsOnFiles(rSelectedFiles, rPendingNewTags);
	}
	return tags;
}

void CAiTrainingService::BuildTrainOutcome(
	const IAiModelTrainingBackend*  pTraining,
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	CAiTrainOutcome&                rOut) const
{
	if (NULL == pTraining)
	{
		rOut = CAiTrainOutcome();
	}
	else
	{
		pTraining->BuildTrainOutcome(rSelectedFiles, rPendingNewTags, rOut);
	}
}

CAiTrainParams CAiTrainingService::ComputeRecommendedTrainParams(
	const IAiModelTrainingBackend* pTraining,
	const CAiTrainPreview&         rPreview) const
{
	CAiTrainParams params;
	if (NULL != pTraining)
	{
		params = pTraining->ComputeRecommendedTrainParams(rPreview);
	}
	return params;
}

CAiTrainParams CAiTrainingService::ComputeRecommendedTrainParams(
	const IAiModelTrainingBackend* pTraining,
	int                            nPendingFiles,
	int                            nPendingTags) const
{
	CAiTrainParams params;
	if (NULL != pTraining)
	{
		params = pTraining->ComputeRecommendedTrainParams(nPendingFiles, nPendingTags);
	}
	return params;
}
