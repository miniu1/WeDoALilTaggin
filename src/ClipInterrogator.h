#ifndef CLIP_INTERROGATOR_H
#define CLIP_INTERROGATOR_H

#include "Ai/AiTrainingTypes.h"
#include "DeepDanbooru.h"

#include <string>
#include <utility>
#include <vector>

/* Phase 2 CLIP sidecar: scores custom/expanded tags via Python open_clip script. */
namespace Clip
{

using TrainLoraTagSummary = CAiSecondaryTrainTagSummary;
using TrainLoraPreview    = CAiSecondaryTrainPreview;

TrainLoraPreview BuildTrainLoraPreview();

std::vector<std::string> BuildTagList(const DeepDanbooruConfig& cfg);
std::string              ResolveScriptsDirectory(const DeepDanbooruConfig& cfg);

std::vector<DeepDanbooruTagSuggestion> InterrogateImage(PFile pFile);

/* Same as InterrogateImage; fills below-threshold when debug is enabled in settings. */
std::vector<DeepDanbooruTagSuggestion> InterrogateImageEx(
	PFile                                   pFile,
	std::vector<DeepDanbooruTagSuggestion>* pBelowThreshold);

bool TrainLoraFromFeedback(const std::string& sFeedbackCsvPath, std::string* psError);

/* Encode texts with OpenCLIP text tower (prompt ensembling). Each output
   vector is L2-normalized. Returns false on subprocess / parse failure. */
bool EncodeTextEmbeddings(
	const DeepDanbooruConfig&                  cfg,
	const std::vector<std::string>&            rTexts,
	std::vector<std::pair<std::string, std::vector<float> > >& rOutEmbeddings,
	std::string*                               psError);

} /* namespace Clip */

#endif
