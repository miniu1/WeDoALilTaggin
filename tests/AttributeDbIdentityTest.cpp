#include "AttributeDbIdentity.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

namespace
{

int g_nFailures = 0;

const int kNameTagIdHairColor = 10;
const int kNameTagIdEntityName = 20;
const int kValueTagIdGreen     = 101;
const int kValueTagIdBlack     = 102;
const int kValueTagIdLain      = 201;
const int kValueTagIdRei       = 202;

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
	/* Unique enough for parallel-ish local runs; removed at end of each test. */
	char szBuf[64];
	std::snprintf(
		szBuf,
		sizeof(szBuf),
		"attr_db_identity_%u.db",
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

bool CreateSchema(sqlite3* pDatabase)
{
	bool bOk = true;
	if (!ExecSql(
			pDatabase,
			"CREATE TABLE attributes ("
			"id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
			"name_tag_id INTEGER NOT NULL);"))
	{
		bOk = false;
	}
	else if (!ExecSql(
				 pDatabase,
				 "CREATE TABLE attribute_values ("
				 "attribute_id INTEGER NOT NULL,"
				 "value_tag_id INTEGER NOT NULL,"
				 "PRIMARY KEY (attribute_id, value_tag_id));"))
	{
		bOk = false;
	}
	return bOk;
}

bool InsertAttribute(
	sqlite3*             pDatabase,
	int                  nNameTagId,
	const std::vector<int>& rValueTagIds,
	int*                 pnOutId)
{
	bool          bOk      = false;
	sqlite3_stmt* pSqlStmt = NULL;
	int           nSqlRet  = SQLITE_ERROR;

	if (NULL == pnOutId)
	{
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pDatabase,
			"INSERT INTO attributes (name_tag_id) VALUES (?);",
			-1,
			&pSqlStmt,
			NULL))
		!= SQLITE_OK)
	{
		std::fprintf(stderr, "InsertAttribute prepare failed: %d\n", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nNameTagId)) != SQLITE_OK)
	{
		std::fprintf(stderr, "InsertAttribute bind failed: %d\n", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		std::fprintf(stderr, "InsertAttribute step failed: %d\n", nSqlRet);
	}
	else
	{
		*pnOutId = static_cast<int>(sqlite3_last_insert_rowid(pDatabase));
		sqlite3_finalize(pSqlStmt);
		pSqlStmt = NULL;
		bOk      = true;

		for (size_t i = 0; i < rValueTagIds.size(); ++i)
		{
			if (
				(nSqlRet = sqlite3_prepare_v2(
					pDatabase,
					"INSERT INTO attribute_values (attribute_id, value_tag_id) "
					"VALUES (?, ?);",
					-1,
					&pSqlStmt,
					NULL))
				!= SQLITE_OK)
			{
				bOk = false;
				break;
			}
			sqlite3_bind_int(pSqlStmt, 1, *pnOutId);
			sqlite3_bind_int(pSqlStmt, 2, rValueTagIds[i]);
			if (sqlite3_step(pSqlStmt) != SQLITE_DONE)
			{
				bOk = false;
				break;
			}
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}

	return bOk;
}

void TestSortedValueTagIdsEqual()
{
	std::vector<int> a;
	a.push_back(3);
	a.push_back(1);
	a.push_back(2);

	std::vector<int> b;
	b.push_back(1);
	b.push_back(2);
	b.push_back(3);

	ExpectTrue(
		AttributeDbIdentity::SortedValueTagIdsEqual(a, b),
		"equal sets ignore order");

	std::vector<int> c;
	c.push_back(1);
	c.push_back(2);
	ExpectTrue(
		!AttributeDbIdentity::SortedValueTagIdsEqual(a, c),
		"different sizes are not equal");

	std::vector<int> emptyLeft;
	std::vector<int> emptyRight;
	ExpectTrue(
		AttributeDbIdentity::SortedValueTagIdsEqual(emptyLeft, emptyRight),
		"empty sets are equal");
}

void TestFindDistinctSameNameDifferentValues()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDatabase = NULL;
	int               nGreenId  = 0;
	int               nBlackId  = 0;

	ExpectTrue(
		sqlite3_open(sPath.c_str(), &pDatabase) == SQLITE_OK,
		"open temp db for distinct values");
	ExpectTrue(CreateSchema(pDatabase), "create schema for distinct values");

	std::vector<int> greenVals;
	greenVals.push_back(kValueTagIdGreen);
	std::vector<int> blackVals;
	blackVals.push_back(kValueTagIdBlack);

	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdHairColor, greenVals, &nGreenId),
		"insert hair_color:green");
	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdHairColor, blackVals, &nBlackId),
		"insert hair_color:black");
	ExpectTrue(nGreenId != nBlackId, "green and black got distinct attribute ids");

	int nFound = 0;
	ExpectTrue(
		AttributeDbIdentity::FindAttributeIdByNameAndValues(
			pDatabase, kNameTagIdHairColor, greenVals, &nFound),
		"find green by name+values");
	ExpectEqInt(nFound, nGreenId, "found green id");

	ExpectTrue(
		AttributeDbIdentity::FindAttributeIdByNameAndValues(
			pDatabase, kNameTagIdHairColor, blackVals, &nFound),
		"find black by name+values");
	ExpectEqInt(nFound, nBlackId, "found black id");

	sqlite3_close(pDatabase);
	std::remove(sPath.c_str());
}

void TestFindEntityNameAttributesDoNotCollapse()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDatabase = NULL;
	int               nLainId   = 0;
	int               nReiId    = 0;

	ExpectTrue(
		sqlite3_open(sPath.c_str(), &pDatabase) == SQLITE_OK,
		"open temp db for entity names");
	ExpectTrue(CreateSchema(pDatabase), "create schema for entity names");

	std::vector<int> lainVals;
	lainVals.push_back(kValueTagIdLain);
	std::vector<int> reiVals;
	reiVals.push_back(kValueTagIdRei);

	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdEntityName, lainVals, &nLainId),
		"insert name:Lain");
	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdEntityName, reiVals, &nReiId),
		"insert name:Rei");
	ExpectTrue(nLainId != nReiId, "Lain and Rei got distinct attribute ids");

	int nFound = 0;
	ExpectTrue(
		AttributeDbIdentity::FindAttributeIdByNameAndValues(
			pDatabase, kNameTagIdEntityName, reiVals, &nFound),
		"find Rei without collapsing to Lain");
	ExpectEqInt(nFound, nReiId, "found Rei id");
	ExpectTrue(nFound != nLainId, "Rei lookup did not return Lain id");

	sqlite3_close(pDatabase);
	std::remove(sPath.c_str());
}

void TestReuseIdenticalNameAndValues()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDatabase = NULL;
	int               nFirstId  = 0;

	ExpectTrue(
		sqlite3_open(sPath.c_str(), &pDatabase) == SQLITE_OK,
		"open temp db for reuse");
	ExpectTrue(CreateSchema(pDatabase), "create schema for reuse");

	std::vector<int> vals;
	vals.push_back(kValueTagIdGreen);
	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdHairColor, vals, &nFirstId),
		"insert first hair_color:green");

	int nFound = 0;
	ExpectTrue(
		AttributeDbIdentity::FindAttributeIdByNameAndValues(
			pDatabase, kNameTagIdHairColor, vals, &nFound),
		"identical name+values is found");
	ExpectEqInt(nFound, nFirstId, "reuse returns original id");

	std::vector<int> missing;
	missing.push_back(kValueTagIdBlack);
	ExpectTrue(
		!AttributeDbIdentity::FindAttributeIdByNameAndValues(
			pDatabase, kNameTagIdHairColor, missing, &nFound),
		"different values are not found as the green row");

	sqlite3_close(pDatabase);
	std::remove(sPath.c_str());
}

void TestEmptyValueSetMatch()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3*          pDatabase = NULL;
	int               nEmptyId  = 0;

	ExpectTrue(
		sqlite3_open(sPath.c_str(), &pDatabase) == SQLITE_OK,
		"open temp db for empty values");
	ExpectTrue(CreateSchema(pDatabase), "create schema for empty values");

	std::vector<int> emptyVals;
	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdHairColor, emptyVals, &nEmptyId),
		"insert attribute with no values");

	std::vector<int> withValue;
	withValue.push_back(kValueTagIdGreen);
	int nWithValueId = 0;
	ExpectTrue(
		InsertAttribute(pDatabase, kNameTagIdHairColor, withValue, &nWithValueId),
		"insert attribute with a value under same name");

	int nFound = 0;
	ExpectTrue(
		AttributeDbIdentity::FindAttributeIdByNameAndValues(
			pDatabase, kNameTagIdHairColor, emptyVals, &nFound),
		"empty value set matches empty attribute");
	ExpectEqInt(nFound, nEmptyId, "empty match id");

	sqlite3_close(pDatabase);
	std::remove(sPath.c_str());
}

} /* anonymous namespace */

int RunAttributeDbIdentityTests()
{
	g_nFailures = 0;
	std::srand(static_cast<unsigned>(std::time(NULL)));

	TestSortedValueTagIdsEqual();
	TestFindDistinctSameNameDifferentValues();
	TestFindEntityNameAttributesDoNotCollapse();
	TestReuseIdenticalNameAndValues();
	TestEmptyValueSetMatch();

	if (0 != g_nFailures)
	{
		std::fprintf(
			stderr,
			"AttributeDbIdentityTest: %d failure(s)\n",
			g_nFailures);
	}
	else
	{
		std::printf("AttributeDbIdentityTest: all tests passed\n");
	}
	return g_nFailures;
}
