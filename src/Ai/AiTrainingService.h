#ifndef AI_TRAINING_SERVICE_H
#define AI_TRAINING_SERVICE_H

#include "Ai/AiTrainingTypes.h"
#include "File.h"
#include "Tag.h"

#include <set>
#include <string>
#include <vector>

/* TAG-31: training/preview helpers delegated from CAiManager. */
class CAiTrainingService
{
public:
	CAiTrainPreview          BuildPrimaryTrainPreview() const;
	CAiSecondaryTrainPreview BuildSecondaryTrainPreview() const;

	bool SyncAndTrainPrimary(const CAiTrainParams& params) const;
	bool TrainSecondaryFromFeedback(std::string* psError) const;
	bool ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot) const;

	void BuildPendingTagCoverage(
		const std::vector<PFile>&           rPendingFiles,
		const std::vector<std::string>&     rPendingNewTags,
		std::vector<CAiPendingTagCoverage>& rOutCoverage) const;

	CAiTrainReadiness AssessReadiness(
		const CAiTrainPreview&    rPreview,
		const std::vector<PFile>& rSelectedFiles,
		bool                      bUserWantsFullFinetune) const;

	CAiTrainSupervision AssessSupervision(
		const std::vector<PFile>& rSelectedFiles) const;

	bool IsFileEligibleForTraining(
		PFile                                     pFile,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const;

	EAiPendingFileTrainStatus ComputeFileTrainStatus(
		PFile                                     pFile,
		bool                                      bSelected,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags,
		std::string*                              pStatusNoteOut) const;

	void UpdateFileTrainEntries(
		std::vector<CAiPendingFileTrainEntry>&    rEntries,
		const std::set<std::string>&              rSelectedPaths,
		const std::vector<CAiPendingTagCoverage>& rCoverage,
		const std::vector<std::string>&           rPendingNewTags) const;

	std::vector<std::string> CollectNewTagsOnFiles(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags) const;

	void BuildTrainOutcome(
		const std::vector<PFile>&       rSelectedFiles,
		const std::vector<std::string>& rPendingNewTags,
		CAiTrainOutcome&                rOut) const;

	CAiTrainParams ComputeRecommendedTrainParams(
		const CAiTrainPreview& rPreview) const;

	CAiTrainParams ComputeRecommendedTrainParams(
		int nPendingFiles,
		int nPendingTags) const;
};

#endif
