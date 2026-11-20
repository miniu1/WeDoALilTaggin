#include "Ai/TagEmbeddingStore.h"

#include "logging/Logging.h"

#include <cstring>
#include <vector>

#include "sqlite3.h"

namespace {

const char* const kTagEmbeddingDbName = "tag_embeddings.sqlite";

const char* const kCreateSql =
	"CREATE TABLE IF NOT EXISTS tag_embeddings ("
	"  model_key TEXT NOT NULL,"
	"  tag_name TEXT NOT NULL,"
	"  dim INTEGER NOT NULL,"
	"  embedding BLOB NOT NULL,"
	"  PRIMARY KEY (model_key, tag_name)"
	");";

} /* anonymous namespace */

CTagEmbeddingStore::CTagEmbeddingStore()
	: m_sDatabasePath(kTagEmbeddingDbName)
{
	EnsureSchema();
}

CTagEmbeddingStore::CTagEmbeddingStore(const std::string& sDatabasePath)
	: m_sDatabasePath(sDatabasePath.empty() ? kTagEmbeddingDbName : sDatabasePath)
{
	EnsureSchema();
}

CTagEmbeddingStore::~CTagEmbeddingStore()
{
}

std::string CTagEmbeddingStore::DatabasePath() const
{
	return m_sDatabasePath;
}

void CTagEmbeddingStore::SetActiveModelKey(const std::string& sModelKey)
{
	if (m_sModelKey != sModelKey)
	{
		m_sModelKey = sModelKey;
		m_Cache.clear();
	}
}

std::string CTagEmbeddingStore::ActiveModelKey() const
{
	return m_sModelKey;
}

void CTagEmbeddingStore::EnsureSchema()
{
	sqlite3* pDb = NULL;
	if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		LOGWARN("TagEmbeddingStore: failed to open %s", m_sDatabasePath.c_str());
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
	}
	else
	{
		char* pszErr = NULL;
		if (sqlite3_exec(pDb, kCreateSql, NULL, NULL, &pszErr) != SQLITE_OK)
		{
			LOGWARN(
				"TagEmbeddingStore: schema create failed: %s",
				(NULL != pszErr) ? pszErr : "unknown");
			sqlite3_free(pszErr);
		}
		sqlite3_close(pDb);
	}
}

void CTagEmbeddingStore::ClearMemoryCache()
{
	m_Cache.clear();
}

bool CTagEmbeddingStore::LoadActiveModelIntoMemory()
{
	bool bRet = false;
	m_Cache.clear();
	if (m_sModelKey.empty())
	{
		bRet = false;
	}
	else
	{
		sqlite3* pDb = NULL;
		if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
		{
			LOGWARN("TagEmbeddingStore: failed to open %s for load", m_sDatabasePath.c_str());
			if (NULL != pDb)
			{
				sqlite3_close(pDb);
			}
			bRet = false;
		}
		else
		{
			const char* pszSql =
				"SELECT tag_name, dim, embedding FROM tag_embeddings WHERE model_key = ?;";
			sqlite3_stmt* pStmt = NULL;
			if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
			{
				LOGWARN("TagEmbeddingStore: prepare load failed");
				bRet = false;
			}
			else
			{
				sqlite3_bind_text(pStmt, 1, m_sModelKey.c_str(), -1, SQLITE_TRANSIENT);
				while (sqlite3_step(pStmt) == SQLITE_ROW)
				{
					const char* pszName =
						reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 0));
					const int nDim = sqlite3_column_int(pStmt, 1);
					const void* pBlob = sqlite3_column_blob(pStmt, 2);
					const int nBytes = sqlite3_column_bytes(pStmt, 2);
					if (NULL == pszName || NULL == pBlob || nDim <= 0)
					{
						continue;
					}
					const int nExpected = nDim * static_cast<int>(sizeof(float));
					if (nBytes != nExpected)
					{
						continue;
					}
					std::vector<float> vector(static_cast<size_t>(nDim));
					std::memcpy(&vector[0], pBlob, static_cast<size_t>(nBytes));
					m_Cache[pszName] = vector;
				}
				sqlite3_finalize(pStmt);
				bRet = true;
			}
			sqlite3_close(pDb);
		}
	}
	return bRet;
}

bool CTagEmbeddingStore::HasEmbedding(const std::string& sTagName) const
{
	return m_Cache.find(sTagName) != m_Cache.end();
}

const std::vector<float>* CTagEmbeddingStore::GetEmbedding(const std::string& sTagName) const
{
	const std::vector<float>* pRet = NULL;
	const std::map<std::string, std::vector<float> >::const_iterator it = m_Cache.find(sTagName);
	if (it != m_Cache.end())
	{
		pRet = &it->second;
	}
	return pRet;
}

bool CTagEmbeddingStore::SaveToDb(
	const std::string&       sTagName,
	const std::vector<float>& rVector) const
{
	bool bRet = false;
	if (m_sModelKey.empty() || sTagName.empty() || rVector.empty())
	{
		bRet = false;
	}
	else
	{
		sqlite3* pDb = NULL;
		if (sqlite3_open(m_sDatabasePath.c_str(), &pDb) != SQLITE_OK)
		{
			LOGWARN("TagEmbeddingStore: failed to open %s for save", m_sDatabasePath.c_str());
			if (NULL != pDb)
			{
				sqlite3_close(pDb);
			}
			bRet = false;
		}
		else
		{
			const char* pszSql =
				"INSERT OR REPLACE INTO tag_embeddings "
				"(model_key, tag_name, dim, embedding) VALUES (?, ?, ?, ?);";
			sqlite3_stmt* pStmt = NULL;
			if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
			{
				LOGWARN("TagEmbeddingStore: prepare save failed");
				bRet = false;
			}
			else
			{
				const int nDim = static_cast<int>(rVector.size());
				sqlite3_bind_text(pStmt, 1, m_sModelKey.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pStmt, 2, sTagName.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_int(pStmt, 3, nDim);
				sqlite3_bind_blob(
					pStmt,
					4,
					&rVector[0],
					nDim * static_cast<int>(sizeof(float)),
					SQLITE_TRANSIENT);
				bRet = (sqlite3_step(pStmt) == SQLITE_DONE);
				sqlite3_finalize(pStmt);
			}
			sqlite3_close(pDb);
		}
	}
	return bRet;
}

void CTagEmbeddingStore::PutEmbedding(
	const std::string&       sTagName,
	const std::vector<float>& rVector)
{
	if (!sTagName.empty() && !rVector.empty())
	{
		m_Cache[sTagName] = rVector;
		SaveToDb(sTagName, rVector);
	}
}

void CTagEmbeddingStore::PutEmbeddings(
	const std::vector<TagEmbeddingMath::EmbeddingEntry>& rEntries)
{
	for (size_t i = 0; i < rEntries.size(); ++i)
	{
		PutEmbedding(rEntries[i].sName, rEntries[i].Vector);
	}
}

std::vector<TagEmbeddingMath::EmbeddingEntry> CTagEmbeddingStore::AllEmbeddings() const
{
	std::vector<TagEmbeddingMath::EmbeddingEntry> out;
	out.reserve(m_Cache.size());
	for (std::map<std::string, std::vector<float> >::const_iterator it = m_Cache.begin();
		it != m_Cache.end();
		++it)
	{
		TagEmbeddingMath::EmbeddingEntry entry;
		entry.sName = it->first;
		entry.Vector = it->second;
		out.push_back(entry);
	}
	return out;
}
