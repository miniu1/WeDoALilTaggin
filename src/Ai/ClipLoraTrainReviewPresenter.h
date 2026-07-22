#ifndef CLIP_LORA_TRAIN_REVIEW_PRESENTER_H
#define CLIP_LORA_TRAIN_REVIEW_PRESENTER_H

#include "Ai/AiTrainReviewTypes.h"

class IAiTrainingModel;

class CClipLoraTrainReviewPresenter : public IAiTrainReviewPresenter
{
public:
	explicit CClipLoraTrainReviewPresenter(IAiTrainingModel& rTraining);

	const CAiTrainReviewSpec& GetSpec() const override;
	void HandleAction(const std::string& sActionId, const std::string& sValue) override;
	bool IsTrainingBlocked() const override;
	CAiTrainParams GetPrimaryTrainParams() const override;
	bool StartTraining(std::string* psError) override;

private:
	IAiTrainingModel&        m_rTraining;
	CAiSecondaryTrainPreview m_preview;
	CAiTrainReviewSpec       m_spec;
};

#endif
