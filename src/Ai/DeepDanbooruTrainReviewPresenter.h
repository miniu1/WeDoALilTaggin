#ifndef DEEP_DANBOORU_TRAIN_REVIEW_PRESENTER_H
#define DEEP_DANBOORU_TRAIN_REVIEW_PRESENTER_H

#include "Ai/AiTrainReviewTypes.h"

class IAiTrainingModel;

class CDeepDanbooruTrainReviewPresenter : public IAiTrainReviewPresenter
{
public:
	explicit CDeepDanbooruTrainReviewPresenter(IAiTrainingModel& rTraining);

	const CAiTrainReviewSpec& GetSpec() const override;
	void HandleAction(const std::string& sActionId, const std::string& sValue) override;
	bool IsTrainingBlocked() const override;
	CAiTrainParams GetPrimaryTrainParams() const override;
	bool StartTraining(std::string* psError) override;

private:
	void RebuildSpec();
	void RefreshSelection();
	std::vector<PFile> GetSelectedFiles() const;

	IAiTrainingModel&                m_rTraining;
	CAiTrainPreview                  m_preview;
	CAiTrainParams                   m_params;
	CAiTrainReadiness                m_readiness;
	std::vector<bool>                m_selected;
	std::vector<CAiPendingTagCoverage> m_coverage;
	bool                             m_bOverrideSafeguards;
	CAiTrainReviewSpec               m_spec;
};

#endif
