#ifndef AI_TRAIN_REVIEW_TYPES_H
#define AI_TRAIN_REVIEW_TYPES_H

#include "Ai/AiTrainingTypes.h"

#include <string>
#include <vector>

enum class EAiTrainReviewSectionKind
{
	Paths,
	Summary,
	Lists,
	Parameters,
	Note
};

struct CAiTrainReviewPath
{
	std::string sLabel;
	std::string sValue;
};

struct CAiTrainReviewList
{
	std::string              sLabel;
	std::vector<std::string> rows;
	bool                     bEnabled;
	bool                     bCheckable;
	std::vector<bool>        checked;
	std::vector<bool>        selectable;
};

struct CAiTrainReviewSection
{
	EAiTrainReviewSectionKind        eKind;
	std::string                      sTitle;
	std::vector<std::string>         paragraphs;
	std::vector<CAiTrainReviewPath>  paths;
	std::vector<CAiTrainReviewList>  lists;
};

struct CAiTrainReviewParameter
{
	std::string sId;
	std::string sLabel;
	std::string sValue;
	std::string sHint;
	bool        bEnabled;
	bool        bCheckBox;
	bool        bChecked;
	int         nMinimum;
	int         nMaximum;
	double      dMinimum;
	double      dMaximum;
	double      dIncrement;
};

struct CAiTrainReviewSpec
{
	std::string                        sTitle;
	std::string                        sStartLabel;
	std::vector<CAiTrainReviewSection> sections;
	std::vector<CAiTrainReviewParameter> parameters;
	bool                               bShowAssessmentBadge;
	EAiTrainReadinessLevel             eAssessmentLevel;
	std::string                        sAssessmentTier;
	std::string                        sAssessmentDetail;
	std::string                        sAssessmentHelp;
	bool                               bStartEnabled;
};

class IAiTrainReviewPresenter
{
public:
	virtual ~IAiTrainReviewPresenter() {}

	virtual const CAiTrainReviewSpec& GetSpec() const = 0;
	virtual void HandleAction(
		const std::string& sActionId,
		const std::string& sValue = std::string()) = 0;
	virtual bool IsTrainingBlocked() const = 0;
	virtual CAiTrainParams GetPrimaryTrainParams() const = 0;
	virtual bool StartTraining(std::string* psError) = 0;
};

#endif
