#include "FakeTagStore.h"
#include "TemporalAnnotation.h"
#include "TemporalTimeFormat.h"

#include "sqlite3.h"

#include <cstdio>
#include <string>
#include <vector>

namespace
{

int g_nFailures = 0;

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void ExpectEqI64(int64_t nActual, int64_t nExpected, const char* pszMessage)
{
	if (nActual != nExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %lld, got %lld)\n",
			pszMessage,
			static_cast<long long>(nExpected),
			static_cast<long long>(nActual));
	}
}

void TestValidRange()
{
	ExpectTrue(TemporalAnnotation::IsValidRange(0, 0), "zero-length span is valid");
	ExpectTrue(TemporalAnnotation::IsValidRange(100, 200), "ordered range is valid");
	ExpectTrue(!TemporalAnnotation::IsValidRange(-1, 10), "negative start is invalid");
	ExpectTrue(!TemporalAnnotation::IsValidRange(50, 40), "end before start is invalid");
}

void TestClockFormatAndParse()
{
	ExpectTrue(
		TemporalTimeFormat::FormatClock(0) == "0:00",
		"zero formats as 0:00");
	ExpectTrue(
		TemporalTimeFormat::FormatClock(65000) == "1:05",
		"65000 ms formats as 1:05");
	ExpectTrue(
		TemporalTimeFormat::FormatClock(3661000) == "1:01:01",
		"hour formats with h:mm:ss");

	int64_t nMs = 0;
	ExpectTrue(TemporalTimeFormat::ParseClockOrMs("1:05", &nMs), "parse m:ss");
	ExpectEqI64(nMs, 65000, "parsed 1:05");
	ExpectTrue(TemporalTimeFormat::ParseClockOrMs("9000", &nMs), "parse plain ms");
	ExpectEqI64(nMs, 9000, "parsed plain ms");
	ExpectTrue(
		!TemporalTimeFormat::ParseClockOrMs("bad", &nMs),
		"reject non-numeric");
}

void TestFakeStoreSpanApis()
{
	CFakeTagStore fake;
	ITagStore* const pStore = &fake;
	std::vector<CFileTagSpan> tagSpans;
	std::vector<CFileEntitySpan> entitySpans;

	ExpectTrue(pStore->LoadFileTagSpans(NULL, tagSpans), "fake LoadFileTagSpans ok");
	ExpectTrue(tagSpans.empty(), "fake LoadFileTagSpans empty");
	ExpectTrue(pStore->LoadFileEntitySpans(NULL, entitySpans), "fake LoadFileEntitySpans ok");
	ExpectTrue(!pStore->LoadFileDurationMs(NULL, NULL), "fake LoadFileDurationMs fails without out");
}

std::string MakeTempDbPath()
{
	char szPath[L_tmpnam];
	ExpectTrue(NULL != std::tmpnam(szPath), "tmpnam for span db");
	return std::string(szPath) + ".span.db";
}

bool ExecSql(sqlite3* pDatabase, const char* pszSql)
{
	char* pszErr = NULL;
	const int nRet = sqlite3_exec(pDatabase, pszSql, NULL, NULL, &pszErr);
	if (SQLITE_OK != nRet)
	{
		std::fprintf(
			stderr,
			"SQL error: %s\n",
			(NULL != pszErr) ? pszErr : "unknown");
		if (NULL != pszErr)
		{
			sqlite3_free(pszErr);
		}
	}
	return SQLITE_OK == nRet;
}

void TestSpanSidecarSchemaAndCrud()
{
	const std::string sPath = MakeTempDbPath();
	sqlite3* pDatabase = NULL;
	ExpectTrue(sqlite3_open(sPath.c_str(), &pDatabase) == SQLITE_OK, "open span temp db");

	ExpectTrue(
		ExecSql(
			pDatabase,
			"CREATE TABLE files (id INTEGER PRIMARY KEY, filepath TEXT);"
			"CREATE TABLE tags (id INTEGER PRIMARY KEY, name TEXT);"
			"CREATE TABLE entities (id INTEGER PRIMARY KEY);"
			"CREATE TABLE file_media_meta ("
			"  file_id INTEGER NOT NULL PRIMARY KEY,"
			"  duration_ms INTEGER,"
			"  FOREIGN KEY (file_id) REFERENCES files(id));"
			"CREATE TABLE file_tag_spans ("
			"  id INTEGER PRIMARY KEY AUTOINCREMENT,"
			"  file_id INTEGER NOT NULL,"
			"  tag_id INTEGER NOT NULL,"
			"  start_ms INTEGER NOT NULL,"
			"  end_ms INTEGER NOT NULL,"
			"  CHECK (start_ms >= 0 AND end_ms >= start_ms),"
			"  FOREIGN KEY (file_id) REFERENCES files(id),"
			"  FOREIGN KEY (tag_id) REFERENCES tags(id));"
			"CREATE TABLE file_entity_spans ("
			"  id INTEGER PRIMARY KEY AUTOINCREMENT,"
			"  file_id INTEGER NOT NULL,"
			"  entity_id INTEGER NOT NULL,"
			"  start_ms INTEGER NOT NULL,"
			"  end_ms INTEGER NOT NULL,"
			"  CHECK (start_ms >= 0 AND end_ms >= start_ms),"
			"  FOREIGN KEY (file_id) REFERENCES files(id),"
			"  FOREIGN KEY (entity_id) REFERENCES entities(id));"
			"INSERT INTO files (id, filepath) VALUES (1, 'clip.mp4');"
			"INSERT INTO tags (id, name) VALUES (10, 'cartwheel');"
			"INSERT INTO entities (id) VALUES (20);"),
		"create span schema + seed");

	ExpectTrue(
		ExecSql(
			pDatabase,
			"INSERT INTO file_media_meta (file_id, duration_ms) VALUES (1, 120000);"
			"INSERT INTO file_tag_spans (file_id, tag_id, start_ms, end_ms) "
			"VALUES (1, 10, 1000, 4000);"
			"INSERT INTO file_tag_spans (file_id, tag_id, start_ms, end_ms) "
			"VALUES (1, 10, 8000, 9000);"
			"INSERT INTO file_entity_spans (file_id, entity_id, start_ms, end_ms) "
			"VALUES (1, 20, 2000, 5000);"),
		"insert multi-span rows");

	sqlite3_stmt* pStmt = NULL;
	ExpectTrue(
		sqlite3_prepare_v2(
			pDatabase,
			"SELECT COUNT(*) FROM file_tag_spans WHERE file_id = 1 AND tag_id = 10;",
			-1,
			&pStmt,
			NULL) == SQLITE_OK,
		"prepare tag span count");
	ExpectTrue(sqlite3_step(pStmt) == SQLITE_ROW, "step tag span count");
	ExpectEqI64(sqlite3_column_int64(pStmt, 0), 2, "two spans for same tag");
	sqlite3_finalize(pStmt);

	ExpectTrue(
		!ExecSql(
			pDatabase,
			"INSERT INTO file_tag_spans (file_id, tag_id, start_ms, end_ms) "
			"VALUES (1, 10, 50, 40);"),
		"CHECK rejects inverted range");

	ExpectTrue(
		ExecSql(pDatabase, "DELETE FROM file_tag_spans WHERE file_id = 1;"),
		"delete tag spans for file");
	ExpectTrue(
		sqlite3_prepare_v2(
			pDatabase,
			"SELECT COUNT(*) FROM file_tag_spans;",
			-1,
			&pStmt,
			NULL) == SQLITE_OK,
		"prepare empty count");
	ExpectTrue(sqlite3_step(pStmt) == SQLITE_ROW, "step empty count");
	ExpectEqI64(sqlite3_column_int64(pStmt, 0), 0, "spans cleared");
	sqlite3_finalize(pStmt);

	sqlite3_close(pDatabase);
	std::remove(sPath.c_str());
}

} /* anonymous namespace */

int RunTemporalSpanTests()
{
	g_nFailures = 0;
	TestValidRange();
	TestClockFormatAndParse();
	TestFakeStoreSpanApis();
	TestSpanSidecarSchemaAndCrud();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "TemporalSpanTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("TemporalSpanTest: all passed\n");
	}
	return g_nFailures;
}
