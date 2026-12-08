#include "CatalogSchema.h"

#include "logging/Logging.h"

#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace CatalogSchema
{

namespace
{

const int kPragmaTableInfoNameColumnIndex = 1;

const char* const kTableAttributes       = "attributes";
const char* const kTableEntityAttributes = "entity_attributes";
const char* const kTableFileAttributes   = "file_attributes";
const char* const kColumnId              = "id";

bool ExecSql(sqlite3* pDatabase, const char* pszSql)
{
	bool  bOk    = false;
	char* pszErr = NULL;
	const int nRet = sqlite3_exec(pDatabase, pszSql, NULL, NULL, &pszErr);

	if (SQLITE_OK != nRet)
	{
		LOGERR(
			"CatalogSchema SQL failed (%d): %s | %s",
			nRet,
			pszSql,
			(NULL != pszErr) ? pszErr : "");
		sqlite3_free(pszErr);
	}
	else
	{
		bOk = true;
	}

	return bOk;
}

bool TableExists(sqlite3* pDatabase, const char* pszTableName)
{
	bool          bExists = false;
	sqlite3_stmt* pStmt   = NULL;
	const char*   pszSql  =
		"SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ? LIMIT 1;";

	if (NULL == pDatabase || NULL == pszTableName)
	{
		/* keep false */
	}
	else if (sqlite3_prepare_v2(pDatabase, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
	{
		LOGERR(
			"CatalogSchema: failed to prepare table-exists check for %s: %s",
			pszTableName,
			sqlite3_errmsg(pDatabase));
	}
	else if (sqlite3_bind_text(pStmt, 1, pszTableName, -1, SQLITE_TRANSIENT) != SQLITE_OK)
	{
		LOGERR(
			"CatalogSchema: failed to bind table name %s: %s",
			pszTableName,
			sqlite3_errmsg(pDatabase));
	}
	else if (SQLITE_ROW == sqlite3_step(pStmt))
	{
		bExists = true;
	}

	if (NULL != pStmt)
	{
		sqlite3_finalize(pStmt);
	}

	return bExists;
}

bool ColumnExists(sqlite3* pDatabase, const char* pszTableName, const char* pszColumnName)
{
	bool bExists = false;

	if (NULL == pDatabase || NULL == pszTableName || NULL == pszColumnName)
	{
		/* keep false */
	}
	else
	{
		/* PRAGMA table_info does not accept bound parameters for the table
		   name; only call with known catalog identifiers. */
		const std::string sSql =
			std::string("PRAGMA table_info(") + pszTableName + ");";
		sqlite3_stmt* pStmt = NULL;

		if (sqlite3_prepare_v2(pDatabase, sSql.c_str(), -1, &pStmt, NULL) != SQLITE_OK)
		{
			LOGERR(
				"CatalogSchema: failed to prepare PRAGMA table_info(%s): %s",
				pszTableName,
				sqlite3_errmsg(pDatabase));
		}
		else
		{
			while (SQLITE_ROW == sqlite3_step(pStmt))
			{
				const char* pszName = reinterpret_cast<const char*>(
					sqlite3_column_text(pStmt, kPragmaTableInfoNameColumnIndex));
				if (NULL != pszName && 0 == std::strcmp(pszName, pszColumnName))
				{
					bExists = true;
					break;
				}
			}
		}

		if (NULL != pStmt)
		{
			sqlite3_finalize(pStmt);
		}
	}

	return bExists;
}

bool CreateModernCatalogTables(sqlite3* pDatabase)
{
	bool bOk = false;

	if (NULL == pDatabase)
	{
		LOGERR("CatalogSchema: CreateModernCatalogTables database is NULL");
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS tags ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "val text NOT NULL"
				 ");"))
	{
		/* logged in ExecSql */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS attributes ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "name_tag_id INTEGER NOT NULL,"
				 "CONSTRAINT name_tag_fk FOREIGN KEY (name_tag_id) REFERENCES tags (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS attribute_values ("
				 "attribute_id INTEGER NOT NULL,"
				 "value_tag_id INTEGER NOT NULL,"
				 "CONSTRAINT attributes_pk PRIMARY KEY (attribute_id, value_tag_id),"
				 "CONSTRAINT attribute_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),"
				 "CONSTRAINT value_tag_fk FOREIGN KEY (value_tag_id) REFERENCES tags (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS entities ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS entity_tags ("
				 "entity_id INTEGER NOT NULL,"
				 "tag_id INTEGER NOT NULL,"
				 "CONSTRAINT entity_tags_pk PRIMARY KEY (entity_id, tag_id),"
				 "CONSTRAINT tags_fk FOREIGN KEY (tag_id) REFERENCES tags (id),"
				 "CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS entity_attributes ("
				 "entity_id INTEGER NOT NULL,"
				 "attribute_id INTEGER NOT NULL,"
				 "CONSTRAINT entity_attributes_pk PRIMARY KEY (entity_id, attribute_id),"
				 "CONSTRAINT attributes_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),"
				 "CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS entity_sub_entities ("
				 "entity_id INTEGER NOT NULL,"
				 "sub_entity_id INTEGER NOT NULL,"
				 "CONSTRAINT entity_sub_entities_pk PRIMARY KEY (entity_id, sub_entity_id),"
				 "CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id),"
				 "CONSTRAINT sub_entity_id FOREIGN KEY (sub_entity_id) REFERENCES entities (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS files ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "filepath TEXT NOT NULL"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS file_tags ("
				 "file_id INTEGER NOT NULL,"
				 "tag_id INTEGER NOT NULL,"
				 "CONSTRAINT file_tags_pk PRIMARY KEY (file_id, tag_id),"
				 "CONSTRAINT tags_fk FOREIGN KEY (tag_id) REFERENCES tags (id),"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS file_attributes ("
				 "file_id INTEGER NOT NULL,"
				 "attribute_id INTEGER NOT NULL,"
				 "CONSTRAINT file_attributes_pk PRIMARY KEY (file_id, attribute_id),"
				 "CONSTRAINT attributes_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS file_entities ("
				 "file_id INTEGER NOT NULL,"
				 "entity_id INTEGER NOT NULL,"
				 "CONSTRAINT file_entities_pk PRIMARY KEY (file_id, entity_id),"
				 "CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id),"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS file_media_meta ("
				 "file_id INTEGER NOT NULL PRIMARY KEY,"
				 "duration_ms INTEGER,"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS file_tag_spans ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "file_id INTEGER NOT NULL,"
				 "tag_id INTEGER NOT NULL,"
				 "start_ms INTEGER NOT NULL,"
				 "end_ms INTEGER NOT NULL,"
				 "CONSTRAINT file_tag_spans_range_ck CHECK (start_ms >= 0 AND end_ms >= start_ms),"
				 "CONSTRAINT tags_fk FOREIGN KEY (tag_id) REFERENCES tags (id),"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE INDEX IF NOT EXISTS idx_file_tag_spans_file ON file_tag_spans(file_id);"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE INDEX IF NOT EXISTS idx_file_tag_spans_file_tag ON file_tag_spans(file_id, tag_id);"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS file_entity_spans ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "file_id INTEGER NOT NULL,"
				 "entity_id INTEGER NOT NULL,"
				 "start_ms INTEGER NOT NULL,"
				 "end_ms INTEGER NOT NULL,"
				 "CONSTRAINT file_entity_spans_range_ck CHECK (start_ms >= 0 AND end_ms >= start_ms),"
				 "CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id),"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE INDEX IF NOT EXISTS idx_file_entity_spans_file ON file_entity_spans(file_id);"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE INDEX IF NOT EXISTS idx_file_entity_spans_file_entity ON file_entity_spans(file_id, entity_id);"))
	{
		/* logged */
	}
	else
	{
		bOk = true;
	}

	return bOk;
}

bool EnsureFilesFilepathColumn(sqlite3* pDatabase)
{
	bool bOk = false;

	if (NULL == pDatabase)
	{
		LOGERR("CatalogSchema: EnsureFilesFilepathColumn database is NULL");
	}
	else if (!TableExists(pDatabase, "files"))
	{
		bOk = true;
	}
	else if (ColumnExists(pDatabase, "files", "filepath"))
	{
		bOk = true;
	}
	else if (!ExecSql(
				 pDatabase,
				 "ALTER TABLE files ADD COLUMN filepath TEXT NOT NULL DEFAULT '';"))
	{
		/* logged */
	}
	else
	{
		LOGINFO("CatalogSchema: added missing files.filepath column");
		bOk = true;
	}

	return bOk;
}

bool LoadLegacyAttributeRows(
	sqlite3* pDatabase,
	std::unordered_map<int, std::vector<int>>& rValuesByNameTagId)
{
	bool          bOk    = false;
	sqlite3_stmt* pStmt  = NULL;
	const char*   pszSql =
		"SELECT name_tag_id, value_tag_id FROM attributes_legacy;";

	rValuesByNameTagId.clear();

	if (NULL == pDatabase)
	{
		LOGERR("CatalogSchema: LoadLegacyAttributeRows database is NULL");
	}
	else if (sqlite3_prepare_v2(pDatabase, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
	{
		LOGERR(
			"CatalogSchema: failed to read attributes_legacy: %s",
			sqlite3_errmsg(pDatabase));
	}
	else
	{
		bOk = true;
		while (SQLITE_ROW == sqlite3_step(pStmt))
		{
			const int nNameTagId  = sqlite3_column_int(pStmt, 0);
			const int nValueTagId = sqlite3_column_int(pStmt, 1);
			rValuesByNameTagId[nNameTagId].push_back(nValueTagId);
		}
	}

	if (NULL != pStmt)
	{
		sqlite3_finalize(pStmt);
	}

	return bOk;
}

bool InsertMigratedAttributes(
	sqlite3* pDatabase,
	const std::unordered_map<int, std::vector<int>>& rValuesByNameTagId,
	std::unordered_map<int, int>& rNewIdByLegacyNameTagId)
{
	bool bOk = true;
	rNewIdByLegacyNameTagId.clear();

	sqlite3_stmt* pInsertAttr = NULL;
	sqlite3_stmt* pInsertVal  = NULL;
	const char*   pszInsertAttr =
		"INSERT INTO attributes (name_tag_id) VALUES (?);";
	const char* pszInsertVal =
		"INSERT INTO attribute_values (attribute_id, value_tag_id) VALUES (?, ?);";

	if (NULL == pDatabase)
	{
		bOk = false;
		LOGERR("CatalogSchema: InsertMigratedAttributes database is NULL");
	}
	else if (
		sqlite3_prepare_v2(pDatabase, pszInsertAttr, -1, &pInsertAttr, NULL)
		!= SQLITE_OK)
	{
		bOk = false;
		LOGERR(
			"CatalogSchema: prepare attributes insert failed: %s",
			sqlite3_errmsg(pDatabase));
	}
	else if (
		sqlite3_prepare_v2(pDatabase, pszInsertVal, -1, &pInsertVal, NULL)
		!= SQLITE_OK)
	{
		bOk = false;
		LOGERR(
			"CatalogSchema: prepare attribute_values insert failed: %s",
			sqlite3_errmsg(pDatabase));
	}
	else
	{
		for (std::unordered_map<int, std::vector<int>>::const_iterator it =
				 rValuesByNameTagId.begin();
			 it != rValuesByNameTagId.end() && bOk;
			 ++it)
		{
			const int nNameTagId = it->first;
			sqlite3_reset(pInsertAttr);
			sqlite3_clear_bindings(pInsertAttr);
			if (sqlite3_bind_int(pInsertAttr, 1, nNameTagId) != SQLITE_OK)
			{
				bOk = false;
				LOGERR("CatalogSchema: bind name_tag_id failed");
			}
			else if (sqlite3_step(pInsertAttr) != SQLITE_DONE)
			{
				bOk = false;
				LOGERR(
					"CatalogSchema: insert attributes row failed: %s",
					sqlite3_errmsg(pDatabase));
			}
			else
			{
				const int nNewAttrId =
					static_cast<int>(sqlite3_last_insert_rowid(pDatabase));
				rNewIdByLegacyNameTagId[nNameTagId] = nNewAttrId;

				const std::vector<int>& rValueIds = it->second;
				for (size_t i = 0; i < rValueIds.size() && bOk; ++i)
				{
					sqlite3_reset(pInsertVal);
					sqlite3_clear_bindings(pInsertVal);
					if (sqlite3_bind_int(pInsertVal, 1, nNewAttrId) != SQLITE_OK
						|| sqlite3_bind_int(pInsertVal, 2, rValueIds[i]) != SQLITE_OK)
					{
						bOk = false;
						LOGERR("CatalogSchema: bind attribute_values failed");
					}
					else if (sqlite3_step(pInsertVal) != SQLITE_DONE)
					{
						bOk = false;
						LOGERR(
							"CatalogSchema: insert attribute_values failed: %s",
							sqlite3_errmsg(pDatabase));
					}
				}
			}
		}
	}

	if (NULL != pInsertAttr)
	{
		sqlite3_finalize(pInsertAttr);
	}
	if (NULL != pInsertVal)
	{
		sqlite3_finalize(pInsertVal);
	}

	return bOk;
}

bool RemapJunctionTable(
	sqlite3* pDatabase,
	const char* pszOldTable,
	const char* pszNewTable,
	const char* pszOwnerColumn,
	const char* pszCreateNewSql,
	const std::unordered_map<int, int>& rNewIdByLegacyNameTagId)
{
	bool bOk = false;

	if (NULL == pDatabase || NULL == pszOldTable || NULL == pszNewTable
		|| NULL == pszOwnerColumn || NULL == pszCreateNewSql)
	{
		LOGERR("CatalogSchema: RemapJunctionTable bad args");
	}
	else if (!TableExists(pDatabase, pszOldTable))
	{
		bOk = true;
	}
	else if (!ExecSql(pDatabase, pszCreateNewSql))
	{
		/* logged */
	}
	else
	{
		const std::string sSelect =
			std::string("SELECT ") + pszOwnerColumn + ", attribute_id FROM "
			+ pszOldTable + ";";
		sqlite3_stmt* pSelect = NULL;
		sqlite3_stmt* pInsert = NULL;
		const std::string sInsert =
			std::string("INSERT OR IGNORE INTO ") + pszNewTable + " ("
			+ pszOwnerColumn + ", attribute_id) VALUES (?, ?);";

		if (sqlite3_prepare_v2(pDatabase, sSelect.c_str(), -1, &pSelect, NULL)
			!= SQLITE_OK)
		{
			LOGERR(
				"CatalogSchema: failed to read %s: %s",
				pszOldTable,
				sqlite3_errmsg(pDatabase));
		}
		else if (
			sqlite3_prepare_v2(pDatabase, sInsert.c_str(), -1, &pInsert, NULL)
			!= SQLITE_OK)
		{
			LOGERR(
				"CatalogSchema: failed to prepare insert into %s: %s",
				pszNewTable,
				sqlite3_errmsg(pDatabase));
		}
		else
		{
			bOk = true;
			while (SQLITE_ROW == sqlite3_step(pSelect) && bOk)
			{
				const int nOwnerId     = sqlite3_column_int(pSelect, 0);
				const int nLegacyAttrId = sqlite3_column_int(pSelect, 1);
				std::unordered_map<int, int>::const_iterator it =
					rNewIdByLegacyNameTagId.find(nLegacyAttrId);
				if (it == rNewIdByLegacyNameTagId.end())
				{
					LOGWARN(
						"CatalogSchema: dropping orphan %s link "
						"(owner=%d legacy_attribute_id=%d)",
						pszOldTable,
						nOwnerId,
						nLegacyAttrId);
				}
				else
				{
					sqlite3_reset(pInsert);
					sqlite3_clear_bindings(pInsert);
					if (sqlite3_bind_int(pInsert, 1, nOwnerId) != SQLITE_OK
						|| sqlite3_bind_int(pInsert, 2, it->second) != SQLITE_OK)
					{
						bOk = false;
						LOGERR("CatalogSchema: bind junction remap failed");
					}
					else if (sqlite3_step(pInsert) != SQLITE_DONE)
					{
						bOk = false;
						LOGERR(
							"CatalogSchema: junction remap insert failed: %s",
							sqlite3_errmsg(pDatabase));
					}
				}
			}
		}

		if (NULL != pSelect)
		{
			sqlite3_finalize(pSelect);
		}
		if (NULL != pInsert)
		{
			sqlite3_finalize(pInsert);
		}

		if (bOk)
		{
			const std::string sDrop = std::string("DROP TABLE ") + pszOldTable + ";";
			const std::string sRename =
				std::string("ALTER TABLE ") + pszNewTable + " RENAME TO "
				+ pszOldTable + ";";
			if (!ExecSql(pDatabase, sDrop.c_str())
				|| !ExecSql(pDatabase, sRename.c_str()))
			{
				bOk = false;
			}
		}
	}

	return bOk;
}

bool MigrateLegacyAttributesSchema(sqlite3* pDatabase)
{
	bool bOk = false;
	std::unordered_map<int, std::vector<int>> valuesByNameTagId;
	std::unordered_map<int, int>              newIdByLegacyNameTagId;

	LOGINFO(
		"CatalogSchema: migrating legacy attributes "
		"(name_tag_id, value_tag_id) -> attributes(id) + attribute_values");

	if (NULL == pDatabase)
	{
		LOGERR("CatalogSchema: MigrateLegacyAttributesSchema database is NULL");
	}
	else if (!ExecSql(pDatabase, "BEGIN IMMEDIATE;"))
	{
		/* logged */
	}
	else if (!ExecSql(
				 pDatabase,
				 "ALTER TABLE attributes RENAME TO attributes_legacy;"))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE attributes ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "name_tag_id INTEGER NOT NULL,"
				 "CONSTRAINT name_tag_fk FOREIGN KEY (name_tag_id) REFERENCES tags (id)"
				 ");"))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE IF NOT EXISTS attribute_values ("
				 "attribute_id INTEGER NOT NULL,"
				 "value_tag_id INTEGER NOT NULL,"
				 "CONSTRAINT attributes_pk PRIMARY KEY (attribute_id, value_tag_id),"
				 "CONSTRAINT attribute_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),"
				 "CONSTRAINT value_tag_fk FOREIGN KEY (value_tag_id) REFERENCES tags (id)"
				 ");"))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!LoadLegacyAttributeRows(pDatabase, valuesByNameTagId))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!InsertMigratedAttributes(
				 pDatabase, valuesByNameTagId, newIdByLegacyNameTagId))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!RemapJunctionTable(
				 pDatabase,
				 kTableEntityAttributes,
				 "entity_attributes_new",
				 "entity_id",
				 "CREATE TABLE entity_attributes_new ("
				 "entity_id INTEGER NOT NULL,"
				 "attribute_id INTEGER NOT NULL,"
				 "CONSTRAINT entity_attributes_pk PRIMARY KEY (entity_id, attribute_id),"
				 "CONSTRAINT attributes_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),"
				 "CONSTRAINT entities_fk FOREIGN KEY (entity_id) REFERENCES entities (id)"
				 ");",
				 newIdByLegacyNameTagId))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!RemapJunctionTable(
				 pDatabase,
				 kTableFileAttributes,
				 "file_attributes_new",
				 "file_id",
				 "CREATE TABLE file_attributes_new ("
				 "file_id INTEGER NOT NULL,"
				 "attribute_id INTEGER NOT NULL,"
				 "CONSTRAINT file_attributes_pk PRIMARY KEY (file_id, attribute_id),"
				 "CONSTRAINT attributes_fk FOREIGN KEY (attribute_id) REFERENCES attributes (id),"
				 "CONSTRAINT files_fk FOREIGN KEY (file_id) REFERENCES files (id)"
				 ");",
				 newIdByLegacyNameTagId))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!ExecSql(pDatabase, "DROP TABLE attributes_legacy;"))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else if (!ExecSql(pDatabase, "COMMIT;"))
	{
		ExecSql(pDatabase, "ROLLBACK;");
	}
	else
	{
		LOGINFO(
			"CatalogSchema: legacy attributes migration complete "
			"(%u distinct name_tag_id groups)",
			static_cast<unsigned>(newIdByLegacyNameTagId.size()));
		bOk = true;
	}

	return bOk;
}

} /* anonymous namespace */

bool IsLegacyAttributesSchema(sqlite3* pDatabase)
{
	bool bLegacy = false;

	if (NULL == pDatabase)
	{
		/* keep false */
	}
	else if (!TableExists(pDatabase, kTableAttributes))
	{
		/* keep false - missing table is handled by CREATE IF NOT EXISTS */
	}
	else if (!ColumnExists(pDatabase, kTableAttributes, kColumnId))
	{
		/* Pre-2023 layout: composite (name_tag_id, value_tag_id), no id. */
		bLegacy = true;
	}

	return bLegacy;
}

bool EnsureCatalogSchema(sqlite3* pDatabase)
{
	bool bOk = false;

	if (NULL == pDatabase)
	{
		LOGERR("CatalogSchema: EnsureCatalogSchema database is NULL");
	}
	else if (IsLegacyAttributesSchema(pDatabase))
	{
		if (!MigrateLegacyAttributesSchema(pDatabase))
		{
			/* logged */
		}
		else if (!CreateModernCatalogTables(pDatabase))
		{
			/* logged */
		}
		else if (!EnsureFilesFilepathColumn(pDatabase))
		{
			/* logged */
		}
		else
		{
			bOk = true;
		}
	}
	else if (!CreateModernCatalogTables(pDatabase))
	{
		/* logged */
	}
	else if (!EnsureFilesFilepathColumn(pDatabase))
	{
		/* logged */
	}
	else
	{
		bOk = true;
	}

	return bOk;
}

} /* namespace CatalogSchema */
