#ifndef AI_MODEL_STATUS_H
#define AI_MODEL_STATUS_H

#include <string>
#include <vector>

/* Decision for applying an async status-worker result on the UI thread. */
enum class EAiModelStatusApplyAction
{
	ApplyReport,
	RefreshAgain,
	Ignore
};

struct AiModelStatusSnapshot
{
	std::string sModelPath;
	bool        bModelExists;
	int         nTagsTxtCount;
	int         nBaseTagCount;
	int         nExpandedTagCount;
	bool        bModelBackupExists;
	std::vector<std::string> expandedTags;
	std::vector<std::string> catalogOnlyTags;
	std::string sLastTrainMode;

	std::string sClipModel;
	std::string sClipPretrained;
	std::string sClipScriptPath;
	bool        bClipScriptExists;
	std::string sClipLoraPath;
	bool        bClipLoraExists;
	std::string sClipProfileName;
	std::string sClipProfileDescription;
	float       fClipPrototypeFloor;
	float       fClipRelativeMargin;
	float       fClipAmbiguitySpread;
	int         nClipCandidateCount;
	std::vector<std::string> clipCandidateTags;

	int         nManualExemplarPairCount;
	std::vector<std::string> manualExemplarSummaries;

	std::string sInterrogateBackend;
	std::vector<std::string> diagnosticLines;
};

AiModelStatusSnapshot BuildAiModelStatusSnapshot();
std::string FormatAiModelStatusReport(const AiModelStatusSnapshot& snapshot);

/* Pure helper for async refresh coalesce / stale-result handling. */
inline EAiModelStatusApplyAction DecideAiModelStatusApply(
	unsigned unResultGeneration,
	unsigned unLatestGeneration,
	bool     bRefreshQueued)
{
	EAiModelStatusApplyAction eAction = EAiModelStatusApplyAction::Ignore;

	if (bRefreshQueued)
	{
		eAction = EAiModelStatusApplyAction::RefreshAgain;
	}
	else if (unResultGeneration == unLatestGeneration)
	{
		eAction = EAiModelStatusApplyAction::ApplyReport;
	}
	else
	{
		eAction = EAiModelStatusApplyAction::Ignore;
	}

	return eAction;
}

#endif
