#include "CatalogSchema.h"

#include "logging/CLoggerRegistry.h"
#include "logging/ILogger.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

namespace
{

class CNullLogger : public ILogger
{
public:
	void Init() override {}
	void Debug(const std::string&) override {}
	void Info(const std::string&) override {}
	void Warn(const std::string&) override {}
	void Error(const std::string&) override {}
};

int g_nFailures = 0;
CNullLogger g_NullLogger;

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void ExpectEqInt(int nActual, int nExpected, const char* pszMessage)
{
	if (nActual != nExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %d, got %d)\n",
			pszMessage,
			nExpected,
			nActual);
	}
}

std::string MakeTempDbPath()
{
	char szBuf[64];
	std::snprintf(
		szBuf,
		sizeof(szBuf),
		"catalog_schema_%u.db",
		static_cast<unsigned>(std::rand()));
	return std::string(szBuf);
}

bool ExecSql(sqlite3* pDatabase, const char* pszSql)
{
	char* pszErr = NULL;
	const int nRet = sqlite3_exec(pDatabase, pszSql, NULL, NULL, &pszErr);
	if (SQLITE_OK != nRet)
	{
		std::fprintf(
			stderr,
			"SQL failed (%d): %s | %s\n",
			nRet,
			pszSql,
			(NULL != pszErr) ? pszErr : "");
		sqlite3_free(pszErr);
		return false;
	}
	return true;
}

bool CreateLegacyCatalog(sqlite3* pDatabase)
{
	bool bOk = true;
	if (!ExecSql(
			pDatabase,
			"CREATE TABLE tags ("
			"id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
			"val text NOT NULL);"))
	{
		bOk = false;
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE attributes ("
				 "name_tag_id INTEGER NOT NULL,"
				 "value_tag_id INTEGER NOT NULL,"
				 "CONSTRAINT attributes_pk PRIMARY KEY (name_tag_id, value_tag_id));"))
	{
		bOk = false;
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE entities ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT);"))
	{
		bOk = false;
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE entity_attributes ("
				 "entity_id INTEGER NOT NULL,"
				 "attribute_id INTEGER NOT NULL,"
				 "CONSTRAINT entity_attributes_pk PRIMARY KEY (entity_id, attribute_id));"))
	{
		bOk = false;
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE files ("
				 "id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
				 "filepath TEXT NOT NULL);"))
	{
		bOk = false;
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE file_attributes ("
				 "file_id INTEGER NOT NULL,"
				 "attribute_id INTEGER NOT NULL,"
				 "CONSTRAINT file_attributes_pk PRIMARY KEY (file_id, attribute_id));"))
	{
		bOk = false;
	}
	return bOk;
}

bool ColumnExists(sqlite3* pDatabase, const char* pszTable, const char* pszColumn)
{
	const std::string sSql = std::string("PRAGMA table_info(") + pszTable + ");";
	sqlite3_stmt*     pStmt = NULL;
	bool              bFound = false;
	if (sqlite3_prepare_v2(pDatabase, sSql.c_str(), -1, &pStmt, NULL) != SQLITE_OK)
	{
		return false;
	}
	while (SQLITE_ROW == sqlite3_step(pStmt))
	{
		const char* pszName =
			reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
		if (NULL != pszName && 0 == std::strcmp(pszName, pszColumn))
		{
			bFound = true;
			break;
		}
	}
	sqlite3_finalize(pStmt);
	return bFound;
}

bool TableExists(sqlite3* pDatabase, const char* pszTable)
{
	sqlite3_stmt* pStmt = NULL;
	bool          bFound = false;
	if (sqlite3_prepare_v2(
			pDatabase,
			"SELECT 1 FROM sqlite_master WHERE type='table' AND name=? LIMIT 1;",
			-1,
			&pStmt,
			NULL)
		!= SQLITE_OK)
	{
		return false;
	}
	sqlite3_bind_text(pStmt, 1, pszTable, -1, SQLITE_TRANSIENT);
	if (SQLITE_ROW == sqlite3_step(pStmt))
	{
		bFound = true;
	}
	sqlite3_finalize(pStmt);
	return bFound;
}

int QueryInt(sqlite3* pDatabase, const char* pszSql, int nDefault)
{
	sqlite3_stmt* pStmt = NULL;
	int           nVal  = nDefault;
	if (sqlite3_prepare_v2(pDatabase, pszSql, -1, &pStmt, NULL) == SQLITE_OK
		&& SQLITE_ROW == sqlite3_step(pStmt))
	{
		nVal = sqlite3_column_int(pStmt, 0);
	}
	if (NULL != pStmt)
	{
		sqlite3_finalize(pStmt);
	}
	return nVal;
}

void TestLegacyEmptyAttributesMigrates()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDb   = NULL;
	ExpectTrue(sqlite3_open(sPath.c_str(), &pDb) == SQLITE_OK, "open temp db");
	ExpectTrue(CreateLegacyCatalog(pDb), "create legacy catalog");
	ExpectTrue(CatalogSchema::IsLegacyAttributesSchema(pDb), "detect legacy schema");
	ExpectTrue(CatalogSchema::EnsureCatalogSchema(pDb), "migrate empty legacy");
	ExpectTrue(!CatalogSchema::IsLegacyAttributesSchema(pDb), "no longer legacy");
	ExpectTrue(ColumnExists(pDb, "attributes", "id"), "attributes.id exists");
	ExpectTrue(TableExists(pDb, "attribute_values"), "attribute_values exists");
	{
		sqlite3_stmt* pStmt = NULL;
		ExpectTrue(
			sqlite3_prepare_v2(
				pDb, "SELECT id, name_tag_id FROM attributes;", -1, &pStmt, NULL)
				== SQLITE_OK,
			"prepare SELECT id, name_tag_id");
		if (NULL != pStmt)
		{
			sqlite3_finalize(pStmt);
		}
	}
	sqlite3_close(pDb);
	std::remove(sPath.c_str());
}

void TestLegacyAttributesDataAndJunctionsPreserved()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDb   = NULL;
	ExpectTrue(sqlite3_open(sPath.c_str(), &pDb) == SQLITE_OK, "open temp db");
	ExpectTrue(CreateLegacyCatalog(pDb), "create legacy catalog");
	ExpectTrue(
		ExecSql(pDb, "INSERT INTO tags (id, val) VALUES (1, 'hair');"),
		"insert name tag");
	ExpectTrue(
		ExecSql(pDb, "INSERT INTO tags (id, val) VALUES (2, 'green');"),
		"insert value tag green");
	ExpectTrue(
		ExecSql(pDb, "INSERT INTO tags (id, val) VALUES (3, 'black');"),
		"insert value tag black");
	ExpectTrue(
		ExecSql(
			pDb,
			"INSERT INTO attributes (name_tag_id, value_tag_id) VALUES (1, 2);"),
		"insert legacy attr green");
	ExpectTrue(
		ExecSql(
			pDb,
			"INSERT INTO attributes (name_tag_id, value_tag_id) VALUES (1, 3);"),
		"insert legacy attr black");
	ExpectTrue(ExecSql(pDb, "INSERT INTO entities DEFAULT VALUES;"), "entity");
	ExpectTrue(
		ExecSql(
			pDb,
			"INSERT INTO entity_attributes (entity_id, attribute_id) VALUES (1, 1);"),
		"legacy entity_attributes uses name_tag_id");
	ExpectTrue(
		ExecSql(pDb, "INSERT INTO files (filepath) VALUES ('a.png');"),
		"file");
	ExpectTrue(
		ExecSql(
			pDb,
			"INSERT INTO file_attributes (file_id, attribute_id) VALUES (1, 1);"),
		"legacy file_attributes uses name_tag_id");

	ExpectTrue(CatalogSchema::EnsureCatalogSchema(pDb), "migrate populated legacy");

	ExpectEqInt(
		QueryInt(pDb, "SELECT COUNT(*) FROM attributes;", -1),
		1,
		"one modern attribute for shared name_tag_id");
	ExpectEqInt(
		QueryInt(pDb, "SELECT COUNT(*) FROM attribute_values;", -1),
		2,
		"both values migrated");
	ExpectEqInt(
		QueryInt(
			pDb,
			"SELECT COUNT(*) FROM attribute_values WHERE value_tag_id IN (2, 3);",
			-1),
		2,
		"green and black value rows present");

	const int nNewAttrId =
		QueryInt(pDb, "SELECT id FROM attributes WHERE name_tag_id = 1;", -1);
	ExpectTrue(nNewAttrId > 0, "migrated attribute id assigned");
	ExpectEqInt(
		QueryInt(
			pDb,
			"SELECT attribute_id FROM entity_attributes WHERE entity_id = 1;",
			-1),
		nNewAttrId,
		"entity_attributes remapped to new attribute id");
	ExpectEqInt(
		QueryInt(
			pDb,
			"SELECT attribute_id FROM file_attributes WHERE file_id = 1;",
			-1),
		nNewAttrId,
		"file_attributes remapped to new attribute id");

	sqlite3_close(pDb);
	std::remove(sPath.c_str());
}

void TestModernSchemaIsIdempotent()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDb   = NULL;
	ExpectTrue(sqlite3_open(sPath.c_str(), &pDb) == SQLITE_OK, "open temp db");
	ExpectTrue(CatalogSchema::EnsureCatalogSchema(pDb), "create modern on empty");
	ExpectTrue(!CatalogSchema::IsLegacyAttributesSchema(pDb), "fresh is modern");
	ExpectTrue(CatalogSchema::EnsureCatalogSchema(pDb), "second ensure ok");
	ExpectTrue(ColumnExists(pDb, "attributes", "id"), "still has id");
	ExpectTrue(TableExists(pDb, "attribute_values"), "still has attribute_values");
	sqlite3_close(pDb);
	std::remove(sPath.c_str());
}

void TestMissingAttributeValuesCreated()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDb   = NULL;
	ExpectTrue(sqlite3_open(sPath.c_str(), &pDb) == SQLITE_OK, "open temp db");
	ExpectTrue(
		ExecSql(
			pDb,
			"CREATE TABLE attributes ("
			"id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
			"name_tag_id INTEGER NOT NULL);"),
		"modern attributes only");
	ExpectTrue(!TableExists(pDb, "attribute_values"), "values missing before");
	ExpectTrue(CatalogSchema::EnsureCatalogSchema(pDb), "ensure fills gap");
	ExpectTrue(TableExists(pDb, "attribute_values"), "values created");
	sqlite3_close(pDb);
	std::remove(sPath.c_str());
}

} /* anonymous namespace */

int RunCatalogSchemaTests()
{
	CLoggerRegistry::Instance().SetLogger(g_NullLogger);
	std::srand(static_cast<unsigned>(std::time(NULL)));
	g_nFailures = 0;
	TestLegacyEmptyAttributesMigrates();
	TestLegacyAttributesDataAndJunctionsPreserved();
	TestModernSchemaIsIdempotent();
	TestMissingAttributeValuesCreated();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "CatalogSchemaTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("CatalogSchemaTest: all tests passed\n");
	}
	return g_nFailures;
}
