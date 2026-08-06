#include "TagFeedbackStore.h"

#include "Ai/AiThreadSafety.h"

#include <cstdio>
#include <fstream>
#include <set>
#include <string>

#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>

#include "sqlite3.h"

#include "Util.h"

namespace {

const char* FEEDBACK_DB_NAME = "feedback.sqlite";

const char kLatestClipSessionSubquery[] =
	"SELECT file_path, MAX(CASE WHEN session_id > 0 THEN session_id ELSE id END) AS max_session "
	"FROM interrogation_feedback "
	"WHERE model_source IN ('clip', 'manual') "
	"GROUP BY file_path";

const char kLatestPrimarySessionSubquery[] =
	"SELECT file_path, MAX(CASE WHEN session_id > 0 THEN session_id ELSE id END) AS max_session "
	"FROM interrogation_feedback "
	"WHERE model_source = 'danbooru' "
	"GROUP BY file_path";

std::string SqlWithLatestClipSessionSubquery(const char* pszOuterSql)
{
	return std::string(pszOuterSql) + kLatestClipSessionSubquery;
}

std::string SqlWithLatestPrimarySessionSubquery(const char* pszOuterSql)
{
	return std::string(pszOuterSql) + kLatestPrimarySessionSubquery;
}

} // namespace

TagFeedbackStore& TagFeedbackStore::instance()
{
	static TagFeedbackStore s;
	return s;
}

TagFeedbackStore::TagFeedbackStore()
{
	EnsureSchema();
}

std::string TagFeedbackStore::DatabasePath() const
{
	wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
	fn.SetFullName(FEEDBACK_DB_NAME);
	return std::string(fn.GetFullPath().utf8_str());
}

bool TagFeedbackStore::ColumnExists(sqlite3* pDb, const char* pszColumn) const
{
	const char* pszSql = "PRAGMA table_info(interrogation_feedback);";
	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
	{
		return false;
	}

	bool bFound = false;
	while (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		const char* pszName = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
		if (NULL != pszName && 0 == strcmp(pszName, pszColumn))
		{
			bFound = true;
			break;
		}
	}
	sqlite3_finalize(pStmt);
	return bFound;
}

void TagFeedbackStore::MigrateSchema(sqlite3* pDb)
{
	if (!ColumnExists(pDb, "session_id"))
	{
		sqlite3_exec(pDb, "ALTER TABLE interrogation_feedback ADD COLUMN session_id INTEGER NOT NULL DEFAULT 0;",
			NULL, NULL, NULL);
	}
	if (!ColumnExists(pDb, "model_fingerprint"))
	{
		sqlite3_exec(pDb, "ALTER TABLE interrogation_feedback ADD COLUMN model_fingerprint TEXT;",
			NULL, NULL, NULL);
	}

	sqlite3_exec(pDb,
		"CREATE INDEX IF NOT EXISTS idx_feedback_file_source_session "
		"ON interrogation_feedback(file_path, model_source, session_id);",
		NULL, NULL, NULL);
}

void TagFeedbackStore::EnsureSchema()
{
	AiThreadSafety::Lock guard;
	sqlite3* pDb = NULL;
	const std::string sPath = DatabasePath();
	if (sqlite3_open(sPath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		wxLogError("TagFeedbackStore: failed to open %s", sPath.c_str());
		return;
	}

	const char* pszSql =
		"CREATE TABLE IF NOT EXISTS interrogation_feedback ("
		"id INTEGER PRIMARY KEY AUTOINCREMENT,"
		"file_path TEXT NOT NULL,"
		"tag TEXT NOT NULL,"
		"score REAL,"
		"model_source TEXT NOT NULL,"
		"accepted INTEGER NOT NULL,"
		"created_at TEXT NOT NULL DEFAULT (datetime('now')),"
		"session_id INTEGER NOT NULL DEFAULT 0,"
		"model_fingerprint TEXT"
		");";

	char* pszErr = NULL;
	sqlite3_exec(pDb, pszSql, NULL, NULL, &pszErr);
	if (NULL != pszErr)
	{
		wxLogError("TagFeedbackStore schema: %s", pszErr);
		sqlite3_free(pszErr);
	}

	MigrateSchema(pDb);
	sqlite3_close(pDb);
}

int TagFeedbackStore::BeginFeedbackSession()
{
	AiThreadSafety::Lock guard;
	EnsureSchema();
	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return 1;
	}

	const char* pszSql = "SELECT COALESCE(MAX(session_id), 0) + 1 FROM interrogation_feedback;";
	sqlite3_stmt* pStmt = NULL;
	int nSession          = 1;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) == SQLITE_OK
		&& sqlite3_step(pStmt) == SQLITE_ROW)
	{
		nSession = sqlite3_column_int(pStmt, 0);
		if (nSession < 1)
		{
			nSession = 1;
		}
	}
	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
	return nSession;
}

void TagFeedbackStore::Log(
	const std::string& sFilePath,
	const std::string& sTag,
	float              fScore,
	const std::string& sSource,
	bool               bAccepted,
	int                nSessionId,
	const std::string& sModelFingerprint)
{
	AiThreadSafety::Lock guard;
	if (sFilePath.empty() || sTag.empty())
	{
		return;
	}

	EnsureSchema();
	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return;
	}

	const char* pszSql =
		"INSERT INTO interrogation_feedback "
		"(file_path, tag, score, model_source, accepted, session_id, model_fingerprint) "
		"VALUES (?, ?, ?, ?, ?, ?, ?);";
	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_text(pStmt, 1, sFilePath.c_str(), -1, SQLITE_TRANSIENT);
		sqlite3_bind_text(pStmt, 2, sTag.c_str(), -1, SQLITE_TRANSIENT);
		sqlite3_bind_double(pStmt, 3, static_cast<double>(fScore));
		sqlite3_bind_text(pStmt, 4, sSource.c_str(), -1, SQLITE_TRANSIENT);
		sqlite3_bind_int(pStmt, 5, bAccepted ? 1 : 0);
		sqlite3_bind_int(pStmt, 6, nSessionId);
		if (sModelFingerprint.empty())
		{
			sqlite3_bind_null(pStmt, 7);
		}
		else
		{
			sqlite3_bind_text(pStmt, 7, sModelFingerprint.c_str(), -1, SQLITE_TRANSIENT);
		}
		if (sqlite3_step(pStmt) != SQLITE_DONE)
		{
			wxLogWarning("TagFeedbackStore insert failed: %s", sqlite3_errmsg(pDb));
		}
	}
	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
}

int TagFeedbackStore::CountAccepted(const std::string& sTag, const std::string& sSource) const
{
	AiThreadSafety::Lock guard;
	if (sTag.empty())
	{
		return 0;
	}

	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return 0;
	}

	const std::string sSql = SqlWithLatestClipSessionSubquery(
		"SELECT f.accepted "
		"FROM interrogation_feedback f "
		"INNER JOIN (") +
		") latest ON f.file_path = latest.file_path "
		"WHERE f.tag = ? AND f.model_source = ? "
		"AND (CASE WHEN f.session_id > 0 THEN f.session_id ELSE f.id END) = latest.max_session;";

	sqlite3_stmt* pStmt = NULL;
	int nCount          = 0;
	if (sqlite3_prepare_v2(pDb, sSql.c_str(), -1, &pStmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_text(pStmt, 1, sTag.c_str(), -1, SQLITE_TRANSIENT);
		sqlite3_bind_text(pStmt, 2, sSource.c_str(), -1, SQLITE_TRANSIENT);
		while (sqlite3_step(pStmt) == SQLITE_ROW)
		{
			if (1 == sqlite3_column_int(pStmt, 0))
			{
				++nCount;
			}
		}
	}
	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
	return nCount;
}

float TagFeedbackStore::ScoreBiasForTag(const std::string& sTag) const
{
	AiThreadSafety::Lock guard;
	if (sTag.empty())
	{
		return 0.0f;
	}

	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return 0.0f;
	}

	const std::string sSql = SqlWithLatestClipSessionSubquery(
		"SELECT f.score, f.accepted "
		"FROM interrogation_feedback f "
		"INNER JOIN (") +
		") latest ON f.file_path = latest.file_path "
		"WHERE f.tag = ? "
		"AND (CASE WHEN f.session_id > 0 THEN f.session_id ELSE f.id END) = latest.max_session;";

	sqlite3_stmt* pStmt = NULL;
	double dSum         = 0.0;
	int nCount          = 0;
	if (sqlite3_prepare_v2(pDb, sSql.c_str(), -1, &pStmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_text(pStmt, 1, sTag.c_str(), -1, SQLITE_TRANSIENT);
		while (sqlite3_step(pStmt) == SQLITE_ROW)
		{
			const double dScore = sqlite3_column_double(pStmt, 0);
			const int nAccepted = sqlite3_column_int(pStmt, 1);
			dSum += (1 == nAccepted) ? dScore : -dScore;
			++nCount;
		}
	}
	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);

	if (0 == nCount)
	{
		return 0.0f;
	}
	return static_cast<float>((dSum / static_cast<double>(nCount)) * 0.05);
}

TagFeedbackTrainCollection TagFeedbackStore::CollectSecondaryTrainSamples() const
{
	AiThreadSafety::Lock guard;
	TagFeedbackTrainCollection result;
	result.nRejectedRows    = 0;
	result.nMissingFileRows = 0;

	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return result;
	}

	const std::string sSql = SqlWithLatestClipSessionSubquery(
		"SELECT f.file_path, f.tag, f.score, f.model_source, f.accepted "
		"FROM interrogation_feedback f "
		"INNER JOIN (") +
		") latest ON f.file_path = latest.file_path "
		"WHERE f.model_source IN ('clip', 'manual') "
		"AND (CASE WHEN f.session_id > 0 THEN f.session_id ELSE f.id END) = latest.max_session "
		"ORDER BY f.id;";

	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, sSql.c_str(), -1, &pStmt, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return result;
	}

	while (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		const char* pszPath = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 0));
		const char* pszTag  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
		const double dScore = sqlite3_column_double(pStmt, 2);
		const char* pszSrc  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 3));
		const int nAccepted = sqlite3_column_int(pStmt, 4);

		if (0 == nAccepted)
		{
			++result.nRejectedRows;
			continue;
		}

		const std::string sPath = (NULL != pszPath ? pszPath : "");
		const std::string sTag  = (NULL != pszTag ? pszTag : "");
		if (sPath.empty() || sTag.empty())
		{
			++result.nMissingFileRows;
			continue;
		}

		const wxString sWxPath(sPath.c_str(), wxConvUTF8);
		if (!wxFileExists(sWxPath))
		{
			++result.nMissingFileRows;
			continue;
		}

		TagFeedbackTrainRow row;
		row.sImagePath = sPath;
		row.sTag       = sTag;
		row.fScore     = static_cast<float>(dScore);
		row.sSource    = (NULL != pszSrc ? pszSrc : "");
		result.acceptedSamples.push_back(row);
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
	return result;
}

CAiFeedbackSummary TagFeedbackStore::CollectPrimaryFeedbackSummary(
	const std::string& sSinceTimestamp) const
{
	AiThreadSafety::Lock guard;
	CAiFeedbackSummary summary;
	summary.nUniqueImages    = 0;
	summary.nAcceptedPairs   = 0;
	summary.nRejectedPairs   = 0;
	summary.nSinceLastTrain  = 0;

	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return summary;
	}

	const std::string sSql = SqlWithLatestPrimarySessionSubquery(
		"SELECT f.file_path, f.tag, f.score, f.accepted, f.model_fingerprint, f.created_at "
		"FROM interrogation_feedback f "
		"INNER JOIN (") +
		") latest ON f.file_path = latest.file_path "
		"WHERE f.model_source = 'danbooru' "
		"AND (CASE WHEN f.session_id > 0 THEN f.session_id ELSE f.id END) = latest.max_session "
		"ORDER BY f.file_path, f.tag;";

	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, sSql.c_str(), -1, &pStmt, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return summary;
	}

	std::set<std::string> uniqueFiles;
	std::set<std::string> sinceTrainFiles;
	while (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		const char* pszPath = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 0));
		const char* pszTag  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
		const double dScore = sqlite3_column_double(pStmt, 2);
		const int nAccepted = sqlite3_column_int(pStmt, 3);
		const char* pszFp   = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 4));
		const char* pszAt   = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 5));

		CAiFeedbackRow row;
		row.sImagePath = (NULL != pszPath ? pszPath : "");
		row.sTag       = (NULL != pszTag ? pszTag : "");
		row.fScore     = static_cast<float>(dScore);
		row.bAccepted  = (1 == nAccepted);
		row.sModelFingerprint = (NULL != pszFp ? pszFp : "");
		row.sCreatedAt = (NULL != pszAt ? pszAt : "");
		summary.latestSessionRows.push_back(row);

		if (!row.sImagePath.empty())
		{
			uniqueFiles.insert(row.sImagePath);
		}
		if (row.bAccepted)
		{
			++summary.nAcceptedPairs;
		}
		else
		{
			++summary.nRejectedPairs;
		}

		if (!sSinceTimestamp.empty() && !row.sCreatedAt.empty()
			&& row.sCreatedAt > sSinceTimestamp && !row.sImagePath.empty())
		{
			sinceTrainFiles.insert(row.sImagePath);
		}
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);

	summary.nUniqueImages   = static_cast<int>(uniqueFiles.size());
	summary.nSinceLastTrain = static_cast<int>(sinceTrainFiles.size());
	return summary;
}

void TagFeedbackStore::LoadFeedbackForFiles(
	const std::vector<std::string>& rFilePaths,
	std::vector<FileFeedbackRow>&   rOutRows) const
{
	AiThreadSafety::Lock guard;
	rOutRows.clear();
	if (rFilePaths.empty())
	{
		return;
	}

	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return;
	}

	std::string sSql =
		"SELECT file_path, tag, model_source, accepted, session_id, id "
		"FROM interrogation_feedback WHERE file_path IN (";
	for (size_t i = 0; i < rFilePaths.size(); ++i)
	{
		if (i > 0)
		{
			sSql += ',';
		}
		sSql += '?';
	}
	sSql += ") ORDER BY file_path, session_id, id;";

	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, sSql.c_str(), -1, &pStmt, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return;
	}

	for (size_t i = 0; i < rFilePaths.size(); ++i)
	{
		sqlite3_bind_text(
			pStmt,
			static_cast<int>(i + 1),
			rFilePaths[i].c_str(),
			-1,
			SQLITE_TRANSIENT);
	}

	while (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		const char* pszPath = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 0));
		const char* pszTag  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
		const char* pszSrc  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 2));
		const int nAccepted = sqlite3_column_int(pStmt, 3);
		const int nSession  = sqlite3_column_int(pStmt, 4);
		const int nRowId    = sqlite3_column_int(pStmt, 5);

		FileFeedbackRow row;
		row.sImagePath = (NULL != pszPath ? pszPath : "");
		row.sTag       = (NULL != pszTag ? pszTag : "");
		row.sSource    = (NULL != pszSrc ? pszSrc : "");
		row.bAccepted  = (1 == nAccepted);
		row.nSessionId = nSession;
		row.nRowId     = nRowId;
		rOutRows.push_back(row);
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
}

bool TagFeedbackStore::ExportFeedbackCsv(const std::string& sOutputPath) const
{
	AiThreadSafety::Lock guard;
	sqlite3* pDb = NULL;
	if (sqlite3_open(DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return false;
	}

	const char* pszSql =
		"SELECT file_path, tag, score, model_source, accepted, session_id, model_fingerprint "
		"FROM interrogation_feedback ORDER BY id;";
	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return false;
	}

	std::ofstream out(sOutputPath.c_str());
	if (!out)
	{
		sqlite3_finalize(pStmt);
		sqlite3_close(pDb);
		return false;
	}

	out << "image_path,tag,score,model_source,accepted,session_id,model_fingerprint\n";
	while (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		const char* pszPath = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 0));
		const char* pszTag  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
		const double dScore = sqlite3_column_double(pStmt, 2);
		const char* pszSrc  = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 3));
		const int nAccepted = sqlite3_column_int(pStmt, 4);
		const int nSession  = sqlite3_column_int(pStmt, 5);
		const char* pszFp   = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 6));
		const std::string sPath = (NULL != pszPath ? pszPath : "");
		const std::string sTag  = (NULL != pszTag ? pszTag : "");
		const std::string sSrc  = (NULL != pszSrc ? pszSrc : "");
		const std::string sFp   = (NULL != pszFp ? pszFp : "");
		out << FormatCsvField(sPath) << ','
			<< FormatCsvField(sTag) << ','
			<< dScore << ','
			<< FormatCsvField(sSrc) << ','
			<< nAccepted << ','
			<< nSession << ','
			<< FormatCsvField(sFp) << '\n';
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
	return true;
}

void TagFeedbackStore::DeleteFeedbackForPath(const std::string& sFilePath)
{
	AiThreadSafety::Lock guard;
	if (sFilePath.empty())
	{
		return;
	}

	EnsureSchema();

	sqlite3* pDb = NULL;
	const std::string sPath = DatabasePath();
	if (sqlite3_open(sPath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		wxLogError(
			"TagFeedbackStore::DeleteFeedbackForPath: failed to open %s",
			sPath.c_str());
		return;
	}

	const char* pszSql =
		"DELETE FROM interrogation_feedback WHERE file_path = ?;";
	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return;
	}

	sqlite3_bind_text(pStmt, 1, sFilePath.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(pStmt) != SQLITE_DONE)
	{
		wxLogError(
			"TagFeedbackStore::DeleteFeedbackForPath: delete failed for %s",
			sFilePath.c_str());
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
}

void TagFeedbackStore::ClearAll()
{
	AiThreadSafety::Lock guard;
	EnsureSchema();

	sqlite3* pDb = NULL;
	const std::string sPath = DatabasePath();
	if (sqlite3_open(sPath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		wxLogError("TagFeedbackStore::ClearAll: failed to open %s", sPath.c_str());
		return;
	}

	char* pszErr = NULL;
	sqlite3_exec(pDb, "DELETE FROM interrogation_feedback;", NULL, NULL, &pszErr);
	if (NULL != pszErr)
	{
		wxLogError("TagFeedbackStore::ClearAll: %s", pszErr);
		sqlite3_free(pszErr);
	}
	sqlite3_exec(pDb, "DELETE FROM sqlite_sequence WHERE name='interrogation_feedback';",
		NULL, NULL, NULL);
	sqlite3_close(pDb);
}
