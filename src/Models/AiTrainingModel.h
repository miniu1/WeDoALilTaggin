#ifndef AI_TRAINING_MODEL_H
#define AI_TRAINING_MODEL_H

#include "IAiTrainingModel.h"

class IAiConfigStore;
class IAiFeedbackStore;
class IAiTrainingEngine;

class AiTrainingModel : public IAiTrainingModel
{
public:
	AiTrainingModel(
		IAiTrainingEngine& rEngine,
		IAiFeedbackStore&  rFeedback,
		IAiConfigStore&    rConfig);

	void MarkFileDirty(PFile pFile) override;
	void AddNewFile(PFile pFile) override;
	void AddNewTag(PTag pTag) override;
	void RemoveNewFile(PFile pFile) override;
	void RemoveNewTagIfUnused(PTag pTag) override;
	void RefreshPending() override;
	void ClearPendingQueue() override;
	void RestorePendingQueue(
		const std::vector<std::string>& filePaths,
		const std::vector<std::string>& tagNames) override;
	void LoadPendingFromDisk() override;

	int PendingFileCount() const override;
	int PendingTagCount() const override;

	const std::vector<PFile>& GetPendingFiles() const override;
	const std::vector<PTag>&  GetPendingTags() const override;

	bool DoesTagExistInVocabulary(PTag pTag) const override;

	CAiTrainPreview          BuildTrainPreview() const override;
	CAiSecondaryTrainPreview BuildSecondaryTrainPreview() const override;

	bool Train(
		EAiBackendRole  eRole,
		CAiTrainParams& rParams,
		std::string*    psError) override;

	void InvalidateVocabularyCache(
		EAiVocabularyInvalidateTarget eTarget = EAiVocabularyInvalidateTarget::All) override;

	void BuildPendingTagCoverage(
		const std::vector<PFile>&           rPendingFiles,
		const std::vector<std::string>&     rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) override;

	CAiTrainReadiness AssessReadiness(
		const CAiTrainPreview&    rPreview,
		const std::vector<PFile>& rSelectedFiles,
		bool                      bUserWantsFullFinetune = false) override;

	CAiTrainSupervision AssessSupervision(
		const std::vector<PFile>& rSelectedFiles) override;

	bool IsFileEligibleForTraining(
		PFile                                     pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut = NULL) override;

	EAiPendingFileTrainStatus ComputeFileTrainStatus(
		PFile                                     pFile,
		bool                                      bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut = NULL) override;

	void UpdateFileTrainEntries(
		std::vector<CAiPendingFileTrainEntry>&    rEntries,
		const std::set<std::string>&              rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags) override;

	std::vector<std::string> CollectNewTagsOnFiles(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags) override;

	void BuildTrainOutcome(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags,
		CAiTrainOutcome&                rOut) override;

	CAiTrainParams ComputeRecommendedTrainParams(
		const CAiTrainPreview& rPreview) override;

	CAiTrainParams ComputeRecommendedTrainParams(
		int nPendingFiles,
		int nPendingTags) override;

	void DeleteFeedbackForPath(const std::string& sFilePath) override;
	void ClearAllFeedback() override;

	std::string ModelFingerprint() const override;

private:
	IAiTrainingEngine& m_rEngine;
	IAiFeedbackStore&  m_rFeedback;
	IAiConfigStore&    m_rConfig;
};

#endif
