#ifndef AI_TRAINING_SERVICE_H
#define AI_TRAINING_SERVICE_H

#include "Ai/AiTrainingTypes.h"
#include "Ai/IAiModelTrainingBackend.h"
#include "File.h"
#include "Tag.h"

#include <set>
#include <string>
#include <vector>

/* Training helpers delegated from CAiManager. Dispatches through a selected
   IAiModelTrainingBackend - no concrete DD/CLIP includes. Manager-internal. */
class CAiTrainingService
{
public:
	CAiTrainPreview BuildCatalogTrainPreview(
		const IAiModelTrainingBackend* pTraining) const;

	CAiSecondaryTrainPreview BuildFeedbackTrainPreview(
		const IAiModelTrainingBackend* pTraining) const;

	bool Train(
		IAiModelTrainingBackend* pTraining,
		CAiTrainParams&          rParams,
		std::string*             psError) const;

	bool ApplyTrainSnapshot(
		IAiModelTrainingBackend*    pTraining,
		const CAiTrainSnapshot&     snapshot) const;

	void BuildPendingTagCoverage(
		const IAiModelTrainingBackend*  pTraining,
		const std::vector<PFile>&       rPendingFiles,
		const std::vector<std::string>& rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) const;

	CAiTrainReadiness AssessReadiness(
		const IAiModelTrainingBackend* pTraining,
		const CAiTrainPreview&         rPreview,
		const std::vector<PFile>&      rSelectedFiles,
		bool                           bUserWantsFullFinetune) const;

	CAiTrainSupervision AssessSupervision(
		const IAiModelTrainingBackend* pTraining,
		const std::vector<PFile>&      rSelectedFiles) const;

	bool IsFileEligibleForTraining(
		const IAiModelTrainingBackend*            pTraining,
		PFile                                     pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const;

	EAiPendingFileTrainStatus ComputeFileTrainStatus(
		const IAiModelTrainingBackend*            pTraining,
		PFile                                     pFile,
		bool                                      bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const;

	void UpdateFileTrainEntries(
		const IAiModelTrainingBackend*            pTraining,
		std::vector<CAiPendingFileTrainEntry>&    rEntries,
		const std::set<std::string>&              rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags) const;

	std::vector<std::string> CollectNewTagsOnFiles(
		const IAiModelTrainingBackend*  pTraining,
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags) const;

	void BuildTrainOutcome(
		const IAiModelTrainingBackend*  pTraining,
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags,
		CAiTrainOutcome&                rOut) const;

	CAiTrainParams ComputeRecommendedTrainParams(
		const IAiModelTrainingBackend* pTraining,
		const CAiTrainPreview&         rPreview) const;

	CAiTrainParams ComputeRecommendedTrainParams(
		const IAiModelTrainingBackend* pTraining,
		int                            nPendingFiles,
		int                            nPendingTags) const;
};

#endif
