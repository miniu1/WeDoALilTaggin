#ifndef DEEPDANBOORU_H
#define DEEPDANBOORU_H

#include <set>
#include <string>
#include <vector>

class wxArrayString;

#include "Ai/AiTrainingTypes.h"
#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "Tag.h"
#include "DeepDanbooruConfig.h"
#include "TagFeedbackStore.h"

/* Compatibility aliases — prefer CAi* / CTagSuggestion names in new code. */
using PendingTagCoverage            = CAiPendingTagCoverage;
using DeepDanbooruTrainTagOutcomeRow = CAiTrainTagOutcomeRow;
using DeepDanbooruTrainOutcome      = CAiTrainOutcome;
using PendingFileTrainStatus        = EAiPendingFileTrainStatus;
using PendingFileTrainEntry         = CAiPendingFileTrainEntry;
using DeepDanbooruTrainMode         = EAiTrainMode;
using DeepDanbooruTrainReadinessLevel = EAiTrainReadinessLevel;
using DeepDanbooruTrainReadiness    = CAiTrainReadiness;
using DeepDanbooruTrainSupervision  = CAiTrainSupervision;
using DeepDanbooruTrainPreview      = CAiTrainPreview;
using DanbooruFeedbackRow           = CAiFeedbackRow;
using DanbooruFeedbackSummary       = CAiFeedbackSummary;

/* Legacy suggestion type kept for gradual migration (sSource string). */
struct DeepDanbooruTagSuggestion
{
	std::string sTag;
	float       fScore;
	std::string sSource; /* "danbooru" or "clip" */
};

struct InterrogateImageResult
{
	std::vector<DeepDanbooruTagSuggestion> suggestions;
	std::vector<DeepDanbooruTagSuggestion> clipBelowThreshold;
};

/* Training readiness thresholds (see docs/training-flow.md). */
constexpr int DD_MIN_PENDING_FILES_FINETUNE       = 5;
constexpr int DD_RECOMMENDED_PENDING_FILES        = 10;
constexpr int DD_MIN_FILES_PER_NEW_TAG            = 5;
constexpr int DD_RECOMMENDED_FILES_PER_NEW_TAG    = 10;
constexpr int DD_MIN_TRAINING_DB_IMAGES           = 20;
constexpr int DD_RECOMMENDED_TRAINING_DB_IMAGES   = 100;
constexpr int DD_HEAD_ONLY_BATCH_MAX              = 150;
constexpr int DD_PARTIAL_BATCH_MIN                = 150;
constexpr int DD_FULL_BATCH_MIN                   = 500;
constexpr int DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG  = 10;
constexpr int DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG = 20;
constexpr int DD_FULL_MIN_POSITIVES_PER_TAG       = 50;
constexpr int DD_FINETUNE_MIN_POSITIVES_PER_TAG   = 3;
constexpr int DD_FINETUNE_GOOD_POSITIVES_PER_TAG  = 5;
constexpr int DD_FINETUNE_FULL_MIN_POSITIVES_PER_TAG = 25;

DeepDanbooruTrainPreview BuildDeepDanbooruTrainPreview();

void BuildPendingTagCoverage(
	const std::vector<PFile>&              rPendingFiles,
	const std::vector<std::string>&        rPendingNewTags,
	std::vector<PendingTagCoverage>&       rOutCoverage);

DeepDanbooruTrainReadiness AssessDeepDanbooruTrainReadiness(
	const DeepDanbooruTrainPreview&     rPreview,
	const std::vector<PFile>&           rSelectedFiles,
	bool                                bUserWantsFullFinetune = false);

DeepDanbooruTrainSupervision AssessDeepDanbooruTrainSupervision(
	const std::vector<PFile>& rSelectedFiles);

bool IsPendingFileEligibleForTraining(
	PFile                                    pFile,
	const std::vector<PendingTagCoverage>& rCoverage,
	const std::vector<std::string>&          rPendingNewTags,
	std::string*                             pStatusNoteOut = NULL);

PendingFileTrainStatus ComputePendingFileTrainStatus(
	PFile                                      pFile,
	bool                                       bSelected,
	const std::vector<PendingTagCoverage>&   rCoverage,
	const std::vector<std::string>&          rPendingNewTags,
	std::string*                               pStatusNoteOut = NULL);

void UpdatePendingFileTrainEntries(
	std::vector<PendingFileTrainEntry>&      rEntries,
	const std::set<std::string>&             rSelectedPaths,
	const std::vector<PendingTagCoverage>&   rCoverage,
	const std::vector<std::string>&          rPendingNewTags);

std::vector<std::string> CollectNewTagsOnFiles(
	const std::vector<PFile>&           rSelectedFiles,
	const std::vector<std::string>&     rPendingNewTags);

void BuildDeepDanbooruTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	DeepDanbooruTrainOutcome&         rOut);

DeepDanbooruTrainParams ComputeRecommendedTrainParams(
	const DeepDanbooruTrainPreview& rPreview);

DeepDanbooruTrainParams ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags);

class CDeepDanbooruManager
{
public:
	static CDeepDanbooruManager& instance();

	CDeepDanbooruManager(const CDeepDanbooruManager&)            = delete;
	CDeepDanbooruManager& operator=(const CDeepDanbooruManager&) = delete;

	void MarkFileDirty(PFile pFile);
	void AddNewFile(PFile pFile);
	void AddNewTag(PTag pTag);

	void RemoveNewFile(PFile pFile);
	void RemoveNewTagIfUnused(PTag pTag);
	void RefreshPending(void);
	void ClearPendingQueue(void);

	void RestorePendingQueue(
		const std::vector<std::string>& filePaths,
		const std::vector<std::string>& tagNames);

	void LoadPendingFromDisk(void);

	std::vector<PFile>* GetNewFiles(void);
	std::vector<PTag>*  GetNewTags(void);

	int PendingFileCount(void) const;
	int PendingTagCount(void)  const;

	bool DoesTagExist(PTag pTag) const;

	bool SyncAndTrain(const DeepDanbooruTrainParams& params);

private:
	CDeepDanbooruManager() = default;

	bool ContainsFile(PFile pFile) const;
	bool ContainsTag(PTag pTag)  const;

	void SavePendingToDisk(void) const;
	void MergeLegacySidecarFiles(void);
	void PruneStalePendingFiles(void);
	void PruneUnusedNewTags(void);
	void RemoveNewTag(PTag pTag);

	std::vector<PFile> m_NewFiles;
	std::vector<PTag>  m_NewTags;
	bool               m_bLoadingPending = false;
};

bool DeepDanbooruDoesTagExist(Tag* pTag);
void DeepDanbooruBackupTagsFileIfNeeded(void);
void DeepDanbooruAddTagtoTagsTextFile(PTag pTag);
void DeepDanbooruAddTagToTagsTextFileIfNotExist(PTag pTag);
void DeepDanbooruAddFileToDatabase(PFile pFile);

bool DeepDanbooruExpandModel(void);
bool DeepDanbooruTrain(const DeepDanbooruTrainParams& params);

std::vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateDanbooru(PFile pFile);
std::vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateImage(PFile pFile);
wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file);

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile);

bool DeepDanbooruApplyTrainSnapshot(const CAiTrainSnapshot& snapshot);

#endif
