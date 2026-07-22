#ifndef I_AI_FEEDBACK_STORE_H
#define I_AI_FEEDBACK_STORE_H

#include "Ai/AiTrainingTypes.h"

#include <string>
#include <vector>

class IAiFeedbackStore
{
public:
	virtual ~IAiFeedbackStore() {}

	virtual int BeginFeedbackSession() = 0;

	virtual void Log(
		const std::string& sFilePath,
		const std::string& sTag,
		float              fScore,
		const std::string& sSource,
		bool               bAccepted,
		int                nSessionId,
		const std::string& sModelFingerprint = std::string()) = 0;

	virtual int CountAccepted(
		const std::string& sTag,
		const std::string& sSource) const = 0;

	virtual float ScoreBiasForTag(const std::string& sTag) const = 0;

	virtual bool ExportFeedbackCsv(const std::string& sOutputPath) const = 0;

	virtual TagFeedbackTrainCollection CollectSecondaryTrainSamples() const = 0;

	virtual CAiFeedbackSummary CollectPrimaryFeedbackSummary(
		const std::string& sSinceTimestamp = std::string()) const = 0;

	virtual void LoadFeedbackForFiles(
		const std::vector<std::string>& rFilePaths,
		std::vector<FileFeedbackRow>&   rOutRows) const = 0;

	virtual void DeleteFeedbackForPath(const std::string& sFilePath) = 0;

	virtual void ClearAll() = 0;
};

#endif
