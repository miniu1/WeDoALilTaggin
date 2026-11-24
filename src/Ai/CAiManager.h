#ifndef C_AI_MANAGER_H
#define C_AI_MANAGER_H

#include "Ai/IAiInterrogationEngine.h"
#include "Ai/IAiTrainingEngine.h"
#include "Ai/IAiModelBackend.h"
#include "Ai/HeatmapStore.h"
#include "Ai/SuggestionVocabularyCache.h"

#include <set>
#include <string>
#include <vector>

class IAiFeedbackStore;
class IAiConfigStore;

/* Central backend AI authority: model-backend registry, interrogation merge,
   and training dispatch. Concrete DD/CLIP knowledge lives only in adapters.
   Capability getters on IAiModelBackend are used only inside this manager and
   its private services - never returned to UI / other modules. */
class CAiManager : public IAiInterrogationEngine, public IAiTrainingEngine
{
public:
	static CAiManager& instance();

	CAiManager(const CAiManager&)            = delete;
	CAiManager& operator=(const CAiManager&) = delete;

	void RegisterModelBackend(IAiModelBackend* pBackend);
	void EnsureDefaultModelBackends();

	/* Test helper: replace registry and suppress default DD/CLIP registration. */
	void SetModelBackendsForTest(const std::vector<IAiModelBackend*>& rBackends);

	IAiFeedbackStore& Feedback();
	IAiConfigStore&   Config();

	/* IAiInterrogationEngine */
	bool CanInterrogate(PFile pFile) override;
	CInterrogateImageResult Interrogate(PFile pFile) override;
	void InterrogateAsync(PFile pFile, CAiInterrogateCallback fnCallback) override;
	CLocalizeTagsResult LocalizeTags(
		PFile                           pFile,
		const std::vector<std::string>& rTagNames) override;
	void LocalizeTagsAsync(
		PFile                           pFile,
		const std::vector<std::string>& rTagNames,
		CAiLocalizeTagsCallback         fnCallback) override;

	void StoreHeatmap(
		const std::string&     sFilepath,
		const std::string&     sTagName,
		const CSpatialHeatmap& rHeatmap) override;
	bool RemoveHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) override;
	const CSpatialHeatmap* GetHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) const override;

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
	const std::vector<std::string>& SuggestionVocabularyTags() const override;

	CAiTrainPreview BuildTrainPreview(EAiBackendRole eRole) const override;
	CAiSecondaryTrainPreview BuildFeedbackTrainPreview(
		EAiBackendRole eRole) const override;
	bool Train(
		EAiBackendRole  eRole,
		CAiTrainParams& rParams,
		std::string*    psError) override;

	CAiTrainPreview BuildPrimaryTrainPreview() const override;
	CAiSecondaryTrainPreview BuildSecondaryTrainPreview() const override;

	bool ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) override;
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

private:
	CAiManager();

	void ClearSuggestionVocabularyCaches() const;

	IAiModelBackend* FindBackendByRole(EAiBackendRole eRole) const;
	IAiModelTrainingBackend* TrainingBackend(EAiBackendRole eRole) const;
	IAiModelTrainingBackend* PrimaryTrainingBackend() const;

	/* Media-capability gates (AiMediaSupport) for role-routed calls. */
	bool RoleSupportsFile(EAiBackendRole eRole, PFile pFile) const;
	bool PrimaryBackendSupports(PFile pFile) const;

	std::vector<IAiModelBackend*> m_modelBackends;
	bool                          m_bDefaultsRegistered;

	mutable CSuggestionVocabularyCache m_suggestionVocabularyCache;
	mutable CHeatmapStore              m_heatmapStore;
};

#endif
