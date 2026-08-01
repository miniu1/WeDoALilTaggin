#include "AttributeDbIdentity.h"

#include <algorithm>
#include <cstdio>

namespace AttributeDbIdentity
{

namespace
{

const int kSqlBindNameTagIdIndex     = 1;
const int kSqlBindAttributeIdIndex   = 1;
const int kSqlColumnAttributeIdIndex = 0;
const int kSqlColumnValueTagIdIndex  = 0;

void SortIdsInPlace(std::vector<int>& rIds)
{
	std::sort(rIds.begin(), rIds.end());
}

bool LoadValueTagIdsForAttribute(
	sqlite3*          pDatabase,
	int               nAttributeId,
	std::vector<int>& rOutValueTagIds)
{
	bool          bOk      = false;
	sqlite3_stmt* pSqlStmt = NULL;
	int           nSqlRet  = SQLITE_ERROR;

	rOutValueTagIds.clear();

	static const char szSelectValues[] =
		"SELECT value_tag_id FROM attribute_values WHERE attribute_id = ?;";

	if (NULL == pDatabase)
	{
		std::fprintf(stderr, "LoadValueTagIdsForAttribute: database is NULL\n");
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pDatabase, szSelectValues, -1, &pSqlStmt, NULL))
		!= SQLITE_OK)
	{
		std::fprintf(
			stderr,
			"LoadValueTagIdsForAttribute: prepare failed: %d\n",
			nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_bind_int(pSqlStmt, kSqlBindAttributeIdIndex, nAttributeId))
		!= SQLITE_OK)
	{
		std::fprintf(
			stderr,
			"LoadValueTagIdsForAttribute: bind failed: %d\n",
			nSqlRet);
	}
	else
	{
		bOk = true;
		while (SQLITE_ROW == (nSqlRet = sqlite3_step(pSqlStmt)))
		{
			rOutValueTagIds.push_back(
				sqlite3_column_int(pSqlStmt, kSqlColumnValueTagIdIndex));
		}
		if (SQLITE_DONE != nSqlRet)
		{
			std::fprintf(
				stderr,
				"LoadValueTagIdsForAttribute: step failed: %d\n",
				nSqlRet);
			bOk = false;
			rOutValueTagIds.clear();
		}
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}

	return bOk;
}

} /* anonymous namespace */

bool SortedValueTagIdsEqual(
	const std::vector<int>& rLeft,
	const std::vector<int>& rRight)
{
	std::vector<int> leftSorted  = rLeft;
	std::vector<int> rightSorted = rRight;
	SortIdsInPlace(leftSorted);
	SortIdsInPlace(rightSorted);
	return leftSorted == rightSorted;
}

bool FindAttributeIdByNameAndValues(
	sqlite3*                pDatabase,
	int                     nNameTagId,
	const std::vector<int>& rValueTagIds,
	int*                    pnOutAttributeId)
{
	bool          bFound   = false;
	sqlite3_stmt* pSqlStmt = NULL;
	int           nSqlRet  = SQLITE_ERROR;

	if (NULL == pnOutAttributeId)
	{
		std::fprintf(stderr, "FindAttributeIdByNameAndValues: out id is NULL\n");
	}
	else if (NULL == pDatabase)
	{
		std::fprintf(stderr, "FindAttributeIdByNameAndValues: database is NULL\n");
	}
	else
	{
		*pnOutAttributeId = 0;

		static const char szSelectAttrs[] =
			"SELECT id FROM attributes WHERE name_tag_id = ?;";

		if (
			(nSqlRet = sqlite3_prepare_v2(
				pDatabase, szSelectAttrs, -1, &pSqlStmt, NULL))
			!= SQLITE_OK)
		{
			std::fprintf(
				stderr,
				"FindAttributeIdByNameAndValues: prepare failed: %d\n",
				nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_int(
				pSqlStmt, kSqlBindNameTagIdIndex, nNameTagId))
			!= SQLITE_OK)
		{
			std::fprintf(
				stderr,
				"FindAttributeIdByNameAndValues: bind failed: %d\n",
				nSqlRet);
		}
		else
		{
			std::vector<int> expectedSorted = rValueTagIds;
			SortIdsInPlace(expectedSorted);

			while (SQLITE_ROW == (nSqlRet = sqlite3_step(pSqlStmt)))
			{
				const int        nCandidateId = sqlite3_column_int(
					pSqlStmt, kSqlColumnAttributeIdIndex);
				std::vector<int> candidateValues;

				if (!LoadValueTagIdsForAttribute(
						pDatabase, nCandidateId, candidateValues))
				{
					continue;
				}

				SortIdsInPlace(candidateValues);
				if (candidateValues == expectedSorted)
				{
					*pnOutAttributeId = nCandidateId;
					bFound            = true;
					break;
				}
			}

			if (!bFound && SQLITE_DONE != nSqlRet && SQLITE_ROW != nSqlRet)
			{
				std::fprintf(
					stderr,
					"FindAttributeIdByNameAndValues: step failed: %d\n",
					nSqlRet);
			}
		}
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}

	return bFound;
}

} /* namespace AttributeDbIdentity */
