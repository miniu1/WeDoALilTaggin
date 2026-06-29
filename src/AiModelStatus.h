#ifndef AI_MODEL_STATUS_H
#define AI_MODEL_STATUS_H

#include <string>
#include <vector>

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

#endif
