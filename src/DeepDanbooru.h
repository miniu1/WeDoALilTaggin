#ifndef DEEPDANBOORU_H
#define DEEPDANBOORU_H

#include <functional>
#include <set>
#include <string>
#include <vector>

class wxArrayString;

#include "File.h"
#include "Tag.h"
#include "DeepDanbooruConfig.h"
#include "TagFeedbackStore.h"

/* One row per tag on pending files: how many pending images include that tag. */
struct PendingTagCoverage
{
	std::string sTag;
	int         nPositivePendingFiles;
	bool        bIsNewTag;
};

struct DeepDanbooruTrainTagOutcomeRow
{
	std::string sTag;
	int         nSelectedImages;
};

struct DeepDanbooruTrainOutcome
{
	std::vector<DeepDanbooruTrainTagOutcomeRow> newTags;
	std::vector<DeepDanbooruTrainTagOutcomeRow> fineTunedTags;
	bool bWillAppendTagsTxt;
};

enum class PendingFileTrainStatus
{
	Ready,
	BlockedNewTagCoverage,
	NoTrainingData,
	NotSelected
};

struct PendingFileTrainEntry
{
	PFile                   file;
	std::string             sFilePath;
	std::string             sDisplayLine;
	PendingFileTrainStatus  status;
	std::string             sStatusNote;
};

enum class DeepDanbooruTrainMode
{
	HeadOnly,
	FullFinetune,
	PartialIdealButUnavailable
};

enum class DeepDanbooruTrainReadinessLevel
{
	Blocked,
	Insufficient,
	Marginal,
	Good
};

struct DeepDanbooruTrainReadiness
{
	DeepDanbooruTrainReadinessLevel level;
	DeepDanbooruTrainMode           recommendedMode;
	bool                            bPartialModeUnavailable;
	int                             nPendingFiles;
	int                             nPendingTags;
	int                             nTrainingDbImages;
	int                             nWorstTagPositives;
	std::string                     sWorstTagName;
	int                             nPendingExistingTags;
	int                             nWorstExistingTagPositives;
	std::string                     sWorstExistingTagName;
	bool                            bModelExists;
	std::string                     sModelType;
};

struct DeepDanbooruTrainSupervision
{
	bool bWeakModelOnlyLabels;
};

/* Training readiness thresholds (see docs/training-flow.md). */
constexpr int DD_MIN_PENDING_FILES_FINETUNE       = 5;
constexpr int DD_RECOMMENDED_PENDING_FILES        = 10;
constexpr int DD_MIN_FILES_PER_NEW_TAG            = 5;
constexpr int DD_RECOMMENDED_FILES_PER_NEW_TAG    = 10;
constexpr int DD_MIN_TRAINING_DB_IMAGES           = 20;
constexpr int DD_HEAD_ONLY_BATCH_MAX              = 150;
constexpr int DD_PARTIAL_BATCH_MIN                = 150;
constexpr int DD_FULL_BATCH_MIN                   = 500;
constexpr int DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG  = 10;
constexpr int DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG = 20;
constexpr int DD_FULL_MIN_POSITIVES_PER_TAG       = 50;
constexpr int DD_FINETUNE_MIN_POSITIVES_PER_TAG   = 3;
constexpr int DD_FINETUNE_GOOD_POSITIVES_PER_TAG  = 5;
constexpr int DD_FINETUNE_FULL_MIN_POSITIVES_PER_TAG = 25;

struct DeepDanbooruTagSuggestion
{
	std::string sTag;
	float       fScore;
	std::string sSource; /* "danbooru" or "clip" */
};

/* Merged interrogation output (suggestions dialog + optional CLIP debug). */
struct InterrogateImageResult
{
	std::vector<DeepDanbooruTagSuggestion> suggestions;
	std::vector<DeepDanbooruTagSuggestion> clipBelowThreshold;
};

/* Snapshot of config paths and queued training data for the review dialog. */
struct DeepDanbooruTrainPreview
{
	std::string              sProjectPath;
	std::string              sModelPath;
	bool                     bModelExists;
	std::string              sDatabasePath;
	std::string              sImagesDir;
	std::string              sPythonPath;
	std::vector<std::string> pendingFileLines;
	std::vector<PendingFileTrainEntry> pendingFiles;
	std::vector<std::string> pendingTagNames;
	DanbooruFeedbackSummary  ddFeedback;
	std::vector<std::string> ddFeedbackFileLines;
	std::vector<PendingTagCoverage> pendingTagCoverage;
	DeepDanbooruTrainReadiness      readiness;
	DeepDanbooruTrainParams         recommended;
};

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

	/* Removes a file from the pending training queue (call before deleting the file). */
	void RemoveNewFile(PFile pFile);

	/* Drops a pending new tag when it is no longer assigned to any file. */
	void RemoveNewTagIfUnused(PTag pTag);

	/* Reconciles pending files/tags with the current catalog state. */
	void RefreshPending(void);

	/* Clears the pending training queue and persists the empty state. */
	void ClearPendingQueue(void);

	/* Restores the pending queue from stored paths/names (undo/redo). */
	void RestorePendingQueue(
		const std::vector<std::string>& filePaths,
		const std::vector<std::string>& tagNames);

	/* Restores queued files/tags from settings.ini (call after TagManager load). */
	void LoadPendingFromDisk(void);

	std::vector<PFile>* GetNewFiles(void);
	std::vector<PTag>*  GetNewTags(void);

	int PendingFileCount(void) const;
	int PendingTagCount(void)  const;

	bool DoesTagExist(PTag pTag) const;

	/* Sync queued files/tags, expand model if needed, then train. */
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

/* ResNet evaluate only (no hybrid routing). */
std::vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateDanbooru(PFile pFile);

/* Hybrid router: Danbooru base tags + CLIP custom/expanded tags. */
std::vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateImage(PFile pFile);

/* Legacy wrapper returning tag names only. */
wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file);

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile);

struct DeepDanbooruTrainSnapshot;
bool DeepDanbooruApplyTrainSnapshot(const DeepDanbooruTrainSnapshot& snapshot);

using DeepDanbooruInterrogateCallback =
	std::function<void(const InterrogateImageResult&)>;

/* Runs interrogation on a worker thread; callback is invoked on the GUI thread. */
void DeepDanbooruInterrogateImageAsync(
	PFile pFile,
	DeepDanbooruInterrogateCallback fnCallback);

#endif
