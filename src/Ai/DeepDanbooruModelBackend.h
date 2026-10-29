#ifndef DEEP_DANBOORU_MODEL_BACKEND_H
#define DEEP_DANBOORU_MODEL_BACKEND_H

#include "Ai/IAiModelBackend.h"

/* Thin adapter: Primary model plugin over CDeepDanbooruManager / DD APIs. */
class CDeepDanbooruModelBackend
	: public IAiModelBackend
	, public IAiModelInterrogationBackend
	, public IAiModelTrainingBackend
	, public IAiModelVocabularyBackend
{
public:
	std::string    Id() const override;
	EAiBackendRole Role() const override;
	bool           SupportsMediaKind(EMediaKind eKind) const override;

	static bool SupportsMediaKindStatic(EMediaKind eKind);

	IAiModelInterrogationBackend*       Interrogation() override;
	const IAiModelInterrogationBackend* Interrogation() const override;
	IAiModelTrainingBackend*            Training() override;
	const IAiModelTrainingBackend*      Training() const override;
	IAiModelVocabularyBackend*          Vocabulary() override;
	const IAiModelVocabularyBackend*    Vocabulary() const override;

	/* IAiModelInterrogationBackend */
	CInterrogateImageResult Interrogate(File* pFile) override;
	CLocalizeTagsResult LocalizeTags(
		File*                           pFile,
		const std::vector<std::string>& rTagNames) override;
	bool OwnsTag(const std::string& sTag) const override;

	/* IAiModelVocabularyBackend */
	const std::vector<std::string>& VocabularyTags() const override;
	std::string VocabularyCacheKey() const override;
	void InvalidateVocabularyCache() override;

	/* IAiModelTrainingBackend */
	CAiTrainPreview BuildCatalogTrainPreview() const override;
	CAiSecondaryTrainPreview BuildFeedbackTrainPreview() const override;
	bool Train(CAiTrainParams& rParams, std::string* psError) override;
	bool ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) override;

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

	void BuildPendingTagCoverage(
		const std::vector<PFile>&           rPendingFiles,
		const std::vector<std::string>&     rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) const override;

	CAiTrainReadiness AssessReadiness(
		const CAiTrainPreview&    rPreview,
		const std::vector<PFile>& rSelectedFiles,
		bool                      bUserWantsFullFinetune) const override;

	CAiTrainSupervision AssessSupervision(
		const std::vector<PFile>& rSelectedFiles) const override;

	bool IsFileEligibleForTraining(
		PFile                                     pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const override;

	EAiPendingFileTrainStatus ComputeFileTrainStatus(
		PFile                                     pFile,
		bool                                      bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const override;

	void UpdateFileTrainEntries(
		std::vector<CAiPendingFileTrainEntry>&    rEntries,
		const std::set<std::string>&              rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags) const override;

	std::vector<std::string> CollectNewTagsOnFiles(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags) const override;

	void BuildTrainOutcome(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags,
		CAiTrainOutcome&                rOut) const override;

	CAiTrainParams ComputeRecommendedTrainParams(
		const CAiTrainPreview& rPreview) const override;

	CAiTrainParams ComputeRecommendedTrainParams(
		int nPendingFiles,
		int nPendingTags) const override;
};

#endif
