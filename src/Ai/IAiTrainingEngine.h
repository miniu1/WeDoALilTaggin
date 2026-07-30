#ifndef I_AI_TRAINING_ENGINE_H
#define I_AI_TRAINING_ENGINE_H

#include "Ai/AiTrainingTypes.h"
#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "Tag.h"

#include <set>
#include <string>
#include <vector>

/* Public facade contract for training. Implemented by CAiManager.
   Prefer role-parameterized train/preview APIs; Primary/Secondary wrappers
   remain for existing UI mediators. */
class IAiTrainingEngine
{
public:
	virtual ~IAiTrainingEngine() {}

	virtual void MarkFileDirty(PFile pFile) = 0;
	virtual void AddNewFile(PFile pFile) = 0;
	virtual void AddNewTag(PTag pTag) = 0;
	virtual void RemoveNewFile(PFile pFile) = 0;
	virtual void RemoveNewTagIfUnused(PTag pTag) = 0;
	virtual void RefreshPending() = 0;
	virtual void ClearPendingQueue() = 0;
	virtual void RestorePendingQueue(
		const std::vector<std::string>& filePaths,
		const std::vector<std::string>& tagNames) = 0;
	virtual void LoadPendingFromDisk() = 0;

	virtual int PendingFileCount() const = 0;
	virtual int PendingTagCount() const = 0;

	virtual const std::vector<PFile>& GetPendingFiles() const = 0;
	virtual const std::vector<PTag>&  GetPendingTags() const = 0;

	virtual bool DoesTagExistInVocabulary(PTag pTag) const = 0;

	/* Union of suggestion-backend vocabulary tag names (sorted). */
	virtual const std::vector<std::string>& SuggestionVocabularyTags() const = 0;

	/* Role-parameterized preview / train. */
	virtual CAiTrainPreview BuildTrainPreview(EAiBackendRole eRole) const = 0;
	virtual CAiSecondaryTrainPreview BuildFeedbackTrainPreview(
		EAiBackendRole eRole) const = 0;
	virtual bool Train(
		EAiBackendRole  eRole,
		CAiTrainParams& rParams,
		std::string*    psError) = 0;

	/* Preview wrappers used by existing UI mediators. */
	virtual CAiTrainPreview BuildPrimaryTrainPreview() const = 0;
	virtual CAiSecondaryTrainPreview BuildSecondaryTrainPreview() const = 0;

	virtual bool ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) = 0;
	virtual void InvalidateVocabularyCache(
		EAiVocabularyInvalidateTarget eTarget = EAiVocabularyInvalidateTarget::All) = 0;

	virtual void BuildPendingTagCoverage(
		const std::vector<PFile>&           rPendingFiles,
		const std::vector<std::string>&     rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) = 0;

	virtual CAiTrainReadiness AssessReadiness(
		const CAiTrainPreview&    rPreview,
		const std::vector<PFile>& rSelectedFiles,
		bool                      bUserWantsFullFinetune = false) = 0;

	virtual CAiTrainSupervision AssessSupervision(
		const std::vector<PFile>& rSelectedFiles) = 0;

	virtual bool IsFileEligibleForTraining(
		PFile                                     pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut = NULL) = 0;

	virtual EAiPendingFileTrainStatus ComputeFileTrainStatus(
		PFile                                     pFile,
		bool                                      bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut = NULL) = 0;

	virtual void UpdateFileTrainEntries(
		std::vector<CAiPendingFileTrainEntry>&    rEntries,
		const std::set<std::string>&              rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags) = 0;

	virtual std::vector<std::string> CollectNewTagsOnFiles(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags) = 0;

	virtual void BuildTrainOutcome(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags,
		CAiTrainOutcome&                rOut) = 0;

	virtual CAiTrainParams ComputeRecommendedTrainParams(
		const CAiTrainPreview& rPreview) = 0;

	virtual CAiTrainParams ComputeRecommendedTrainParams(
		int nPendingFiles,
		int nPendingTags) = 0;
};

#endif
