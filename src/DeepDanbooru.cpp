#define _CRT_SECURE_NO_WARNINGS
#include "DeepDanbooru.h"

#include "DeepDanbooruConfig.h"
#include "Top.h"

#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <direct.h>
#include <fstream>
#include <sstream>

#include <wx/app.h>
#include <wx/log.h>
#include <wx/string.h>
#include <wx/thread.h>
#include <wx/utils.h>

#include "sqlite3.h"

using namespace std;

#define DEEPDANBOORU_TAG_FILE_BUFFER 512
#define DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN 2

namespace {

std::string JoinPath(const std::string& a, const std::string& b)
{
	if (a.empty())
	{
		return b;
	}
	const char c = a[a.size() - 1];
	if (c == '\\' || c == '/')
	{
		return a + b;
	}
	return a + PATH_DELIMITOR + b;
}

std::string QuotePathForCmd(const std::string& sPath)
{
	std::string sQuoted = "\"";
	for (size_t i = 0; i < sPath.size(); ++i)
	{
		if ('\"' == sPath[i])
		{
			sQuoted += "\"\"";
		}
		else
		{
			sQuoted += sPath[i];
		}
	}
	sQuoted += "\"";
	return sQuoted;
}

long RunCommandCaptureStdoutLinesHidden(const std::string& command, wxArrayString& outLines)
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

std::string BuildDeepDanbooruCommandPrefix()
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	std::ostringstream oss;
	oss << "CD /D " << QuotePathForCmd(cfg.RootDir()) << " && "
		<< QuotePathForCmd(cfg.PythonPath()) << " -m deepdanbooru ";
	return oss.str();
}

std::string BuildTagStringForFile(PFile pFile)
{
	string sAllTags;
	const vector<PTag>& rFileTags = pFile->getTags();
	const int nNumTags = (int)rFileTags.size();
	for (int i = 0; i < nNumTags; i++)
	{
		if (NULL == rFileTags[i])
		{
			continue;
		}
		if (!sAllTags.empty())
		{
			sAllTags += " ";
		}
		sAllTags += rFileTags[i]->getName();
	}
	return sAllTags;
}

float ParseScoreToken(const std::string& sToken)
{
	return static_cast<float>(atof(sToken.c_str()));
}

bool ParseEvaluateLine(const std::string& sLine, DeepDanbooruTagSuggestion& outSuggestion)
{
	const size_t nOpen = sLine.find('(');
	const size_t nClose = sLine.find(')');
	if (nOpen == string::npos || nClose == string::npos || nClose <= nOpen + 1)
	{
		return false;
	}

	const string sScore = sLine.substr(nOpen + 1, nClose - nOpen - 1);
	string sTag = sLine.substr(nClose + 1);
	while (!sTag.empty() && isspace(static_cast<unsigned char>(sTag[0])))
	{
		sTag.erase(0, 1);
	}
	if (sTag.empty())
	{
		return false;
	}

	outSuggestion.fScore = ParseScoreToken(sScore);
	outSuggestion.sTag = sTag;
	return true;
}

class InterrogateWorker : public wxThread
{
public:
	InterrogateWorker(PFile pFile, DeepDanbooruInterrogateCallback fnCallback)
		: wxThread(wxTHREAD_DETACHED),
		  m_pFile(pFile),
		  m_fnCallback(std::move(fnCallback))
	{
	}

	virtual ExitCode Entry() override
	{
		const vector<DeepDanbooruTagSuggestion> results =
			DeepDanbooruInterrogateImage(m_pFile);

		if (m_fnCallback)
		{
			wxTheApp->CallAfter([results, fn = m_fnCallback]() {
				fn(results);
			});
		}
		return static_cast<ExitCode>(0);
	}

private:
	PFile m_pFile;
	DeepDanbooruInterrogateCallback m_fnCallback;
};

} // namespace

CDeepDanbooruManager& CDeepDanbooruManager::instance()
{
	static CDeepDanbooruManager s;
	return s;
}

bool CDeepDanbooruManager::ContainsFile(PFile pFile) const
{
	if (NULL == pFile)
	{
		return false;
	}
	for (size_t i = 0; i < m_NewFiles.size(); ++i)
	{
		if (NULL != m_NewFiles[i]
			&& m_NewFiles[i]->GetFilePath() == pFile->GetFilePath())
		{
			return true;
		}
	}
	return false;
}

bool CDeepDanbooruManager::ContainsTag(PTag pTag) const
{
	if (NULL == pTag)
	{
		return false;
	}
	for (size_t i = 0; i < m_NewTags.size(); ++i)
	{
		if (NULL != m_NewTags[i]
			&& m_NewTags[i]->getName() == pTag->getName())
		{
			return true;
		}
	}
	return false;
}

void CDeepDanbooruManager::MarkFileDirty(PFile pFile)
{
	AddNewFile(pFile);
}

void CDeepDanbooruManager::AddNewFile(PFile pFile)
{
	if (NULL == pFile || ContainsFile(pFile))
	{
		return;
	}
	m_NewFiles.push_back(pFile);
}

void CDeepDanbooruManager::AddNewTag(PTag pTag)
{
	if (NULL == pTag || ContainsTag(pTag))
	{
		return;
	}
	m_NewTags.push_back(pTag);
}

vector<PFile>* CDeepDanbooruManager::GetNewFiles(void)
{
	return &m_NewFiles;
}

vector<PTag>* CDeepDanbooruManager::GetNewTags(void)
{
	return &m_NewTags;
}

int CDeepDanbooruManager::PendingFileCount(void) const
{
	return static_cast<int>(m_NewFiles.size());
}

int CDeepDanbooruManager::PendingTagCount(void) const
{
	return static_cast<int>(m_NewTags.size());
}

bool CDeepDanbooruManager::DoesTagExist(PTag pTag) const
{
	return DeepDanbooruDoesTagExist(pTag);
}

bool CDeepDanbooruManager::SyncAndTrain(void)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();

	for (size_t i = 0; i < m_NewFiles.size(); ++i)
	{
		PFile pFile = m_NewFiles[i];
		if (NULL == pFile)
		{
			continue;
		}
		if (!CopyFileToDeepDanbooruTrainingDirectory(pFile))
		{
			wxLogError(
				"Failed to copy file [%s] to DeepDanbooru training directory.",
				pFile->GetFilePath().c_str());
			continue;
		}
		DeepDanbooruAddFileToDatabase(pFile);
	}

	for (size_t i = 0; i < m_NewTags.size(); ++i)
	{
		DeepDanbooruAddTagToTagsTextFileIfNotExist(m_NewTags[i]);
	}

	m_NewFiles.clear();
	m_NewTags.clear();

	if (!DeepDanbooruExpandModel())
	{
		wxLogWarning("DeepDanbooru model expansion skipped or failed.");
	}

	return DeepDanbooruTrain();
}

bool DeepDanbooruDoesTagExist(Tag* pTag)
{
	if (NULL == pTag)
	{
		return false;
	}

	const string sTagsPath = DeepDanbooruConfig::instance().TagsFilePath();
	ifstream tagsFile(sTagsPath.c_str());
	if (!tagsFile)
	{
		return false;
	}

	string sLine;
	const string sNeedle = pTag->getName();
	while (getline(tagsFile, sLine))
	{
		if (sLine == sNeedle)
		{
			return true;
		}
	}
	return false;
}

void DeepDanbooruBackupTagsFileIfNeeded(void)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const string sTagsPath = cfg.TagsFilePath();
	const string sBackupPath = sTagsPath + ".model_backup";

	ifstream existingBackup(sBackupPath.c_str());
	if (existingBackup.good())
	{
		return;
	}

	ifstream tagsFile(sTagsPath.c_str());
	if (!tagsFile.good())
	{
		return;
	}

	ofstream backupFile(sBackupPath.c_str(), ios::binary);
	if (!backupFile.good())
	{
		return;
	}

	backupFile << tagsFile.rdbuf();
}

void DeepDanbooruAddTagtoTagsTextFile(PTag pTag)
{
	if (NULL == pTag)
	{
		return;
	}

	DeepDanbooruBackupTagsFileIfNeeded();

	const string sTagsPath = DeepDanbooruConfig::instance().TagsFilePath();
	FILE* pTagsFile = fopen(sTagsPath.c_str(), "a+");
	if (NULL == pTagsFile)
	{
		wxLogError("DeepDanbooru: Failed to open tags file [%s]", sTagsPath.c_str());
		return;
	}

	bool bNeedsNewline = false;
	if (fseek(pTagsFile, 0, SEEK_END) == 0)
	{
		const long nSize = ftell(pTagsFile);
		if (nSize > 0 && fseek(pTagsFile, -1L, SEEK_END) == 0)
		{
			const int nLast = fgetc(pTagsFile);
			if (EOF != nLast && '\n' != nLast)
			{
				bNeedsNewline = true;
			}
		}
	}

	if (bNeedsNewline)
	{
		fputc('\n', pTagsFile);
	}

	fprintf(pTagsFile, "%s\n", pTag->getName().c_str());
	fclose(pTagsFile);
}

void DeepDanbooruAddTagToTagsTextFileIfNotExist(PTag pTag)
{
	if (!DeepDanbooruDoesTagExist(pTag))
	{
		DeepDanbooruAddTagtoTagsTextFile(pTag);
	}
}

void DeepDanbooruAddFileToDatabase(PFile pFile)
{
	if (NULL == pFile)
	{
		return;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const string sFileName = pFile->GetBaseName();
	const string sMd5 = pFile->GetFileName();
	const string sAllTags = BuildTagStringForFile(pFile);
	const int nTagCount = (int)pFile->getTags().size();

	sqlite3* pDb = NULL;
	if (sqlite3_open(cfg.DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		wxLogError("DeepDanbooru: Failed to open database [%s]", cfg.DatabasePath().c_str());
		return;
	}

	const char* pszSelectSql = "SELECT id FROM posts WHERE md5 = ?;";
	sqlite3_stmt* pSelect = NULL;
	if (sqlite3_prepare_v2(pDb, pszSelectSql, -1, &pSelect, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return;
	}

	sqlite3_bind_text(pSelect, 1, sMd5.c_str(), -1, SQLITE_TRANSIENT);
	const bool bExists = (sqlite3_step(pSelect) == SQLITE_ROW);
	sqlite3_finalize(pSelect);

	const string sExt = sFileName.substr(sFileName.rfind(".") + 1);
	char szTagCount[32];
	snprintf(szTagCount, sizeof(szTagCount), "%d", nTagCount);

	if (bExists)
	{
		const char* pszUpdateSql =
			"UPDATE posts SET tag_string = ?, tag_count_general = ? WHERE md5 = ?;";
		sqlite3_stmt* pUpdate = NULL;
		if (sqlite3_prepare_v2(pDb, pszUpdateSql, -1, &pUpdate, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(pUpdate, 1, sAllTags.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pUpdate, 2, szTagCount, -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pUpdate, 3, sMd5.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_step(pUpdate);
		}
		sqlite3_finalize(pUpdate);
	}
	else
	{
		const char* pszInsertSql =
			"INSERT INTO posts (md5, file_ext, tag_string, tag_count_general) "
			"VALUES (?, ?, ?, ?);";
		sqlite3_stmt* pInsert = NULL;
		if (sqlite3_prepare_v2(pDb, pszInsertSql, -1, &pInsert, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(pInsert, 1, sMd5.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pInsert, 2, sExt.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pInsert, 3, sAllTags.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pInsert, 4, szTagCount, -1, SQLITE_TRANSIENT);
			sqlite3_step(pInsert);
		}
		sqlite3_finalize(pInsert);
	}

	sqlite3_close(pDb);
}

bool DeepDanbooruExpandModel(void)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	ostringstream oss;
	oss << BuildDeepDanbooruCommandPrefix()
		<< "expand-model "
		<< QuotePathForCmd(cfg.ProjectPath());

	wxArrayString dummy;
	if (RunCommandCaptureStdoutLinesHidden(oss.str(), dummy) < 0)
	{
		wxLogError("Failed to start DeepDanbooru expand-model process.");
		return false;
	}
	return true;
}

bool DeepDanbooruTrain(void)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	ostringstream oss;
	oss << BuildDeepDanbooruCommandPrefix()
		<< "train-project "
		<< QuotePathForCmd(cfg.ProjectPath());

	ifstream modelFile(cfg.ModelPath().c_str());
	if (modelFile.good())
	{
		oss << " --source-model " << QuotePathForCmd(cfg.ModelPath());
	}

	wxArrayString dummy;
	if (RunCommandCaptureStdoutLinesHidden(oss.str(), dummy) < 0)
	{
		wxLogError("Failed to start DeepDanbooru training process.");
		return false;
	}
	return true;
}

vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateImage(PFile pFile)
{
	vector<DeepDanbooruTagSuggestion> suggestions;
	if (NULL == pFile)
	{
		return suggestions;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	ostringstream oss;
	oss << BuildDeepDanbooruCommandPrefix()
		<< "evaluate "
		<< QuotePathForCmd(pFile->GetFilePath())
		<< " --project-path "
		<< QuotePathForCmd(cfg.ProjectPath())
		<< " --threshold 0.0";

	wxArrayString outLines;
	if (RunCommandCaptureStdoutLinesHidden(oss.str(), outLines) < 0)
	{
		wxLogError("Failed to start DeepDanbooru evaluate process.");
		return suggestions;
	}

	for (size_t nLine = 0; nLine < outLines.GetCount(); ++nLine)
	{
		const string sLine = string(outLines[nLine].utf8_str());
		DeepDanbooruTagSuggestion suggestion;
		if (!ParseEvaluateLine(sLine, suggestion))
		{
			continue;
		}

		const float fThreshold = cfg.ThresholdForTag(suggestion.sTag);
		if (suggestion.fScore >= fThreshold)
		{
			suggestions.push_back(suggestion);
		}
	}

	return suggestions;
}

wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file)
{
	wxArrayString tagsArray;
	const vector<DeepDanbooruTagSuggestion> suggestions = DeepDanbooruInterrogateImage(file);
	for (size_t i = 0; i < suggestions.size(); ++i)
	{
		tagsArray.Add(wxString(suggestions[i].sTag.c_str(), wxConvUTF8));
	}
	return tagsArray;
}

void DeepDanbooruInterrogateImageAsync(
	PFile pFile,
	DeepDanbooruInterrogateCallback fnCallback)
{
	if (NULL == pFile || !fnCallback)
	{
		return;
	}

	InterrogateWorker* pWorker = new InterrogateWorker(pFile, fnCallback);
	if (pWorker->Create() != wxTHREAD_NO_ERROR
		|| pWorker->Run() != wxTHREAD_NO_ERROR)
	{
		delete pWorker;
		fnCallback(DeepDanbooruInterrogateImage(pFile));
	}
}

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const string sFilePath = pFile->GetFilePath();
	const string sFileName = sFilePath.substr(sFilePath.rfind(PATH_DELIMITOR) + 1);

	char cszPrefix[DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN + 1] = { '\0' };
	strncpy_s(
		cszPrefix,
		sizeof(cszPrefix),
		sFileName.c_str(),
		(sFileName.size() >= DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN
			? DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN
			: sFileName.size()));

	const string sDestDir = JoinPath(cfg.ImagesDir(), string(cszPrefix));
	const string sDestPath = JoinPath(sDestDir, sFileName);

	ifstream existing(sDestPath.c_str());
	if (existing.good())
	{
		return true;
	}

#if defined(_WIN32)
	_mkdir(sDestDir.c_str());
#else
	mkdir(sDestDir.c_str(), 0755);
#endif

	ifstream src(sFilePath.c_str(), ios::binary);
	ofstream dst(sDestPath.c_str(), ios::binary);
	if (!src || !dst)
	{
		wxLogError("Failed to copy image to [%s]", sDestPath.c_str());
		return false;
	}

	dst << src.rdbuf();
	return true;
}
