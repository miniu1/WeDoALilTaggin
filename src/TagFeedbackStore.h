#ifndef TAG_FEEDBACK_STORE_H
#define TAG_FEEDBACK_STORE_H

#include "Ai/AiTrainingTypes.h"
#include "Ai/IAiFeedbackStore.h"

#include <string>
#include <vector>

struct sqlite3;

/* Unified accept/reject log for hybrid interrogation. */
class TagFeedbackStore : public IAiFeedbackStore
{
public:
	static TagFeedbackStore& instance();

	TagFeedbackStore(const TagFeedbackStore&)            = delete;
	TagFeedbackStore& operator=(const TagFeedbackStore&) = delete;

	void EnsureSchema();

	int BeginFeedbackSession() override;

	void Log(
		const std::string& sFilePath,
		const std::string& sTag,
		float              fScore,
		const std::string& sSource,
		bool               bAccepted,
		int                nSessionId,
		const std::string& sModelFingerprint = std::string()) override;

	int CountAccepted(const std::string& sTag, const std::string& sSource) const override;

	float ScoreBiasForTag(const std::string& sTag) const override;

	bool ExportFeedbackCsv(const std::string& sOutputPath) const override;

	TagFeedbackTrainCollection CollectSecondaryTrainSamples() const override;

	CAiFeedbackSummary CollectPrimaryFeedbackSummary(
		const std::string& sSinceTimestamp = std::string()) const override;

	void LoadFeedbackForFiles(
		const std::vector<std::string>& rFilePaths,
		std::vector<FileFeedbackRow>&   rOutRows) const override;

	void DeleteFeedbackForPath(const std::string& sFilePath) override;

	void ClearAll() override;

private:
	TagFeedbackStore();

	std::string DatabasePath() const;
	bool        ColumnExists(sqlite3* pDb, const char* pszColumn) const;
	void        MigrateSchema(sqlite3* pDb);
};

#endif
