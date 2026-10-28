#include "Ai/HeatmapStore.h"

#include "logging/Logging.h"

#include <cstring>
#include <vector>

#include "sqlite3.h"

namespace {

const char* const kHeatmapDbName = "heatmaps.sqlite";

const char* const kCreateSql =
	"CREATE TABLE IF NOT EXISTS heatmaps ("
	"  filepath TEXT NOT NULL,"
	"  tag_name TEXT NOT NULL,"
	"  width INTEGER NOT NULL,"
	"  height INTEGER NOT NULL,"
	"  model_width INTEGER NOT NULL DEFAULT 0,"
	"  model_height INTEGER NOT NULL DEFAULT 0,"
	"  content_x INTEGER NOT NULL DEFAULT 0,"
	"  content_y INTEGER NOT NULL DEFAULT 0,"
	"  content_width INTEGER NOT NULL DEFAULT 0,"
	"  content_height INTEGER NOT NULL DEFAULT 0,"
	"  values_blob BLOB NOT NULL,"
	"  PRIMARY KEY (filepath, tag_name)"
	");";

} /* anonymous namespace */

CHeatmapStore::CHeatmapStore()
	: m_sDatabasePath(kHeatmapDbName)
{
	EnsureSchema();
}

CHeatmapStore::CHeatmapStore(const std::string& sDatabasePath)
	: m_sDatabasePath(sDatabasePath.empty() ? kHeatmapDbName : sDatabasePath)
{
	EnsureSchema();
}

CHeatmapStore::~CHeatmapStore()
{
}

std::string CHeatmapStore::DatabasePath() const
{
	return m_sDatabasePath;
}

void CHeatmapStore::EnsureSchema()
{
	sqlite3* pDb = NULL;
	if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		LOGWARN("HeatmapStore: failed to open %s", m_sDatabasePath.c_str());
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return;
	}
	char* pszErr = NULL;
	if (sqlite3_exec(pDb, kCreateSql, NULL, NULL, &pszErr) != SQLITE_OK)
	{
		LOGWARN(
			"HeatmapStore: schema create failed: %s",
			(NULL != pszErr) ? pszErr : "unknown");
		sqlite3_free(pszErr);
	}
	sqlite3_close(pDb);
}

void CHeatmapStore::ClearCache()
{
	m_Cache.clear();
}

void CHeatmapStore::StoreHeatmap(
	const std::string&     sFilepath,
	const std::string&     sTagName,
	const CSpatialHeatmap& rHeatmap)
{
	if (sFilepath.empty() || sTagName.empty() || !rHeatmap.HasData())
	{
		return;
	}

	CHeatmapKey key;
	key.sFilepath = sFilepath;
	key.sTagName = sTagName;
	m_Cache[key] = rHeatmap;
	SaveToDb(key, rHeatmap);
}

bool CHeatmapStore::RemoveHeatmap(
	const std::string& sFilepath,
	const std::string& sTagName)
{
	bool bRet = false;
	if (!sFilepath.empty() && !sTagName.empty())
	{
		CHeatmapKey key;
		key.sFilepath = sFilepath;
		key.sTagName = sTagName;
		m_Cache.erase(key);
		bRet = DeleteFromDb(key);
	}
	return bRet;
}

const CSpatialHeatmap* CHeatmapStore::GetHeatmap(
	const std::string& sFilepath,
	const std::string& sTagName) const
{
	const CSpatialHeatmap* pRet = NULL;
	if (!sFilepath.empty() && !sTagName.empty())
	{
		CHeatmapKey key;
		key.sFilepath = sFilepath;
		key.sTagName = sTagName;

		std::map<CHeatmapKey, CSpatialHeatmap>::iterator it = m_Cache.find(key);
		if (m_Cache.end() != it)
		{
			pRet = &it->second;
		}
		else
		{
			CSpatialHeatmap loaded;
			if (LoadFromDb(key, loaded))
			{
				m_Cache[key] = loaded;
				it = m_Cache.find(key);
				if (m_Cache.end() != it)
				{
					pRet = &it->second;
				}
			}
		}
	}
	return pRet;
}

bool CHeatmapStore::SaveToDb(
	const CHeatmapKey&     rKey,
	const CSpatialHeatmap& rHeatmap) const
{
	bool bOk = false;
	sqlite3* pDb = NULL;
	if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
	}
	else
	{
		const char* pszSql =
			"INSERT OR REPLACE INTO heatmaps ("
			" filepath, tag_name, width, height,"
			" model_width, model_height,"
			" content_x, content_y, content_width, content_height,"
			" values_blob) VALUES (?,?,?,?,?,?,?,?,?,?,?);";
		sqlite3_stmt* pStmt = NULL;
		if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) == SQLITE_OK)
		{
			const std::vector<float>& rVals = rHeatmap.Heatmap;
			sqlite3_bind_text(pStmt, 1, rKey.sFilepath.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pStmt, 2, rKey.sTagName.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_int(pStmt, 3, static_cast<int>(rHeatmap.unWidth));
			sqlite3_bind_int(pStmt, 4, static_cast<int>(rHeatmap.unHeight));
			sqlite3_bind_int(pStmt, 5, static_cast<int>(rHeatmap.Meta.unModelWidth));
			sqlite3_bind_int(pStmt, 6, static_cast<int>(rHeatmap.Meta.unModelHeight));
			sqlite3_bind_int(pStmt, 7, static_cast<int>(rHeatmap.Meta.unContentX));
			sqlite3_bind_int(pStmt, 8, static_cast<int>(rHeatmap.Meta.unContentY));
			sqlite3_bind_int(pStmt, 9, static_cast<int>(rHeatmap.Meta.unContentWidth));
			sqlite3_bind_int(pStmt, 10, static_cast<int>(rHeatmap.Meta.unContentHeight));
			sqlite3_bind_blob(
				pStmt,
				11,
				rVals.empty() ? static_cast<const void*>("") : static_cast<const void*>(&rVals[0]),
				static_cast<int>(rVals.size() * sizeof(float)),
				SQLITE_TRANSIENT);
			bOk = (sqlite3_step(pStmt) == SQLITE_DONE);
			sqlite3_finalize(pStmt);
		}
		sqlite3_close(pDb);
	}
	return bOk;
}

bool CHeatmapStore::LoadFromDb(const CHeatmapKey& rKey, CSpatialHeatmap& rOut) const
{
	bool bOk = false;
	sqlite3* pDb = NULL;
	if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
	}
	else
	{
		const char* pszSql =
			"SELECT width, height, model_width, model_height,"
			" content_x, content_y, content_width, content_height, values_blob "
			"FROM heatmaps WHERE filepath=? AND tag_name=?;";
		sqlite3_stmt* pStmt = NULL;
		if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(pStmt, 1, rKey.sFilepath.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pStmt, 2, rKey.sTagName.c_str(), -1, SQLITE_TRANSIENT);
			if (sqlite3_step(pStmt) == SQLITE_ROW)
			{
				rOut.unWidth = static_cast<unsigned int>(sqlite3_column_int(pStmt, 0));
				rOut.unHeight = static_cast<unsigned int>(sqlite3_column_int(pStmt, 1));
				rOut.Meta.unModelWidth =
					static_cast<unsigned int>(sqlite3_column_int(pStmt, 2));
				rOut.Meta.unModelHeight =
					static_cast<unsigned int>(sqlite3_column_int(pStmt, 3));
				rOut.Meta.unContentX =
					static_cast<unsigned int>(sqlite3_column_int(pStmt, 4));
				rOut.Meta.unContentY =
					static_cast<unsigned int>(sqlite3_column_int(pStmt, 5));
				rOut.Meta.unContentWidth =
					static_cast<unsigned int>(sqlite3_column_int(pStmt, 6));
				rOut.Meta.unContentHeight =
					static_cast<unsigned int>(sqlite3_column_int(pStmt, 7));

				const void* pBlob = sqlite3_column_blob(pStmt, 8);
				const int nBytes = sqlite3_column_bytes(pStmt, 8);
				const size_t nFloats = static_cast<size_t>(nBytes) / sizeof(float);
				rOut.Heatmap.assign(
					reinterpret_cast<const float*>(pBlob),
					reinterpret_cast<const float*>(pBlob) + nFloats);
				bOk = rOut.HasData();
			}
			sqlite3_finalize(pStmt);
		}
		sqlite3_close(pDb);
	}
	return bOk;
}

bool CHeatmapStore::DeleteFromDb(const CHeatmapKey& rKey) const
{
	bool bOk = false;
	sqlite3* pDb = NULL;
	if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
	}
	else
	{
		const char* pszSql =
			"DELETE FROM heatmaps WHERE filepath=? AND tag_name=?;";
		sqlite3_stmt* pStmt = NULL;
		if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(pStmt, 1, rKey.sFilepath.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pStmt, 2, rKey.sTagName.c_str(), -1, SQLITE_TRANSIENT);
			bOk = (sqlite3_step(pStmt) == SQLITE_DONE);
			sqlite3_finalize(pStmt);
		}
		sqlite3_close(pDb);
	}
	return bOk;
}
