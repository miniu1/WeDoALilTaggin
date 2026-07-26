#ifndef I_AI_MODEL_TRAINING_BACKEND_H
#define I_AI_MODEL_TRAINING_BACKEND_H

#include "Ai/AiTrainingTypes.h"
#include "File.h"
#include "Tag.h"

#include <set>
#include <string>
#include <vector>

/* Training capability of one concrete AI model.
   Train() is the single execute entry; each adapter decides whether to use
   catalog params (DD) or the feedback store (CLIP). Unsupported pending /
   assessment ops are no-ops / empty / false.
   Consumed only inside CAiManager / its private services. */
class IAiModelTrainingBackend
{
public:
	virtual ~IAiModelTrainingBackend() {}

	/* ---- Preview (shape still model-specific for now) -------------------- */
	virtual CAiTrainPreview BuildCatalogTrainPreview() const = 0;
	virtual CAiSecondaryTrainPreview BuildFeedbackTrainPreview() const = 0;

	/* Single train entry: adapters choose catalog params vs feedback store. */
	virtual bool Train(CAiTrainParams& rParams, std::string* psError) = 0;

	virtual bool ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) = 0;

	/* ---- Pending queue (catalog trainers; no-op elsewhere) --------------- */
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

	/* ---- Catalog train assessment helpers -------------------------------- */
	virtual void BuildPendingTagCoverage(
		const std::vector<PFile>&           rPendingFiles,
		const std::vector<std::string>&     rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) const = 0;

	virtual CAiTrainReadiness AssessReadiness(
		const CAiTrainPreview&    rPreview,
		const std::vector<PFile>& rSelectedFiles,
		bool                      bUserWantsFullFinetune) const = 0;

	virtual CAiTrainSupervision AssessSupervision(
		const std::vector<PFile>& rSelectedFiles) const = 0;

	virtual bool IsFileEligibleForTraining(
		PFile                                     pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const = 0;

	virtual EAiPendingFileTrainStatus ComputeFileTrainStatus(
		PFile                                     pFile,
		bool                                      bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const = 0;

	virtual void UpdateFileTrainEntries(
		std::vector<CAiPendingFileTrainEntry>&    rEntries,
		const std::set<std::string>&              rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags) const = 0;

	virtual std::vector<std::string> CollectNewTagsOnFiles(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags) const = 0;

	virtual void BuildTrainOutcome(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags,
		CAiTrainOutcome&                rOut) const = 0;

	virtual CAiTrainParams ComputeRecommendedTrainParams(
		const CAiTrainPreview& rPreview) const = 0;

	virtual CAiTrainParams ComputeRecommendedTrainParams(
		int nPendingFiles,
		int nPendingTags) const = 0;
};

#endif
