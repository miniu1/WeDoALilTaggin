#ifndef CLIP_MANUAL_TAGS_H
#define CLIP_MANUAL_TAGS_H

#include "DeepDanbooruConfig.h"
#include "File.h"
#include "Tag.h"
#include "TagFeedbackStore.h"

#include <string>
#include <vector>

struct ClipManualTagPair
{
	std::string sImagePath;
	std::string sTag;
};

/* Image-tag pairs from Tags.db for expanded/custom CLIP candidate tags. */
std::vector<ClipManualTagPair> CollectManualClipTagPairs(const DeepDanbooruConfig& cfg);

/* Write {"pairs":[{"image":"...","tag":"..."},...]} for interrogate.py --manifest. */
bool WriteClipExemplarManifest(
	const std::string&                    sPath,
	const std::vector<ClipManualTagPair>& rPairs);

/* Feedback accept pairs plus manual catalog tags (deduped by image+tag). */
TagFeedbackTrainCollection CollectMergedClipTrainSamples();

bool ExportMergedClipTrainCsv(const std::string& sOutputPath);

/* True when tag is scored by CLIP (expanded/custom vocabulary). */
bool IsClipCandidateTag(const DeepDanbooruConfig& cfg, const std::string& sTag);

void LogManualClipTagIfCandidate(PFile pFile, PTag pTag);

#endif
