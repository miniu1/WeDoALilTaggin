#ifndef AI_TRAINING_TYPES_H
#define AI_TRAINING_TYPES_H

#include "File.h"
#include "Tag.h"

#include <string>
#include <vector>

/* Provider-neutral training / feedback DTOs (no DeepDanbooru includes). */

struct CAiFeedbackRow
{
	std::string sImagePath;
	std::string sTag;
	float       fScore;
	bool        bAccepted;
	std::string sModelFingerprint;
	std::string sCreatedAt;
};

struct CAiFeedbackSummary
{
	std::vector<CAiFeedbackRow> latestSessionRows;
	int                         nUniqueImages;
	int                         nAcceptedPairs;
	int                         nRejectedPairs;
	int                         nSinceLastTrain;
};

struct TagFeedbackTrainRow
{
	std::string sImagePath;
	std::string sTag;
	float       fScore;
	std::string sSource;
};

struct TagFeedbackTrainCollection
{
	std::vector<TagFeedbackTrainRow> acceptedSamples;
	int                              nRejectedRows;
	int                              nMissingFileRows;
};

struct FileFeedbackRow
{
	std::string sImagePath;
	std::string sTag;
	std::string sSource;
	bool        bAccepted;
	int         nSessionId;
	int         nRowId;
};

enum class EAiPendingFileTrainStatus
{
	Ready,
	BlockedNewTagCoverage,
	NoTrainingData,
	NotSelected
};

struct CAiPendingFileTrainEntry
{
	PFile                      pFile;
	std::string                sFilePath;
	std::string                sDisplayLine;
	EAiPendingFileTrainStatus  eStatus;
	std::string                sStatusNote;
};

struct CAiPendingTagCoverage
{
	std::string sTag;
	int         nPositivePendingFiles;
	bool        bIsNewTag;
};

enum class EAiTrainMode
{
	HeadOnly,
	FullFinetune,
	PartialIdealButUnavailable
};

enum class EAiTrainReadinessLevel
{
	Blocked,
	Insufficient,
	Marginal,
	Good
};

struct CAiTrainReadiness
{
	EAiTrainReadinessLevel eLevel;
	EAiTrainMode           eRecommendedMode;
	bool                   bPartialModeUnavailable;
	int                    nPendingFiles;
	int                    nPendingTags;
	int                    nTrainingDbImages;
	int                    nWorstTagPositives;
	std::string            sWorstTagName;
	int                    nPendingExistingTags;
	int                    nWorstExistingTagPositives;
	std::string            sWorstExistingTagName;
	bool                   bModelExists;
	std::string            sModelType;
};

struct CAiTrainSupervision
{
	bool bWeakModelOnlyLabels;
};

struct CAiTrainTagOutcomeRow
{
	std::string sTag;
	int         nSelectedImages;
};

struct CAiTrainOutcome
{
	std::vector<CAiTrainTagOutcomeRow> newTags;
	std::vector<CAiTrainTagOutcomeRow> fineTunedTags;
	bool                               bWillAppendTagsTxt;
};

struct CAiTrainParams
{
	int   nEpochCount;
	float fLearningRate;
	bool  bBlocked;
	int   nTrainingDbImages;
	int   nMaxEpochCount;
	bool  bHeadOnly;
	bool  bNewImagesOnly;
	bool  bSkipCheckpoints;
	std::vector<std::string> selectedFilePaths;
};

struct CAiTrainPreview
{
	std::string                         sProjectPath;
	std::string                         sModelPath;
	bool                                bModelExists;
	std::string                         sDatabasePath;
	std::string                         sImagesDir;
	std::string                         sPythonPath;
	std::vector<std::string>            pendingFileLines;
	std::vector<CAiPendingFileTrainEntry> pendingFiles;
	std::vector<std::string>            pendingTagNames;
	CAiFeedbackSummary                  primaryFeedback;
	std::vector<std::string>            primaryFeedbackFileLines;
	std::vector<CAiPendingTagCoverage>  pendingTagCoverage;
	CAiTrainReadiness                   readiness;
	CAiTrainParams                      recommended;
};

struct CAiSecondaryTrainTagSummary
{
	std::string sTag;
	int         nPairCount;
};

struct CAiSecondaryTrainPreview
{
	static const int MIN_PAIRS = 5;

	std::string              sFeedbackDbPath;
	std::string              sTempCsvPath;
	std::string              sOutputPath;
	std::string              sPythonPath;
	std::string              sScriptPath;
	bool                     bScriptExists;
	std::string              sClipModel;
	std::string              sClipPretrained;
	int                      nEpochs;
	float                    fLearningRate;
	std::vector<std::string> pairLines;
	std::vector<CAiSecondaryTrainTagSummary> tagSummaries;
	int                      nUniqueImages;
	int                      nRejectedRows;
	int                      nMissingFileRows;
	bool                     bBlocked;
};

/* Undo/redo payload for a completed primary-model train (paths + pending queue).
   Formerly DeepDanbooruTrainSnapshot — kept backend-agnostic on engine surfaces. */
struct CAiTrainDbRowSnapshot
{
	std::string sMd5;
	bool        bRowExisted;
	std::string sTagString;
	int         nTagCountGeneral;
	std::string sFileExt;
};

struct CAiTrainFileSnapshot
{
	std::string           sCatalogFilePath;
	std::string           sTrainingImagePath;
	bool                  bCopiedTrainingImage;
	CAiTrainDbRowSnapshot dbRow;
};

struct CAiTrainSnapshot
{
	std::string                       sModelBackupPath;
	std::string                       sTagsBackupPath;
	bool                              bHadModelBeforeTrain;
	std::vector<CAiTrainFileSnapshot> files;
	std::vector<std::string>          tagsAddedToTagsTxt;
	std::vector<std::string>          pendingFilePaths;
	std::vector<std::string>          pendingTagNames;
	std::string                       sLastPrimaryTrainAt;
	bool                              bLastTrainHeadOnly;
};

struct CAiTrainHistoryPayload
{
	CAiTrainSnapshot before;
	CAiTrainSnapshot after;
};

#endif
