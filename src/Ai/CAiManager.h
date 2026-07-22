#ifndef C_AI_MANAGER_H
#define C_AI_MANAGER_H

#include "Ai/IAiInterrogationEngine.h"
#include "Ai/IAiTrainingEngine.h"
#include "Ai/ITagSuggestionAiModel.h"

#include <set>
#include <vector>

class IAiFeedbackStore;
class IAiConfigStore;

/* Central backend AI authority: suggestion-model registry, interrogation
   via CAiInterrogationService (which owns MergeTagSuggestions), and
   training/pending-queue surface (wraps CDeepDanbooruManager today). */
class CAiManager : public IAiInterrogationEngine, public IAiTrainingEngine
{
public:
	static CAiManager& instance();

	CAiManager(const CAiManager&)            = delete;
	CAiManager& operator=(const CAiManager&) = delete;

	void RegisterSuggestionModel(ITagSuggestionAiModel* pModel);
	void EnsureDefaultSuggestionModels();

	/* Test helper: replace registry and suppress default DD/CLIP registration. */
	void SetSuggestionModelsForTest(
		const std::vector<ITagSuggestionAiModel*>& rModels);

	IAiFeedbackStore& Feedback();
	IAiConfigStore&   Config();

	/* IAiInterrogationEngine */
	CInterrogateImageResult Interrogate(PFile pFile) override;
	void InterrogateAsync(PFile pFile, CAiInterrogateCallback fnCallback) override;
	void PromoteAcceptedSecondaryTags(
		const std::vector<CTagSuggestion>& rAccepted) override;

	void OnManualTagAddedToFile(PFile pFile, PTag pTag) override;

	/* IAiTrainingEngine */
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

	CAiTrainPreview          BuildPrimaryTrainPreview() const override;
	CAiSecondaryTrainPreview BuildSecondaryTrainPreview() const override;

	bool SyncAndTrainPrimary(const CAiTrainParams& params) override;
	bool TrainSecondaryFromFeedback(std::string* psError) override;

	bool ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) override;
	void InvalidateVocabularyCache() override;

	void BuildPendingTagCoverage(
		const std::vector<PFile>&        rPendingFiles,
		const std::vector<std::string>&  rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) override;

	CAiTrainReadiness AssessReadiness(
		const CAiTrainPreview&    rPreview,
		const std::vector<PFile>& rSelectedFiles,
		bool                      bUserWantsFullFinetune = false) override;

	CAiTrainSupervision AssessSupervision(
		const std::vector<PFile>& rSelectedFiles) override;

	bool IsFileEligibleForTraining(
		PFile                                  pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&        rPendingNewTags,
		std::string*                           pStatusNoteOut = NULL) override;

	EAiPendingFileTrainStatus ComputeFileTrainStatus(
		PFile                                  pFile,
		bool                                   bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&        rPendingNewTags,
		std::string*                           pStatusNoteOut = NULL) override;

	void UpdateFileTrainEntries(
		std::vector<CAiPendingFileTrainEntry>& rEntries,
		const std::set<std::string>&           rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&        rPendingNewTags) override;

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

private:
	CAiManager();

	std::vector<ITagSuggestionAiModel*> m_suggestionModels;
	bool                                m_bDefaultsRegistered;
};

#endif
