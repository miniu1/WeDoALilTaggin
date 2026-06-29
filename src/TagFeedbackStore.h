#ifndef TAG_FEEDBACK_STORE_H
#define TAG_FEEDBACK_STORE_H

#include <string>
#include <vector>

struct sqlite3;

struct TagFeedbackTrainRow
{
	std::string sImagePath;
	std::string sTag;
	float       fScore;
	std::string sSource;
};

struct TagFeedbackTrainCollection
{
	std::vector<TagFeedbackTrainRow> acceptedSamples;
	int                              nRejectedRows;
	int                              nMissingFileRows;
};

struct DanbooruFeedbackRow
{
	std::string sImagePath;
	std::string sTag;
	float       fScore;
	bool        bAccepted;
	std::string sModelFingerprint;
	std::string sCreatedAt;
};

struct DanbooruFeedbackSummary
{
	std::vector<DanbooruFeedbackRow> latestSessionRows;
	int                              nUniqueImages;
	int                              nAcceptedPairs;
	int                              nRejectedPairs;
	int                              nSinceLastTrain;
};

struct FileFeedbackRow
{
	std::string sImagePath;
	std::string sTag;
	std::string sSource;
	bool        bAccepted;
	int         nSessionId;
	int         nRowId;
};

/* Unified accept/reject log for hybrid interrogation (Phase 3). */
class TagFeedbackStore
{
public:
	static TagFeedbackStore& instance();

	TagFeedbackStore(const TagFeedbackStore&)            = delete;
	TagFeedbackStore& operator=(const TagFeedbackStore&) = delete;

	void EnsureSchema();

	int BeginFeedbackSession();

	void Log(
		const std::string& sFilePath,
		const std::string& sTag,
		float              fScore,
		const std::string& sSource,
		bool               bAccepted,
		int                nSessionId,
		const std::string& sModelFingerprint = std::string());

	int CountAccepted(const std::string& sTag, const std::string& sSource) const;

	float ScoreBiasForTag(const std::string& sTag) const;

	bool ExportFeedbackCsv(const std::string& sOutputPath) const;

	TagFeedbackTrainCollection CollectClipTrainSamples() const;

	DanbooruFeedbackSummary CollectDanbooruFeedbackSummary(
		const std::string& sSinceTimestamp = std::string()) const;

	void LoadFeedbackForFiles(
		const std::vector<std::string>& rFilePaths,
		std::vector<FileFeedbackRow>&   rOutRows) const;

	void DeleteFeedbackForPath(const std::string& sFilePath);

	void ClearAll();

private:
	TagFeedbackStore();

	std::string DatabasePath() const;
	bool        ColumnExists(sqlite3* pDb, const char* pszColumn) const;
	void        MigrateSchema(sqlite3* pDb);
};

#endif
