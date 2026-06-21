#define _CRT_SECURE_NO_WARNINGS
#include "DeepDanbooru.h"

#include <cstdio>
#include <cstring>
#include <cerrno>
#include <direct.h>
#include <fstream>

#include <wx/string.h>
#include <wx/utils.h>
#include <wx/log.h>

#include "sqlite3.h"

using namespace std;

#define DEEPDANBOORU_TAG_FILE_BUFFER 128

#define PYTHON_PATH "G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe"

#define DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN 2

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
	/* All user-controlled values (file name, extension, tag names) are bound
	   via sqlite3_bind_*() rather than concatenated into the SQL text, so a
	   name/tag containing a quote cannot break out of a literal or inject
	   additional statements. */
	const char* const pszSelectSql = "SELECT * FROM posts WHERE md5 = ?;";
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
	else if ((nRet = sqlite3_prepare_v2(pDeepDanbooruDb, pszSelectSql, -1, &pSelectStatement, NULL)) != SQLITE_OK)
	{
		fprintf(stderr, "DeepDanbooru: Failed to prepare sql statement: %d\n", nRet);
	}
	else
	{
		sqlite3_bind_text(pSelectStatement, 1, sFileNameOnly.c_str(), -1, SQLITE_TRANSIENT);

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
				(i < (nNumTags - 1) ? " " : "");
		}

		if (sqlite3_step(pSelectStatement) == SQLITE_ROW)
		{
			/* Preserves the original tag_string + <value> expression; only
			   the appended value and the md5 filter are bound. */
			const char* const pszUpdateSql =
				"UPDATE posts SET tag_string = tag_string + ? WHERE md5 = ?;";
			struct sqlite3_stmt* pUpdateStatement = NULL;
			if (sqlite3_prepare_v2(pDeepDanbooruDb, pszUpdateSql, -1, &pUpdateStatement, NULL) == SQLITE_OK)
			{
				const string sTagValue = " " + sAllNewTags;
				sqlite3_bind_text(pUpdateStatement, 1, sTagValue.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pUpdateStatement, 2, sFileNameOnly.c_str(), -1, SQLITE_TRANSIENT);
				fprintf(stderr, "DeepDanbooru: Record found\n");
				sqlite3_step(pUpdateStatement);
			}
			else
			{
				fprintf(stderr, "DeepDanbooru: Failed to prepare update statement\n");
			}
			sqlite3_finalize(pUpdateStatement);
		}
		else
		{
			fprintf(stderr, "DeepDanbooru: Record not found\n");
			sqlite3_reset(pSelectStatement);

			const string sFileExtOnly = sFileName.substr(
				sFileName.rfind(".") + 1
			);
			const char* const pszInsertSql =
				"INSERT INTO posts "
				"(md5, file_ext, tag_string, tag_count_general) VALUES "
				"(?, ?, ?, '1');";
			struct sqlite3_stmt* pInsertStatement = NULL;
			if (sqlite3_prepare_v2(pDeepDanbooruDb, pszInsertSql, -1, &pInsertStatement, NULL) == SQLITE_OK)
			{
				sqlite3_bind_text(pInsertStatement, 1, sFileNameOnly.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pInsertStatement, 2, sFileExtOnly.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pInsertStatement, 3, sAllNewTags.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_step(pInsertStatement);
			}
			else
			{
				fprintf(stderr, "DeepDanbooru: Failed to prepare insert statement\n");
			}
			sqlite3_finalize(pInsertStatement);
		}
	}

	sqlite3_finalize(pSelectStatement);

	if (NULL != pDeepDanbooruDb)
	{
		sqlite3_close(pDeepDanbooruDb);
	}
}

/* Runs a shell one-liner, captures stdout (line-wise), and avoids flashing a
   console on Windows (unlike _popen).

   On Windows, wxExecute uses CreateProcess, which does not run through the
   shell, so a line starting with "CD" or using "&&" is invalid (the first
   token must be a real .exe), producing Win32 error 2. The legacy _popen
   path used cmd.exe implicitly; we run "cmd.exe /C \"...\"" with inner quotes
   doubled per cmd rules. */
static long RunCommandCaptureStdoutLinesHidden(const std::string& command, wxArrayString& outLines)
{
	wxString inner(command.c_str(), wxMBConvUTF8());
#if defined(_WIN32)
	wxString safe = inner;
	safe.Replace(wxS("\""), wxS("\"\""));
	const wxString wxCmd = wxString(wxS("cmd.exe /C \"")) + safe + wxS("\"");
	return wxExecute(wxCmd, outLines, wxEXEC_HIDE_CONSOLE);
#else
	return wxExecute(inner, outLines, wxEXEC_HIDE_CONSOLE);
#endif
}

bool DeepDanbooruTrain(void)
{
	const std::string sCommand =
		// In order to use DeepDanbooru without weird problems, must CD to its directory first
		"CD /D " DEEPDANBOORU_ROOT_DIR " && "
		// Python interpreter
		PYTHON_PATH " "
		// Python interpreter flags
		"-m "
		// DeepDanbooru module to execute
		"deepdanbooru "
		// DeepDanbooru command to execute
		"train-project " 
		// Command arguments
		DEEPDANBOORU_PROJECT_NAME;

	wxArrayString dummy;
	const long nRc = RunCommandCaptureStdoutLinesHidden(sCommand, dummy);
	if (nRc < 0)
	{
		wxLogError("Failed to start DeepDanbooru training process.");
		return false;
	}
	return true;
}

wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file)
{
	// Gather list of suggested tags from CLIP
	wxArrayString tagsArray;
	std::string interrogatedTags   = "";
	std::string interrogatedTag    = "";
	std::string interrogatedTagConfidence = "";
	std::string temp;

	const std::string command =
		// In order to use DeepDanbooru without weird problems, must CD to its directory first
		"CD /D " DEEPDANBOORU_ROOT_DIR " && "
		// Python interpreter
		PYTHON_PATH " "
		// Python interpreter flags
		"-m "
		// DeepDanbooru module to execute
		"deepdanbooru "
		// DeepDanbooru command to execute
		"evaluate " +
		// Command arguments
		// Path to image file
		file->GetFilePath() + " " +
		// Path to project
		"--project-path " DEEPDANBOORU_PROJECT_NAME " "
		"--allow-folder";

	wxArrayString outLines;
	if (RunCommandCaptureStdoutLinesHidden(command, outLines) < 0)
	{
		wxLogError("Failed to start DeepDanbooru to interrogate image.");
		return tagsArray;
	}

	/* Match previous fgets/ pipe behaviour: ignore the first 4 output lines. */
	for (size_t nLine = 4; nLine < outLines.GetCount(); nLine++)
	{
		temp = std::string(outLines[nLine].utf8_str());
		if (temp.empty())
		{
			continue;
		}
		interrogatedTag = temp.substr(temp.find(")") + 2);
		interrogatedTags += interrogatedTag;
		// TODO: Want to create an explict association between a file's tag and its confidence value
		// TODO: trim whitespace and then convert to float
		// TODO: move this over to tag creation
		interrogatedTagConfidence = temp.substr(temp.find("(") + 1, temp.find(")") - 1);
		tagsArray.Add(wxString(interrogatedTag.c_str(), wxMBConvUTF8()));
	}
	wxString newStr(interrogatedTags);
	wxLogMessage("interrogation results: %s", newStr);

	return tagsArray;
}

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile)
{
	bool bRet = false;
	// Check to see if the file needs to be added to the DeepDanbooru database images directory
	// Take the first two letters of the filename
	char cszTwoLetterPrefix[DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN + 1] = { '\0' };
	const std::string sFilePath = pFile->GetFilePath();
	const std::string sFileName = sFilePath.substr(sFilePath.rfind(PATH_DELIMITOR) + 1);

	// This will only copy, at most, the first 2 characters of the filename into a temporary buffer
	strncpy_s(
		cszTwoLetterPrefix, 
		sizeof(cszTwoLetterPrefix), 
		sFileName.c_str(),
		(sFileName.size() >= DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN ? DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN : sFileName.size())
	);

	std::string sDeepDanbooruImageFilePath = "C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\images\\" + 
		std::string(cszTwoLetterPrefix) + "\\" + sFileName;
	FILE* pDeepDanbooruImageFile = fopen(sDeepDanbooruImageFilePath.c_str(), "r");
	if (NULL == pDeepDanbooruImageFile)
	{
		// Need to copy the image over to the DeepDanbooru project directory then
		std::ifstream src(sFilePath, std::ios::binary);

		// This seems like windows specific code
		// TODO: make linux code for this as well
		if (_mkdir(
			sDeepDanbooruImageFilePath.substr(
				0, sDeepDanbooruImageFilePath.rfind(PATH_DELIMITOR)
			).c_str())
		)
		{
			switch (errno)
			{
				case ENOENT:
					wxLogError(
						"Failed to create directory for file [%s]", 
						sDeepDanbooruImageFilePath
					);
					break;

				case EEXIST:
					bRet = true;

				default:
					break;
			}
		}
		
		{
			std::ofstream dst(sDeepDanbooruImageFilePath, std::ios::binary);
			if (!dst)
			{
				wxLogError("Failed to open output stream for file %s", sDeepDanbooruImageFilePath);
			}
			else
			{
				dst << src.rdbuf();
				bRet = true;
			}
			
		}
		
	}
	else
	{
		fclose(pDeepDanbooruImageFile);
		bRet = true;
	}

	return bRet;
}

// DEPRECATED: Use DeepDanbooruInterrogateCLIPOnImage instead
wxArrayString InterrogateCLIPOnImage(PFile file)
{
	// Gather list of suggested tags from CLIP
	wxArrayString tagsArray;
	std::string interrogatedTags = "";
	std::string interrogatedTag = "";
	std::string interrogatedTagConfidence = "";
	std::string temp;

	const std::string command =
		// Python interpreter
		"G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe "
		// Python source file to execute
		"C:\\Users\\nil\\PycharmProjects\\ai_adven\\clip_interrogator.py "
		// Program arguments
		"--action interrogate --image_path " +
		// Path to image file
		file->GetFilePath();

	wxArrayString outLines;
	if (RunCommandCaptureStdoutLinesHidden(command, outLines) < 0)
	{
		wxLogError("Failed to start CLIP interrogator for image.");
		return tagsArray;
	}

	for (size_t nLine = 0; nLine < outLines.GetCount(); nLine++)
	{
		temp = std::string(outLines[nLine].utf8_str());
		interrogatedTag = temp.substr(0, temp.find(" |"));
		interrogatedTags += temp.substr(0, temp.find(" |"));
		// TODO: Want to create an explict association between a file's tag and its confidence value
		// TODO: trim whitespace and then convert to float
		// TODO: move this over to tag creation
		interrogatedTagConfidence = temp.substr(temp.find("|"), temp.size());
		tagsArray.Add(wxString(interrogatedTag.c_str(), wxMBConvUTF8()));
	}
	wxString newStr(interrogatedTags);
	wxLogMessage("interrogation results: %s", newStr);

	return tagsArray;
}
