#include "AiTrainingModel.h"

#include "Ai/IAiConfigStore.h"
#include "Ai/IAiFeedbackStore.h"
#include "Ai/IAiTrainingEngine.h"

AiTrainingModel::AiTrainingModel(
	IAiTrainingEngine& rEngine,
	IAiFeedbackStore&  rFeedback,
	IAiConfigStore&    rConfig)
	: m_rEngine(rEngine),
	  m_rFeedback(rFeedback),
	  m_rConfig(rConfig)
{
}

void AiTrainingModel::MarkFileDirty(PFile pFile)
{
	m_rEngine.MarkFileDirty(pFile);
}

void AiTrainingModel::AddNewFile(PFile pFile)
{
	m_rEngine.AddNewFile(pFile);
}

void AiTrainingModel::AddNewTag(PTag pTag)
{
	m_rEngine.AddNewTag(pTag);
}

void AiTrainingModel::RemoveNewFile(PFile pFile)
{
	m_rEngine.RemoveNewFile(pFile);
}

void AiTrainingModel::RemoveNewTagIfUnused(PTag pTag)
{
	m_rEngine.RemoveNewTagIfUnused(pTag);
}

void AiTrainingModel::RefreshPending()
{
	m_rEngine.RefreshPending();
}

void AiTrainingModel::ClearPendingQueue()
{
	m_rEngine.ClearPendingQueue();
}

void AiTrainingModel::RestorePendingQueue(
	const std::vector<std::string>& filePaths,
	const std::vector<std::string>& tagNames)
{
	m_rEngine.RestorePendingQueue(filePaths, tagNames);
}

void AiTrainingModel::LoadPendingFromDisk()
{
	m_rEngine.LoadPendingFromDisk();
}

int AiTrainingModel::PendingFileCount() const
{
	return m_rEngine.PendingFileCount();
}

int AiTrainingModel::PendingTagCount() const
{
	return m_rEngine.PendingTagCount();
}

const std::vector<PFile>& AiTrainingModel::GetPendingFiles() const
{
	return m_rEngine.GetPendingFiles();
}

const std::vector<PTag>& AiTrainingModel::GetPendingTags() const
{
	return m_rEngine.GetPendingTags();
}

bool AiTrainingModel::DoesTagExistInVocabulary(PTag pTag) const
{
	return m_rEngine.DoesTagExistInVocabulary(pTag);
}

CAiTrainPreview AiTrainingModel::BuildTrainPreview() const
{
	return m_rEngine.BuildPrimaryTrainPreview();
}

CAiSecondaryTrainPreview AiTrainingModel::BuildSecondaryTrainPreview() const
{
	return m_rEngine.BuildSecondaryTrainPreview();
}

bool AiTrainingModel::SyncAndTrain(const CAiTrainParams& params)
{
	return m_rEngine.SyncAndTrainPrimary(params);
}

bool AiTrainingModel::TrainSecondaryFromFeedback(std::string* psError)
{
	return m_rEngine.TrainSecondaryFromFeedback(psError);
}

void AiTrainingModel::InvalidateVocabularyCache()
{
	m_rEngine.InvalidateVocabularyCache();
}

void AiTrainingModel::BuildPendingTagCoverage(
	const std::vector<PFile>&           rPendingFiles,
	const std::vector<std::string>&     rPendingNewTags,
	std::vector<CAiPendingTagCoverage>& rOutCoverage)
{
	m_rEngine.BuildPendingTagCoverage(rPendingFiles, rPendingNewTags, rOutCoverage);
}

CAiTrainReadiness AiTrainingModel::AssessReadiness(
	const CAiTrainPreview&    rPreview,
	const std::vector<PFile>& rSelectedFiles,
	bool                      bUserWantsFullFinetune)
{
	return m_rEngine.AssessReadiness(rPreview, rSelectedFiles, bUserWantsFullFinetune);
}

CAiTrainSupervision AiTrainingModel::AssessSupervision(
	const std::vector<PFile>& rSelectedFiles)
{
	return m_rEngine.AssessSupervision(rSelectedFiles);
}

bool AiTrainingModel::IsFileEligibleForTraining(
	PFile                                     pFile,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut)
{
	return m_rEngine.IsFileEligibleForTraining(
		pFile, rCoverage, rPendingNewTags, pStatusNoteOut);
}

EAiPendingFileTrainStatus AiTrainingModel::ComputeFileTrainStatus(
	PFile                                     pFile,
	bool                                      bSelected,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut)
{
	return m_rEngine.ComputeFileTrainStatus(
		pFile, bSelected, rCoverage, rPendingNewTags, pStatusNoteOut);
}

void AiTrainingModel::UpdateFileTrainEntries(
	std::vector<CAiPendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&              rSelectedPaths,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags)
{
	m_rEngine.UpdateFileTrainEntries(
		rEntries, rSelectedPaths, rCoverage, rPendingNewTags);
}

std::vector<std::string> AiTrainingModel::CollectNewTagsOnFiles(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags)
{
	return m_rEngine.CollectNewTagsOnFiles(rSelectedFiles, rPendingNewTags);
}

void AiTrainingModel::BuildTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	CAiTrainOutcome&                rOut)
{
	m_rEngine.BuildTrainOutcome(rSelectedFiles, rPendingNewTags, rOut);
}

CAiTrainParams AiTrainingModel::ComputeRecommendedTrainParams(
	const CAiTrainPreview& rPreview)
{
	return m_rEngine.ComputeRecommendedTrainParams(rPreview);
}

CAiTrainParams AiTrainingModel::ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags)
{
	return m_rEngine.ComputeRecommendedTrainParams(nPendingFiles, nPendingTags);
}

void AiTrainingModel::DeleteFeedbackForPath(const std::string& sFilePath)
{
	m_rFeedback.DeleteFeedbackForPath(sFilePath);
}

void AiTrainingModel::ClearAllFeedback()
{
	m_rFeedback.ClearAll();
}

std::string AiTrainingModel::ModelFingerprint() const
{
	return m_rConfig.ModelFingerprint();
}
