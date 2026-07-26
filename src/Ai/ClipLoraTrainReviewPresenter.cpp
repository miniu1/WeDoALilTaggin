#include "Ai/ClipLoraTrainReviewPresenter.h"

#include "Models/IAiTrainingModel.h"
#include "Localization.h"

namespace
{
std::string ToStd(const wxString& sText)
{
	return std::string(sText.utf8_str());
}
}

CClipLoraTrainReviewPresenter::CClipLoraTrainReviewPresenter(
	IAiTrainingModel& rTraining)
	: m_rTraining(rTraining),
	  m_preview(m_rTraining.BuildSecondaryTrainPreview())
{
	Localization& Loc = Localization::instance();
	m_spec.sTitle = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_TITLE));
	m_spec.sStartLabel = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_START_BTN));
	m_spec.bStartEnabled = !m_preview.bBlocked;
	m_spec.bShowAssessmentBadge = false;

	CAiTrainReviewSection Paths;
	Paths.eKind = EAiTrainReviewSectionKind::Paths;
	Paths.sTitle = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_PATHS_SECTION));
	Paths.paths.push_back({ ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_FEEDBACK_DB_LABEL)), m_preview.sFeedbackDbPath });
	Paths.paths.push_back({ ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_PYTHON_LABEL)), m_preview.sPythonPath });
	Paths.paths.push_back({ ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_SCRIPT_LABEL)), m_preview.sScriptPath });
	Paths.paths.push_back({ ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_OUTPUT_LABEL)), m_preview.sOutputPath });
	Paths.paths.push_back({ ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_MODEL_LABEL)),
		m_preview.sClipModel + " / " + m_preview.sClipPretrained });
	m_spec.sections.push_back(Paths);

	CAiTrainReviewSection Data;
	Data.eKind = EAiTrainReviewSectionKind::Lists;
	Data.sTitle = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_DATA_SECTION));
	Data.paragraphs.push_back(ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_INTRO)));
	if (m_preview.nRejectedRows > 0 || m_preview.nMissingFileRows > 0)
	{
		Data.paragraphs.push_back(ToStd(wxString::Format(
			Loc.GetString(STRING_ID::STR_CLIP_TRAIN_SKIPPED_FMT),
			m_preview.nRejectedRows,
			m_preview.nMissingFileRows)));
	}
	if (m_preview.bBlocked && !m_preview.bScriptExists)
	{
		Data.paragraphs.push_back(ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_SCRIPT_MISSING)));
	}
	else if (m_preview.bBlocked)
	{
		Data.paragraphs.push_back(ToStd(wxString::Format(
			Loc.GetString(STRING_ID::STR_CLIP_TRAIN_BLOCKED_FMT),
			static_cast<int>(m_preview.pairLines.size()), CAiSecondaryTrainPreview::MIN_PAIRS)));
	}
	else
	{
		Data.paragraphs.push_back(ToStd(wxString::Format(
			Loc.GetString(STRING_ID::STR_CLIP_TRAIN_SUMMARY_FMT),
			static_cast<int>(m_preview.pairLines.size()), m_preview.nUniqueImages,
			static_cast<int>(m_preview.tagSummaries.size()))));
	}
	CAiTrainReviewList Pairs;
	Pairs.sLabel = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_PAIRS_LABEL));
	Pairs.bCheckable = false;
	if (m_preview.pairLines.empty())
	{
		Pairs.rows.push_back(ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_NO_PAIRS)));
		Pairs.bEnabled = false;
	}
	else
	{
		Pairs.rows = m_preview.pairLines;
		Pairs.bEnabled = true;
	}
	Data.lists.push_back(Pairs);
	CAiTrainReviewList Tags;
	Tags.sLabel = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_TAGS_LABEL));
	Tags.bCheckable = false;
	if (m_preview.tagSummaries.empty())
	{
		Tags.rows.push_back(ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_NO_TAGS)));
		Tags.bEnabled = false;
	}
	else
	{
		Tags.bEnabled = true;
		for (size_t nIndex = 0; nIndex < m_preview.tagSummaries.size(); ++nIndex)
		{
			Tags.rows.push_back(m_preview.tagSummaries[nIndex].sTag + " ("
				+ std::to_string(m_preview.tagSummaries[nIndex].nPairCount) + ")");
		}
	}
	Data.lists.push_back(Tags);
	m_spec.sections.push_back(Data);

	CAiTrainReviewSection Parameters;
	Parameters.eKind = EAiTrainReviewSectionKind::Note;
	Parameters.sTitle = ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_PARAMS_SECTION));
	Parameters.paragraphs.push_back(ToStd(wxString::Format(
		Loc.GetString(STRING_ID::STR_CLIP_TRAIN_PARAMS_FMT),
		m_preview.nEpochs, static_cast<double>(m_preview.fLearningRate))));
	Parameters.paragraphs.push_back(ToStd(Loc.GetString(STRING_ID::STR_CLIP_TRAIN_STEPS_NOTE)));
	m_spec.sections.push_back(Parameters);
}

const CAiTrainReviewSpec& CClipLoraTrainReviewPresenter::GetSpec() const
{
	return m_spec;
}

void CClipLoraTrainReviewPresenter::HandleAction(
	const std::string& sActionId,
	const std::string& sValue)
{
	(void)sActionId;
	(void)sValue;
}

bool CClipLoraTrainReviewPresenter::IsTrainingBlocked() const
{
	return m_preview.bBlocked;
}

CAiTrainParams CClipLoraTrainReviewPresenter::GetPrimaryTrainParams() const
{
	return CAiTrainParams();
}

bool CClipLoraTrainReviewPresenter::StartTraining(std::string* psError)
{
	CAiTrainParams Params = GetPrimaryTrainParams();
	return m_rTraining.Train(EAiBackendRole::Secondary, Params, psError);
}
