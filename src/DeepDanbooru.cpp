#define _CRT_SECURE_NO_WARNINGS
#include "DeepDanbooru.h"

#include <cstdio>
#include <cstring>

#include "sqlite3.h"

using namespace std;

#define DEEPDANBOORU_TAG_FILE_BUFFER 128

CDeepDanbooruManager& CDeepDanbooruManager::instance()
{
	static CDeepDanbooruManager s;
	return s;
}

void CDeepDanbooruManager::AddNewFile(PFile pFile)
{
	(void)pFile;
}

void CDeepDanbooruManager::AddNewTag(PTag pTag)
{
	(void)pTag;
}

vector<PFile>* CDeepDanbooruManager::GetNewFiles(void) const
{
	return NULL;
}

vector<PTag>* CDeepDanbooruManager::GetNewTags(void) const
{
	return NULL;
}

bool CDeepDanbooruManager::DoesTagExist(PTag pTag) const
{
	(void)pTag;
	return false;
}

void CDeepDanbooruManager::Train(void)
{
}

bool DeepDanbooruDoesTagExist(Tag* pTag)
{
	bool bTagFound = false;

	if (NULL == pTag)
	{
		fprintf(stderr, "DeepDanbooru: Incoming tag is NULL\n");
	}
	else
	{
		// TODO: just use streams instead
		FILE* pDeepDanbooruTagsFile = fopen(DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH, "a+");
		if (pDeepDanbooruTagsFile == NULL)
		{
			fprintf(
				stderr,
				"DeepDanbooru: Failed to open file [%s] for appending!\n",
				DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
			);
		}
		else
		{
			char pszTagsBuffer[DEEPDANBOORU_TAG_FILE_BUFFER];
			// TODO: Could simply check if the tag exists in the program's list of tags, would have
			// to make sure that if a tag is added to this list then it was also added to the tags.txt
			// file.
			// Check to see if the new tags exist in the DeepDanbooru's tags.txt file
			while (fgets(pszTagsBuffer, sizeof(pszTagsBuffer), pDeepDanbooruTagsFile))
			{
				REMOVE_NEWLINE_FROM_END_OF_STR(pszTagsBuffer);
				if (strncmp(pszTagsBuffer, pTag->getName().c_str(), ARRAY_ELEMENT_COUNT(pszTagsBuffer)) == STRNCMP_MATCH_OK)
				{
					bTagFound = true;
					break;
				}
			}

			fclose(pDeepDanbooruTagsFile);
		}
	}

	return bTagFound;
}

void DeepDanbooruAddTagtoTagsTextFile(PTag pTag)
{
	if (NULL == pTag)
	{
		fprintf(stderr, "DeepDanbooru: Incoming tag is NULL\n");
		return;
	}

	FILE* pTagsFile = fopen(DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH, "a+");
	if (NULL == pTagsFile)
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to open file [%s] for appending!\n",
			DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
		);
		return;
	}

	/* If the file is non-empty and does not end with a newline, insert one
	   before appending the new tag line (one tag per line). */
	bool bNeedsNewline = false;

	if (fseek(pTagsFile, 0, SEEK_END) != 0)
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to seek in file [%s]\n",
			DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
		);
		fclose(pTagsFile);
		return;
	}

	const long nSize = ftell(pTagsFile);
	if (nSize < 0)
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to determine size of file [%s]\n",
			DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
		);
		fclose(pTagsFile);
		return;
	}

	if (nSize > 0)
	{
		if (fseek(pTagsFile, -1L, SEEK_END) != 0)
		{
			fprintf(
				stderr,
				"DeepDanbooru: Failed to seek in file [%s]\n",
				DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
			);
			fclose(pTagsFile);
			return;
		}

		const int nLast = fgetc(pTagsFile);
		if (EOF == nLast)
		{
			fprintf(
				stderr,
				"DeepDanbooru: Failed to read last byte of file [%s]\n",
				DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
			);
			fclose(pTagsFile);
			return;
		}

		if ('\n' != nLast)
		{
			bNeedsNewline = true;
		}
	}

	if (bNeedsNewline && EOF == fputc('\n', pTagsFile))
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to write newline to file [%s]\n",
			DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
		);
		fclose(pTagsFile);
		return;
	}

	if (fprintf(pTagsFile, "%s\n", pTag->getName().c_str()) < 0)
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to append tag to file [%s]\n",
			DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH
		);
		fclose(pTagsFile);
		return;
	}

	fclose(pTagsFile);
}

/**
 * Adds a new tag entry in the tags.txt file in the deepdanbooru project directory
 * WARNING: in doing so will change the dimension of the model for the project
 */
void DeepDanbooruAddTagToTagsTextFileIfNotExist(PTag pTag)
{
	if (!DeepDanbooruDoesTagExist(pTag))
	{
		DeepDanbooruAddTagtoTagsTextFile(pTag);
	}
}

void DeepDanbooruAddAllNewFilesToDatabase(const string& rNewFilesListFilePath)
{
	FILE* pNewFilesTextFile = POPEN(rNewFilesListFilePath.c_str(), "r");
	if (NULL == pNewFilesTextFile)
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to open file [%s] containing all new files\n",
			rNewFilesListFilePath.c_str()
		);
	}
	else
	{
		char pszFilePathBuffer[DEEPDANBOORU_TAG_FILE_BUFFER];
		while (fgets(pszFilePathBuffer, ARRAY_ELEMENT_COUNT(pszFilePathBuffer), pNewFilesTextFile))
		{

		}
		PCLOSE(pNewFilesTextFile);
	}
}

void DeepDanbooruAddFileToDatabase(PFile pFile)
{
	//       anymore. This will be done on some explicit action to train the CLIP model
	// Need to make sure that the tags added to the file here are also added to the DeepDanbooru database
	sqlite3* pDeepDanbooruDb = NULL;
	/* DeepDanbooru's `posts.md5` column is the bare stem (no extension).
	   `sFileName` (basename with extension) is kept around because the
	   INSERT branch below splits it again to populate `file_ext`. */
	const string sFileName     = pFile->GetBaseName();
	const string sFileNameOnly = pFile->GetFileName();
	const string sSqlStatement = "SELECT * FROM posts WHERE md5 = '" + sFileNameOnly + "';";
	struct sqlite3_stmt* pSelectStatement = NULL;
	int nRet = RET_OK;
	if (sqlite3_open(DEEPDANBOORU_DATABASE_FILEPATH, &pDeepDanbooruDb) != SQLITE_OK)
	{
		fprintf(
			stderr,
			"DeepDanbooru: Failed to open database file (%s)\n",
			DEEPDANBOORU_DATABASE_FILEPATH
		);
	}
	else if ((nRet = sqlite3_prepare_v2(pDeepDanbooruDb, sSqlStatement.c_str(), -1, &pSelectStatement, NULL)) != SQLITE_OK)
	{
		fprintf(stderr, "DeepDanbooru: Failed to prepare sql statement: %d\n", nRet);
	}
	else
	{
		// Concatenate all tags into a single string
		// This is needed because the deepdanbooru database
		// requires all tags to be entered as a single string,
		// delimited by spaces
		const vector<PTag>& rFileTags = pFile->getTags();
		string sAllNewTags = "";
		const int nNumTags = (int)rFileTags.size();
		for (int i = 0; i < nNumTags; i++)
		{
			sAllNewTags += rFileTags[i]->getName() +
				(i < (nNumTags - 1) ? + " " : "");
		}

		if (sqlite3_step(pSelectStatement) == SQLITE_ROW)
		{
			const string sUpdateStatement = "UPDATE posts "
				"SET tag_string = tag_string + ' " + sAllNewTags
				 + "' WHERE md5 = '" + sFileNameOnly + "';";
			fprintf(stderr, "DeepDanbooru: Record found\n");
			sqlite3_exec(
				pDeepDanbooruDb,
				sUpdateStatement.c_str(),
				NULL,
				NULL,
				NULL
			);
		}
		else
		{
			fprintf(stderr, "DeepDanbooru: Record not found\n");
			sqlite3_reset(pSelectStatement);

			const string sFileExtOnly = sFileName.substr(
				sFileName.rfind(".") + 1
			);
			const string sInsertStatement = "INSERT INTO posts "
				"(md5, file_ext, tag_string, tag_count_general) VALUES "
				"('" + sFileNameOnly + "', '" + sFileExtOnly + "', '" +
				sAllNewTags + "', '1');";
			sqlite3_exec(
				pDeepDanbooruDb,
				sInsertStatement.c_str(),
				NULL,
				NULL,
				NULL
			);
		}
	}

	sqlite3_finalize(pSelectStatement);

	if (NULL != pDeepDanbooruDb)
	{
		sqlite3_close(pDeepDanbooruDb);
	}
}
