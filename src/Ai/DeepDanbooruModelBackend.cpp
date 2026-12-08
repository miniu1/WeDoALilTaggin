#include "Ai/DeepDanbooruModelBackend.h"

#include "Ai/AiTypeAdapters.h"
#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"
#include "Models/DeepDanbooruModel.h"

std::string CDeepDanbooruModelBackend::Id() const
{
	return "deepdanbooru";
}

EAiBackendRole CDeepDanbooruModelBackend::Role() const
{
	EAiBackendRole eRole = EAiBackendRole::Inactive;
	if (PrimaryImageBackend::DeepDanbooru
		== DeepDanbooruConfig::instance().PrimaryImageBackendMode())
	{
		eRole = EAiBackendRole::Primary;
	}
	return eRole;
}

bool CDeepDanbooruModelBackend::SupportsMediaKind(EMediaKind eKind) const
{
	return SupportsMediaKindStatic(eKind);
}

bool CDeepDanbooruModelBackend::SupportsMediaKindStatic(EMediaKind eKind)
{
	return EMediaKind::Image == eKind;
}

IAiModelInterrogationBackend* CDeepDanbooruModelBackend::Interrogation()
{
	return this;
}

const IAiModelInterrogationBackend* CDeepDanbooruModelBackend::Interrogation() const
{
	return this;
}

IAiModelTrainingBackend* CDeepDanbooruModelBackend::Training()
{
	return this;
}

const IAiModelTrainingBackend* CDeepDanbooruModelBackend::Training() const
{
	return this;
}

IAiModelVocabularyBackend* CDeepDanbooruModelBackend::Vocabulary()
{
	IAiModelVocabularyBackend* pVocab = NULL;
	if (EAiBackendRole::Primary == Role())
	{
		pVocab = this;
	}
	return pVocab;
}

const IAiModelVocabularyBackend* CDeepDanbooruModelBackend::Vocabulary() const
{
	const IAiModelVocabularyBackend* pVocab = NULL;
	if (EAiBackendRole::Primary == Role())
	{
		pVocab = this;
	}
	return pVocab;
}

CInterrogateImageResult CDeepDanbooruModelBackend::Interrogate(File* pFile)
{
	/* Return all DD scores; hybrid merge filters via OwnsTag. Primary-only
	   mode preserves legacy behavior of including expanded-vocab hits. */
	CInterrogateImageResult result;
	result.suggestions =
		AiTypeAdapters::ToNeutral(DeepDanbooruInterrogateDanbooru(pFile));
	result.fDebugThreshold = 0.0f;
	return result;
}

CLocalizeTagsResult CDeepDanbooruModelBackend::LocalizeTags(
	File*                           pFile,
	const std::vector<std::string>& rTagNames)
{
	return DeepDanbooruLocalizeTags(pFile, rTagNames);
}

bool CDeepDanbooruModelBackend::OwnsTag(const std::string& sTag) const
{
	return !DeepDanbooruConfig::instance().IsExpandedTag(sTag);
}

const std::vector<std::string>& CDeepDanbooruModelBackend::VocabularyTags() const
{
	return CDeepDanbooruModel::instance().VocabularyTags();
}

std::string CDeepDanbooruModelBackend::VocabularyCacheKey() const
{
	return CDeepDanbooruModel::instance().VocabularyCacheKey();
}

void CDeepDanbooruModelBackend::InvalidateVocabularyCache()
{
	CDeepDanbooruModel::instance().Invalidate();
}

CAiTrainPreview CDeepDanbooruModelBackend::BuildCatalogTrainPreview() const
{
	return BuildDeepDanbooruTrainPreview();
}

CAiSecondaryTrainPreview CDeepDanbooruModelBackend::BuildFeedbackTrainPreview() const
{
	CAiSecondaryTrainPreview preview;
	preview.bBlocked = true;
	return preview;
}

bool CDeepDanbooruModelBackend::Train(CAiTrainParams& rParams, std::string* psError)
{
	const bool bOk = CDeepDanbooruManager::instance().SyncAndTrain(rParams);
	if (!bOk && NULL != psError && psError->empty())
	{
		*psError = "DeepDanbooru training could not be started.";
	}
	return bOk;
}

bool CDeepDanbooruModelBackend::ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot)
{
	return DeepDanbooruApplyTrainSnapshot(snapshot);
}

void CDeepDanbooruModelBackend::MarkFileDirty(PFile pFile)
{
	CDeepDanbooruManager::instance().MarkFileDirty(pFile);
}

void CDeepDanbooruModelBackend::AddNewFile(PFile pFile)
{
	CDeepDanbooruManager::instance().AddNewFile(pFile);
}

void CDeepDanbooruModelBackend::AddNewTag(PTag pTag)
{
	CDeepDanbooruManager::instance().AddNewTag(pTag);
}

void CDeepDanbooruModelBackend::RemoveNewFile(PFile pFile)
{
	CDeepDanbooruManager::instance().RemoveNewFile(pFile);
}

void CDeepDanbooruModelBackend::RemoveNewTagIfUnused(PTag pTag)
{
	CDeepDanbooruManager::instance().RemoveNewTagIfUnused(pTag);
}

void CDeepDanbooruModelBackend::RefreshPending()
{
	CDeepDanbooruManager::instance().RefreshPending();
}

void CDeepDanbooruModelBackend::ClearPendingQueue()
{
	CDeepDanbooruManager::instance().ClearPendingQueue();
}

void CDeepDanbooruModelBackend::RestorePendingQueue(
	const std::vector<std::string>& filePaths,
	const std::vector<std::string>& tagNames)
{
	CDeepDanbooruManager::instance().RestorePendingQueue(filePaths, tagNames);
}

void CDeepDanbooruModelBackend::LoadPendingFromDisk()
{
	CDeepDanbooruManager::instance().LoadPendingFromDisk();
}

int CDeepDanbooruModelBackend::PendingFileCount() const
{
	return CDeepDanbooruManager::instance().PendingFileCount();
}

int CDeepDanbooruModelBackend::PendingTagCount() const
{
	return CDeepDanbooruManager::instance().PendingTagCount();
}

const std::vector<PFile>& CDeepDanbooruModelBackend::GetPendingFiles() const
{
	return *CDeepDanbooruManager::instance().GetNewFiles();
}

const std::vector<PTag>& CDeepDanbooruModelBackend::GetPendingTags() const
{
	return *CDeepDanbooruManager::instance().GetNewTags();
}

bool CDeepDanbooruModelBackend::DoesTagExistInVocabulary(PTag pTag) const
{
	return CDeepDanbooruManager::instance().DoesTagExist(pTag);
}

void CDeepDanbooruModelBackend::BuildPendingTagCoverage(
	const std::vector<PFile>&           rPendingFiles,
	const std::vector<std::string>&     rPendingNewTags,
	std::vector<CAiPendingTagCoverage>& rOutCoverage) const
{
	::BuildPendingTagCoverage(rPendingFiles, rPendingNewTags, rOutCoverage);
}

CAiTrainReadiness CDeepDanbooruModelBackend::AssessReadiness(
	const CAiTrainPreview&    rPreview,
	const std::vector<PFile>& rSelectedFiles,
	bool                      bUserWantsFullFinetune) const
{
	return AssessDeepDanbooruTrainReadiness(
		rPreview, rSelectedFiles, bUserWantsFullFinetune);
}

CAiTrainSupervision CDeepDanbooruModelBackend::AssessSupervision(
	const std::vector<PFile>& rSelectedFiles) const
{
	return AssessDeepDanbooruTrainSupervision(rSelectedFiles);
}

bool CDeepDanbooruModelBackend::IsFileEligibleForTraining(
	PFile                                     pFile,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut) const
{
	return IsPendingFileEligibleForTraining(
		pFile, rCoverage, rPendingNewTags, pStatusNoteOut);
}

EAiPendingFileTrainStatus CDeepDanbooruModelBackend::ComputeFileTrainStatus(
	PFile                                     pFile,
	bool                                      bSelected,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut) const
{
	return ComputePendingFileTrainStatus(
		pFile, bSelected, rCoverage, rPendingNewTags, pStatusNoteOut);
}

void CDeepDanbooruModelBackend::UpdateFileTrainEntries(
	std::vector<CAiPendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&              rSelectedPaths,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags) const
{
	UpdatePendingFileTrainEntries(
		rEntries, rSelectedPaths, rCoverage, rPendingNewTags);
}

std::vector<std::string> CDeepDanbooruModelBackend::CollectNewTagsOnFiles(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags) const
{
	return ::CollectNewTagsOnFiles(rSelectedFiles, rPendingNewTags);
}

void CDeepDanbooruModelBackend::BuildTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	CAiTrainOutcome&                rOut) const
{
	BuildDeepDanbooruTrainOutcome(rSelectedFiles, rPendingNewTags, rOut);
}

CAiTrainParams CDeepDanbooruModelBackend::ComputeRecommendedTrainParams(
	const CAiTrainPreview& rPreview) const
{
	return ::ComputeRecommendedTrainParams(rPreview);
}

CAiTrainParams CDeepDanbooruModelBackend::ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags) const
{
	return ::ComputeRecommendedTrainParams(nPendingFiles, nPendingTags);
}
