#ifndef DEEPDANBOORU_H
#define DEEPDANBOORU_H

#include <map>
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

#include <wx/datetime.h>

/* Compatibility aliases - prefer CAi* / CTagSuggestion names in new code. */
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
	std::string     sTag;
	float           fScore;
	std::string     sSource; /* "danbooru" or "clip" */
	CSpatialHeatmap Heatmap;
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

	/* ---- Vocabulary / model metadata (owns tags.txt cache) -------------- */
	void EnsureVocabularyFresh() const;
	void ReloadVocabulary() const;
	void InvalidateVocabularyCache();

	int  TagCount() const;
	const std::string& TagAt(int nIndex) const;
	bool ContainsTag(const std::string& sTag) const;
	bool IsExpandedTag(const std::string& sTag) const;
	bool HasModelBackup() const;

	/* File order (model head index). */
	const std::vector<std::string>& Tags() const;
	const std::set<std::string>&    TagSet() const;
	const std::set<std::string>&    BaselineTags() const;

	/* Sorted ASCII case-insensitive view for autocomplete. */
	const std::vector<std::string>& VocabularyTags() const;

	std::vector<std::string> ExpandedTags() const;
	std::vector<std::string> CatalogDiff(const std::set<std::string>& catalogTagNames) const;

	std::string TagsFilePath() const;
	bool        TagsFileExists() const;
	std::string ModelPath() const;
	bool        ModelFileExists() const;
	std::string ModelFingerprint() const;
	std::string VocabularyCacheKey() const;

	bool SyncAndTrain(const DeepDanbooruTrainParams& params);

private:
	CDeepDanbooruManager();

	bool ContainsFile(PFile pFile) const;
	bool ContainsTag(PTag pTag)  const;

	void SavePendingToDisk(void) const;
	void MergeLegacySidecarFiles(void);
	void PruneStalePendingFiles(void);
	void PruneUnusedNewTags(void);
	void RemoveNewTag(PTag pTag);

	bool NeedsVocabularyReload() const;
	void LoadVocabularyFromDisk() const;
	void EnsureSortedVocabulary() const;

	static std::string TrimTagLine(std::string sLine);
	static wxDateTime  FileModTime(const std::string& sPath);

	std::vector<PFile> m_NewFiles;
	std::vector<PTag>  m_NewTags;
	bool               m_bLoadingPending;

	mutable bool         m_bVocabularyLoaded;
	mutable bool         m_bVocabularyInvalidated;
	mutable unsigned int m_unVocabularyGeneration;
	mutable std::string  m_sCachedRoot;
	mutable std::string  m_sCachedProject;

	mutable std::string m_sTagsPath;
	mutable std::string m_sBackupPath;
	mutable std::string m_sModelPath;
	mutable wxDateTime  m_tagsMtime;
	mutable wxDateTime  m_backupMtime;
	mutable wxDateTime  m_modelMtime;

	mutable bool m_bTagsFileExists;
	mutable bool m_bBackupFileExists;
	mutable bool m_bModelFileExists;

	mutable std::vector<std::string>   m_tags;
	mutable std::set<std::string>      m_tagSet;
	mutable std::set<std::string>      m_baselineTags;
	mutable std::map<std::string, int> m_tagToIndex;

	mutable bool                     m_bSortedVocabularyDirty;
	mutable std::vector<std::string> m_sortedVocabularyTags;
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

CLocalizeTagsResult DeepDanbooruLocalizeTags(
	PFile                           pFile,
	const std::vector<std::string>& rTagNames);

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile);

bool DeepDanbooruApplyTrainSnapshot(const CAiTrainSnapshot& snapshot);

#endif
