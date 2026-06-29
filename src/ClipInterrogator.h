#ifndef CLIP_INTERROGATOR_H
#define CLIP_INTERROGATOR_H

#include "DeepDanbooru.h"

#include <vector>

struct ClipTrainLoraTagSummary
{
	std::string sTag;
	int         nPairCount;
};

/* Snapshot shown before CLIP LoRA training from feedback. */
struct ClipTrainLoraPreview
{
	static const int MIN_PAIRS = 5;

	std::string              sFeedbackDbPath;
	std::string              sTempCsvPath;
	std::string              sOutputPath;
	std::string              sPythonPath;
	std::string              sScriptPath;
	bool                     bScriptExists;
	std::string              sClipModel;
	std::string              sClipPretrained;
	int                      nEpochs;
	float                    fLearningRate;
	std::vector<std::string> pairLines;
	std::vector<ClipTrainLoraTagSummary> tagSummaries;
	int                      nUniqueImages;
	int                      nRejectedRows;
	int                      nMissingFileRows;
	bool                     bBlocked;
};

ClipTrainLoraPreview BuildClipTrainLoraPreview();

/* Phase 2 CLIP sidecar: scores custom/expanded tags via Python open_clip script. */
std::vector<std::string> BuildClipTagList(const DeepDanbooruConfig& cfg);
std::string ResolveClipScriptsDirectory(const DeepDanbooruConfig& cfg);

std::vector<DeepDanbooruTagSuggestion> ClipInterrogateImage(PFile pFile);

/* Same as ClipInterrogateImage; fills clipBelowThreshold when debug is enabled in settings. */
std::vector<DeepDanbooruTagSuggestion> ClipInterrogateImageEx(
	PFile pFile,
	std::vector<DeepDanbooruTagSuggestion>* pBelowThreshold);

bool ClipTrainLoraFromFeedback(const std::string& sFeedbackCsvPath, std::string* psError);

#endif
