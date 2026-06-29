#ifndef AI_MODEL_RESET_H
#define AI_MODEL_RESET_H

#include <string>

class DeepDanbooruConfig;

struct AiModelResetResult
{
	bool        bSuccess;
	std::string sError;
};

/* Restores the active DeepDanbooru project to the baseline model/tags snapshot,
   clears checkpoints, training images, and blanks the training sqlite database. */
AiModelResetResult ResetAiModelToBaseline(const DeepDanbooruConfig& cfg);

#endif
