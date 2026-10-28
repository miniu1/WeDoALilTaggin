#include "DeepDanbooru.h"

#include "Ai/AiThreadSafety.h"
#include "Ai/AiTypeAdapters.h"
#include "Ai/CAiManager.h"
#include "Ai/SpatialCamJson.h"
#include "BufferSizes.h"
#include "DeepDanbooruConfig.h"
#include "HistoryManager.h"
#include "Models/TagNamePrefixIndex.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"
#include "Top.h"
#include "UiIds.h"
#include "Util.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <direct.h>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <vector>

#include <wx/app.h>
#include <wx/arrstr.h>
#include <wx/datetime.h>
#include <wx/file.h>
#include <wx/fileconf.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/string.h>
#include <wx/thread.h>
#include <wx/utils.h>

#if defined(_WIN32)
#include <windows.h>
#endif

#include "sqlite3.h"
#include "logging/Logging.h"

using namespace std;

namespace {

const wxChar* const SETTINGS_PATH   = wxT("settings.ini");
const wxChar* const PENDING_GROUP   = wxT("deepdanbooru_pending");
const wxChar* const KEY_FILE_COUNT  = wxT("file_count");
const wxChar* const KEY_TAG_COUNT   = wxT("tag_count");

PFile FindFileByPath(const string& sPath)
{
	if (sPath.empty())
	{
		return NULL;
	}
	const vector<PFile>& rFiles = TagManager::instance().files();
	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		if (NULL != rFiles[i] && rFiles[i]->GetFilePath() == sPath)
		{
			return rFiles[i];
		}
	}
	return NULL;
}

PTag FindTagByName(const string& sName)
{
	return TagManager::instance().GetTagByName(sName);
}

bool ContainsPendingFilePath(const vector<PFile>& rFiles, const string& sPath)
{
	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		if (NULL != rFiles[i] && rFiles[i]->GetFilePath() == sPath)
		{
			return true;
		}
	}
	return false;
}

bool ContainsPendingTagName(const vector<PTag>& rTags, const string& sName)
{
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags[i] && rTags[i]->getName() == sName)
		{
			return true;
		}
	}
	return false;
}

void TrimTagLineEnding(string& sLine)
{
	while (!sLine.empty()
		&& ('\r' == sLine.back() || ' ' == sLine.back() || '\t' == sLine.back()))
	{
		sLine.pop_back();
	}
}

bool EnsureTrainingDatabaseSchema(sqlite3* pDb)
{
	if (NULL == pDb)
	{
		return false;
	}

	const char* pszCreateSql =
		"CREATE TABLE IF NOT EXISTS posts ("
		"id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"
		"md5 TEXT,"
		"file_ext TEXT,"
		"tag_string TEXT,"
		"tag_count_general INTEGER);";
	char* pszErr = NULL;
	const int nRc = sqlite3_exec(pDb, pszCreateSql, NULL, NULL, &pszErr);
	if (SQLITE_OK != nRc)
	{
		if (NULL != pszErr)
		{
			LOGERR(
				"DeepDanbooru: Failed to create training database schema: %s",
				pszErr);
			sqlite3_free(pszErr);
		}
		return false;
	}
	return true;
}

int CountTagsInTagsFile(const string& sTagsPath)
{
	ifstream tagsFile(sTagsPath.c_str());
	if (!tagsFile)
	{
		return 0;
	}

	int nCount = 0;
	string sLine;
	while (getline(tagsFile, sLine))
	{
		TrimTagLineEnding(sLine);
		if (!sLine.empty())
		{
			++nCount;
		}
	}
	return nCount;
}

bool TagNameExistsInTagsFile(const string& sName)
{
	if (sName.empty())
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
	while (getline(tagsFile, sLine))
	{
		TrimTagLineEnding(sLine);
		if (sLine == sName)
		{
			return true;
		}
	}
	return false;
}

bool TagIsUsedOnAnyFile(PTag pTag)
{
	if (NULL == pTag)
	{
		return false;
	}

	const string& sName = pTag->getName();
	const vector<PFile>& rFiles = TagManager::instance().files();
	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		PFile pFile = rFiles[i];
		if (NULL == pFile)
		{
			continue;
		}
		const vector<PTag>& rTags = pFile->getTags();
		for (size_t j = 0; j < rTags.size(); ++j)
		{
			if (NULL != rTags[j] && rTags[j]->getName() == sName)
			{
				return true;
			}
		}
	}
	return false;
}

bool FilePointerIsRegistered(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	const vector<PFile>& rFiles = TagManager::instance().files();
	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		if (rFiles[i] == pFile)
		{
			return true;
		}
	}
	return false;
}

void LoadPendingLinesFromFile(
	const char* pszPath,
	vector<string>& outLines)
{
	ifstream in(pszPath);
	if (!in)
	{
		return;
	}
	string sLine;
	while (getline(in, sLine))
	{
		TrimTagLineEnding(sLine);
		if (!sLine.empty())
		{
			outLines.push_back(sLine);
		}
	}
}

} // namespace
#define DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN 2

namespace {

std::string PendingImagesManifestPath(const std::string& sDatabasePath)
{
	return JoinPath(ParentDirectoryOfFile(sDatabasePath), "pending_images.txt");
}

bool WritePendingImagesManifest(
	const std::vector<PFile>& rFiles,
	const std::string& sManifestPath)
{
	std::ofstream out(sManifestPath.c_str(), std::ios::trunc);
	if (!out)
	{
		LOGERR(
			"DeepDanbooru: Failed to write pending images manifest [%s]",
			sManifestPath.c_str());
		return false;
	}

	for (size_t i = 0; i < rFiles.size(); ++i)
	{
		if (NULL == rFiles[i])
		{
			continue;
		}
		out << rFiles[i]->GetFileName() << '\n';
	}
	return true;
}

std::string StripTrailingPathSeparators(std::string sPath)
{
	while (!sPath.empty())
	{
		const char c = sPath[sPath.size() - 1];
		if ('\\' != c && '/' != c)
		{
			break;
		}
		sPath.erase(sPath.size() - 1);
	}
	return sPath;
}

std::string QuotePathForCmd(const std::string& sPath)
{
	const std::string sClean = StripTrailingPathSeparators(sPath);
	std::string sQuoted = "\"";
	for (size_t i = 0; i < sClean.size(); ++i)
	{
		if ('\"' == sClean[i])
		{
			sQuoted += "\"\"";
		}
		else
		{
			sQuoted += sClean[i];
		}
	}
	sQuoted += "\"";
	return sQuoted;
}

#if defined(_WIN32)
std::wstring Utf8ToWide(const std::string& sText)
{
	if (sText.empty())
	{
		return std::wstring();
	}
	const int nLen = MultiByteToWideChar(CP_UTF8, 0, sText.c_str(), -1, NULL, 0);
	if (nLen <= 0)
	{
		return std::wstring();
	}
	std::wstring sWide(static_cast<size_t>(nLen - 1), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, sText.c_str(), -1, &sWide[0], nLen);
	return sWide;
}

void AppendTextAsOutputLines(const std::string& sText, wxArrayString& outLines)
{
	size_t nStart = 0;
	for (size_t i = 0; i <= sText.size(); ++i)
	{
		if (i == sText.size() || '\n' == sText[i])
		{
			std::string sLine = sText.substr(nStart, i - nStart);
			if (!sLine.empty() && '\r' == sLine[sLine.size() - 1])
			{
				sLine.erase(sLine.size() - 1);
			}
			if (!sLine.empty())
			{
				outLines.Add(wxString(sLine.c_str(), wxConvUTF8));
			}
			nStart = i + 1;
		}
	}
}

long RunProcessCaptureStdoutHidden(
	const std::string& sExe,
	const std::string& sArgs,
	const std::string& sCwd,
	wxArrayString& outLines)
{
	SECURITY_ATTRIBUTES sa;
	ZeroMemory(&sa, sizeof(sa));
	sa.nLength = sizeof(sa);
	sa.bInheritHandle = TRUE;

	HANDLE hStdoutRead = NULL;
	HANDLE hStdoutWrite = NULL;
	if (!CreatePipe(&hStdoutRead, &hStdoutWrite, &sa, 0))
	{
		return -1;
	}
	SetHandleInformation(hStdoutRead, HANDLE_FLAG_INHERIT, 0);

	STARTUPINFOW si;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	si.hStdOutput = hStdoutWrite;
	si.hStdError = hStdoutWrite;
	si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));

	const std::wstring wExe = Utf8ToWide(sExe);
	const std::wstring wArgs = Utf8ToWide(sArgs);
	const std::wstring wCwd = Utf8ToWide(sCwd);
	std::wstring wCmdLine = L"\"" + wExe + L"\" " + wArgs;
	std::vector<wchar_t> cmdBuffer(wCmdLine.begin(), wCmdLine.end());
	cmdBuffer.push_back(L'\0');

	const BOOL bOk = CreateProcessW(
		wExe.c_str(),
		cmdBuffer.data(),
		NULL,
		NULL,
		TRUE,
		CREATE_NO_WINDOW,
		NULL,
		wCwd.empty() ? NULL : wCwd.c_str(),
		&si,
		&pi);
	CloseHandle(hStdoutWrite);
	if (!bOk)
	{
		CloseHandle(hStdoutRead);
		return -1;
	}

	std::string sCaptured;
	char szChunk[DD_SUBPROCESS_READ_BUF_SIZE];
	for (;;)
	{
		DWORD dwAvail = 0;
		if (PeekNamedPipe(hStdoutRead, NULL, 0, NULL, &dwAvail, NULL) && dwAvail > 0)
		{
			const DWORD nToRead = (dwAvail < sizeof(szChunk) ? dwAvail : sizeof(szChunk));
			DWORD nRead = 0;
			if (ReadFile(hStdoutRead, szChunk, nToRead, &nRead, NULL) && nRead > 0)
			{
				sCaptured.append(szChunk, szChunk + nRead);
			}
		}

		const DWORD nWait = WaitForSingleObject(pi.hProcess, 50);
		if (WAIT_OBJECT_0 == nWait)
		{
			break;
		}
	}

	DWORD nRead = 0;
	while (ReadFile(hStdoutRead, szChunk, sizeof(szChunk), &nRead, NULL) && nRead > 0)
	{
		sCaptured.append(szChunk, szChunk + nRead);
	}
	AppendTextAsOutputLines(sCaptured, outLines);
	CloseHandle(hStdoutRead);

	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD dwExit = 1;
	GetExitCodeProcess(pi.hProcess, &dwExit);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	return static_cast<long>(dwExit);
}
#endif

std::string FormatSubprocessOutputTail(const wxArrayString& outLines, size_t nMaxLines = 8)
{
	if (outLines.IsEmpty())
	{
		return std::string();
	}
	const size_t nCount = outLines.GetCount();
	const size_t nStart = (nCount > nMaxLines) ? nCount - nMaxLines : 0;
	std::ostringstream oss;
	for (size_t i = nStart; i < nCount; ++i)
	{
		if (i > nStart)
		{
			oss << ' ';
		}
		oss << outLines[i].ToStdString();
	}
	return oss.str();
}

long RunDeepDanbooruModule(const std::string& sModuleArgs, wxArrayString& outLines)
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	const std::string sExe = cfg.PythonPath();
	const std::string sCwd = StripTrailingPathSeparators(cfg.RootDir());
	const std::string sArgs = std::string("-m deepdanbooru ") + sModuleArgs;

#if defined(_WIN32)
	return RunProcessCaptureStdoutHidden(sExe, sArgs, sCwd, outLines);
#else
	std::ostringstream oss;
	oss << QuotePathForCmd(sExe) << " " << sArgs;
	wxString wxCmd(oss.str().c_str(), wxMBConvUTF8());
	return wxExecute(wxCmd, outLines, wxEXEC_HIDE_CONSOLE);
#endif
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
	outSuggestion.sSource = "danbooru";
	return true;
}

const int kCamEvaluateTopN = 40;

std::string ResolveTagginDdScriptsDir()
{
	wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
	fn.SetFullName(wxEmptyString);
	fn.AppendDir(wxT("scripts"));
	fn.AppendDir(wxT("taggin_dd"));
	/* Must pass wxPATH_GET_VOLUME: GetPath(wxPATH_NATIVE) is flags=0 and drops the drive,
	   so paths like \Users\... resolve against the process CWD drive (e.g. G:). */
	return fn.GetPath(wxPATH_GET_VOLUME, wxPATH_NATIVE).ToStdString();
}

std::string JoinWxArrayLines(const wxArrayString& outLines)
{
	std::ostringstream oss;
	for (size_t i = 0; i < outLines.GetCount(); ++i)
	{
		if (i > 0)
		{
			oss << '\n';
		}
		oss << outLines[i].ToStdString();
	}
	return oss.str();
}

long RunTagginDdLocalizeScript(
	const std::string& sModeArgs,
	wxArrayString&     outLines)
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();
	const std::string sExe = cfg.PythonPath();
	const std::string sScript = JoinPath(ResolveTagginDdScriptsDir(), "localize.py");
	const std::string sCwd = StripTrailingPathSeparators(cfg.RootDir());
	std::ostringstream ossArgs;
	ossArgs << QuotePathForCmd(sScript) << ' ' << sModeArgs;
#if defined(_WIN32)
	return RunProcessCaptureStdoutHidden(sExe, ossArgs.str(), sCwd, outLines);
#else
	std::ostringstream oss;
	oss << QuotePathForCmd(sExe) << ' ' << ossArgs.str();
	return wxExecute(
		wxString(oss.str().c_str(), wxMBConvUTF8()),
		outLines,
		wxEXEC_HIDE_CONSOLE);
#endif
}

bool TryInterrogateWithCamJson(
	PFile                                    pFile,
	std::vector<DeepDanbooruTagSuggestion>&  rOut)
{
	bool bOk = false;
	if (NULL != pFile)
	{
		DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
		cfg.EnsureDefaults();
		std::ostringstream oss;
		oss << "--mode evaluate"
			<< " --project-path " << QuotePathForCmd(cfg.ProjectPath())
			<< " --image " << QuotePathForCmd(pFile->GetFilePath())
			<< " --threshold 0.0"
			<< " --top-n " << kCamEvaluateTopN
			<< " --allow-gpu";

		wxArrayString outLines;
		const long nRc = RunTagginDdLocalizeScript(oss.str(), outLines);
		if (0 == nRc)
		{
			const std::string sJson = JoinWxArrayLines(outLines);
			std::vector<DeepDanbooruTagSuggestion> parsed;
			if (SpatialCamJson::ParseEvaluateJson(sJson, parsed, NULL))
			{
				for (size_t i = 0; i < parsed.size(); ++i)
				{
					const float fThreshold = cfg.ThresholdForTag(parsed[i].sTag);
					if (parsed[i].fScore >= fThreshold)
					{
						rOut.push_back(parsed[i]);
					}
				}
				bOk = true;
			}
		}
	}
	return bOk;
}

} // namespace

CDeepDanbooruManager& CDeepDanbooruManager::instance()
{
	static CDeepDanbooruManager s;
	return s;
}

CDeepDanbooruManager::CDeepDanbooruManager()
	: m_bLoadingPending(false)
	, m_bVocabularyLoaded(false)
	, m_bVocabularyInvalidated(true)
	, m_unVocabularyGeneration(0)
	, m_bTagsFileExists(false)
	, m_bBackupFileExists(false)
	, m_bModelFileExists(false)
	, m_bSortedVocabularyDirty(true)
{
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
	AiThreadSafety::Lock guard;
	AddNewFile(pFile);
}

void CDeepDanbooruManager::AddNewFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile || ContainsFile(pFile))
	{
		return;
	}
	m_NewFiles.push_back(pFile);
	if (!m_bLoadingPending)
	{
		SavePendingToDisk();
	}
}

void CDeepDanbooruManager::RemoveNewFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile)
	{
		return;
	}
	for (size_t i = m_NewFiles.size(); i > 0; --i)
	{
		if (m_NewFiles[i - 1] == pFile)
		{
			m_NewFiles.erase(m_NewFiles.begin() + static_cast<ptrdiff_t>(i - 1));
			if (!m_bLoadingPending)
			{
				SavePendingToDisk();
			}
			return;
		}
	}
}

void CDeepDanbooruManager::AddNewTag(PTag pTag)
{
	AiThreadSafety::Lock guard;
	if (NULL == pTag || ContainsTag(pTag) || DoesTagExist(pTag))
	{
		return;
	}
	m_NewTags.push_back(pTag);
	if (!m_bLoadingPending)
	{
		SavePendingToDisk();
	}
}

void CDeepDanbooruManager::RemoveNewTag(PTag pTag)
{
	if (NULL == pTag)
	{
		return;
	}
	for (size_t i = m_NewTags.size(); i > 0; --i)
	{
		if (NULL != m_NewTags[i - 1]
			&& m_NewTags[i - 1]->getName() == pTag->getName())
		{
			m_NewTags.erase(m_NewTags.begin() + static_cast<ptrdiff_t>(i - 1));
			if (!m_bLoadingPending)
			{
				SavePendingToDisk();
			}
			return;
		}
	}
}

void CDeepDanbooruManager::RemoveNewTagIfUnused(PTag pTag)
{
	AiThreadSafety::Lock guard;
	if (NULL == pTag || !ContainsTag(pTag))
	{
		return;
	}
	if (TagIsUsedOnAnyFile(pTag))
	{
		return;
	}
	RemoveNewTag(pTag);
}

void CDeepDanbooruManager::RefreshPending(void)
{
	AiThreadSafety::Lock guard;
	PruneStalePendingFiles();
	PruneUnusedNewTags();
}

void CDeepDanbooruManager::ClearPendingQueue(void)
{
	AiThreadSafety::Lock guard;
	m_NewFiles.clear();
	m_NewTags.clear();
	if (!m_bLoadingPending)
	{
		SavePendingToDisk();
	}
}

void CDeepDanbooruManager::RestorePendingQueue(
	const vector<string>& filePaths,
	const vector<string>& tagNames)
{
	AiThreadSafety::Lock guard;
	m_NewFiles.clear();
	m_NewTags.clear();

	for (size_t i = 0; i < filePaths.size(); ++i)
	{
		PFile pFile = FindFileByPath(filePaths[i]);
		if (NULL != pFile && !ContainsFile(pFile))
		{
			m_NewFiles.push_back(pFile);
		}
	}
	for (size_t i = 0; i < tagNames.size(); ++i)
	{
		PTag pTag = FindTagByName(tagNames[i]);
		if (NULL != pTag && !ContainsTag(pTag))
		{
			m_NewTags.push_back(pTag);
		}
	}

	if (!m_bLoadingPending)
	{
		SavePendingToDisk();
	}
}

void CDeepDanbooruManager::PruneStalePendingFiles(void)
{
	bool bChanged = false;
	for (size_t i = m_NewFiles.size(); i > 0; --i)
	{
		if (!FilePointerIsRegistered(m_NewFiles[i - 1]))
		{
			m_NewFiles.erase(m_NewFiles.begin() + static_cast<ptrdiff_t>(i - 1));
			bChanged = true;
		}
	}
	if (bChanged && !m_bLoadingPending)
	{
		SavePendingToDisk();
	}
}

void CDeepDanbooruManager::PruneUnusedNewTags(void)
{
	bool bChanged = false;
	for (size_t i = m_NewTags.size(); i > 0; --i)
	{
		PTag pTag = m_NewTags[i - 1];
		if (NULL == pTag || !TagIsUsedOnAnyFile(pTag))
		{
			m_NewTags.erase(m_NewTags.begin() + static_cast<ptrdiff_t>(i - 1));
			bChanged = true;
		}
	}
	if (bChanged && !m_bLoadingPending)
	{
		SavePendingToDisk();
	}
}

void CDeepDanbooruManager::SavePendingToDisk(void) const
{
	wxFileConfig config(
		wxEmptyString,
		wxEmptyString,
		SETTINGS_PATH,
		wxEmptyString,
		wxCONFIG_USE_LOCAL_FILE);
	config.DeleteGroup(PENDING_GROUP);
	config.SetPath(PENDING_GROUP);

	long nFileCount = 0;
	for (size_t i = 0; i < m_NewFiles.size(); ++i)
	{
		if (NULL == m_NewFiles[i])
		{
			continue;
		}
		wxString sKey;
		sKey.Printf(wxT("file_%ld"), nFileCount);
		config.Write(
			sKey,
			wxString::FromUTF8(m_NewFiles[i]->GetFilePath().c_str()));
		++nFileCount;
	}
	config.Write(KEY_FILE_COUNT, nFileCount);

	long nTagCount = 0;
	for (size_t i = 0; i < m_NewTags.size(); ++i)
	{
		if (NULL == m_NewTags[i])
		{
			continue;
		}
		wxString sKey;
		sKey.Printf(wxT("tag_%ld"), nTagCount);
		config.Write(
			sKey,
			wxString::FromUTF8(m_NewTags[i]->getName().c_str()));
		++nTagCount;
	}
	config.Write(KEY_TAG_COUNT, nTagCount);
	config.Flush();
}

void CDeepDanbooruManager::MergeLegacySidecarFiles(void)
{
	vector<string> legacyFiles;
	LoadPendingLinesFromFile(NEW_FILES_FILEPATH, legacyFiles);
	for (size_t i = 0; i < legacyFiles.size(); ++i)
	{
		if (ContainsPendingFilePath(m_NewFiles, legacyFiles[i]))
		{
			continue;
		}
		PFile pFile = FindFileByPath(legacyFiles[i]);
		if (NULL != pFile)
		{
			m_NewFiles.push_back(pFile);
		}
	}
	if (!legacyFiles.empty())
	{
		wxRemoveFile(wxString::FromUTF8(NEW_FILES_FILEPATH));
	}

	vector<string> legacyTags;
	LoadPendingLinesFromFile(NEW_TAGS_FILEPATH, legacyTags);
	for (size_t i = 0; i < legacyTags.size(); ++i)
	{
		if (ContainsPendingTagName(m_NewTags, legacyTags[i]))
		{
			continue;
		}
		if (TagNameExistsInTagsFile(legacyTags[i]))
		{
			continue;
		}
		PTag pTag = FindTagByName(legacyTags[i]);
		if (NULL != pTag && !ContainsTag(pTag) && !DoesTagExist(pTag))
		{
			m_NewTags.push_back(pTag);
		}
	}
	if (!legacyTags.empty())
	{
		wxRemoveFile(wxString::FromUTF8(NEW_TAGS_FILEPATH));
	}
}

void CDeepDanbooruManager::LoadPendingFromDisk(void)
{
	AiThreadSafety::Lock guard;
	m_bLoadingPending = true;
	m_NewFiles.clear();
	m_NewTags.clear();

	wxFileConfig config(
		wxEmptyString,
		wxEmptyString,
		SETTINGS_PATH,
		wxEmptyString,
		wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(PENDING_GROUP);

	long nFileCount = 0;
	config.Read(KEY_FILE_COUNT, &nFileCount, 0L);
	for (long i = 0; i < nFileCount; ++i)
	{
		wxString sKey;
		sKey.Printf(wxT("file_%ld"), i);
		wxString sPath;
		if (!config.Read(sKey, &sPath) || sPath.empty())
		{
			continue;
		}
		PFile pFile = FindFileByPath(sPath.ToStdString());
		if (NULL != pFile && !ContainsFile(pFile))
		{
			m_NewFiles.push_back(pFile);
		}
	}

	long nTagCount = 0;
	config.Read(KEY_TAG_COUNT, &nTagCount, 0L);
	for (long i = 0; i < nTagCount; ++i)
	{
		wxString sKey;
		sKey.Printf(wxT("tag_%ld"), i);
		wxString sName;
		if (!config.Read(sKey, &sName) || sName.empty())
		{
			continue;
		}
		PTag pTag = FindTagByName(sName.ToStdString());
		if (NULL != pTag && !ContainsTag(pTag) && !DoesTagExist(pTag))
		{
			m_NewTags.push_back(pTag);
		}
	}

	MergeLegacySidecarFiles();

	for (size_t i = m_NewTags.size(); i > 0; --i)
	{
		PTag pTag = m_NewTags[i - 1];
		if (NULL != pTag && DoesTagExist(pTag))
		{
			m_NewTags.erase(m_NewTags.begin() + static_cast<ptrdiff_t>(i - 1));
		}
	}

	PruneUnusedNewTags();

	PruneStalePendingFiles();

	m_bLoadingPending = false;
	SavePendingToDisk();
}

vector<PFile>* CDeepDanbooruManager::GetNewFiles(void)
{
	AiThreadSafety::Lock guard;
	return &m_NewFiles;
}

vector<PTag>* CDeepDanbooruManager::GetNewTags(void)
{
	AiThreadSafety::Lock guard;
	return &m_NewTags;
}

int CDeepDanbooruManager::PendingFileCount(void) const
{
	AiThreadSafety::Lock guard;
	return static_cast<int>(m_NewFiles.size());
}

int CDeepDanbooruManager::PendingTagCount(void) const
{
	AiThreadSafety::Lock guard;
	return static_cast<int>(m_NewTags.size());
}

bool CDeepDanbooruManager::DoesTagExist(PTag pTag) const
{
	AiThreadSafety::Lock guard;
	if (NULL == pTag)
	{
		return false;
	}
	return ContainsTag(pTag->getName());
}

std::string CDeepDanbooruManager::TrimTagLine(std::string sLine)
{
	while (!sLine.empty()
		&& ('\r' == sLine.back() || '\n' == sLine.back() || ' ' == sLine.back()
			|| '\t' == sLine.back()))
	{
		sLine.pop_back();
	}
	return sLine;
}

wxDateTime CDeepDanbooruManager::FileModTime(const std::string& sPath)
{
	const wxString sWxPath(sPath.c_str(), wxConvUTF8);
	if (!wxFileExists(sWxPath))
	{
		return wxDateTime();
	}
	return wxFileModificationTime(sWxPath);
}

void CDeepDanbooruManager::InvalidateVocabularyCache()
{
	AiThreadSafety::Lock guard;
	++m_unVocabularyGeneration;
	m_bVocabularyInvalidated = true;
	m_bSortedVocabularyDirty = true;
	m_sortedVocabularyTags.clear();
}

bool CDeepDanbooruManager::NeedsVocabularyReload() const
{
	if (m_bVocabularyInvalidated || !m_bVocabularyLoaded)
	{
		return true;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	if (m_sCachedRoot != cfg.RootDir() || m_sCachedProject != cfg.ProjectName())
	{
		return true;
	}

	const std::string sTagsPath   = cfg.TagsFilePath();
	const std::string sBackupPath = sTagsPath + ".model_backup";
	const std::string sModelPath  = cfg.ModelPath();

	if (sTagsPath != m_sTagsPath || sBackupPath != m_sBackupPath
		|| sModelPath != m_sModelPath)
	{
		return true;
	}

	return FileModTime(sTagsPath) != m_tagsMtime
		|| FileModTime(sBackupPath) != m_backupMtime
		|| FileModTime(sModelPath) != m_modelMtime;
}

void CDeepDanbooruManager::LoadVocabularyFromDisk() const
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	m_sCachedRoot    = cfg.RootDir();
	m_sCachedProject = cfg.ProjectName();
	m_sTagsPath      = cfg.TagsFilePath();
	m_sBackupPath    = m_sTagsPath + ".model_backup";

	const DeepDanbooruProjectModelInfo modelInfo = cfg.ResolveProjectModel();
	m_sModelPath       = modelInfo.sModelPath;
	m_bModelFileExists = modelInfo.bModelFileExists;

	m_tags.clear();
	m_tagSet.clear();
	m_tagToIndex.clear();
	m_baselineTags.clear();
	m_bSortedVocabularyDirty = true;
	m_sortedVocabularyTags.clear();

	m_tagsMtime   = FileModTime(m_sTagsPath);
	m_backupMtime = FileModTime(m_sBackupPath);
	m_modelMtime  = FileModTime(m_sModelPath);

	{
		std::ifstream in(m_sTagsPath.c_str());
		m_bTagsFileExists = in.good();
		if (in)
		{
			std::string sLine;
			while (std::getline(in, sLine))
			{
				sLine = TrimTagLine(sLine);
				if (!sLine.empty())
				{
					m_tagToIndex[sLine] = static_cast<int>(m_tags.size());
					m_tags.push_back(sLine);
					m_tagSet.insert(sLine);
				}
			}
		}
	}

	{
		std::ifstream backupIn(m_sBackupPath.c_str());
		m_bBackupFileExists = backupIn.good();
		if (backupIn)
		{
			std::string sLine;
			while (std::getline(backupIn, sLine))
			{
				sLine = TrimTagLine(sLine);
				if (!sLine.empty())
				{
					m_baselineTags.insert(sLine);
				}
			}
		}
	}
}

void CDeepDanbooruManager::EnsureVocabularyFresh() const
{
	AiThreadSafety::Lock guard;
	if (NeedsVocabularyReload())
	{
		ReloadVocabulary();
	}
}

void CDeepDanbooruManager::ReloadVocabulary() const
{
	AiThreadSafety::Lock guard;
	LoadVocabularyFromDisk();
	m_bVocabularyLoaded      = true;
	m_bVocabularyInvalidated = false;
}

void CDeepDanbooruManager::EnsureSortedVocabulary() const
{
	EnsureVocabularyFresh();
	if (!m_bSortedVocabularyDirty)
	{
	}
	else
	{
		m_sortedVocabularyTags = m_tags;
		TagNamePrefixIndex::SortUnique(m_sortedVocabularyTags);
		m_bSortedVocabularyDirty = false;
	}
}

int CDeepDanbooruManager::TagCount() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return static_cast<int>(m_tags.size());
}

const std::string& CDeepDanbooruManager::TagAt(int nIndex) const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	static const std::string sEmpty;
	if (nIndex < 0 || nIndex >= static_cast<int>(m_tags.size()))
	{
		return sEmpty;
	}
	return m_tags[static_cast<size_t>(nIndex)];
}

bool CDeepDanbooruManager::ContainsTag(const std::string& sTag) const
{
	EnsureVocabularyFresh();
	return m_tagSet.find(sTag) != m_tagSet.end();
}

bool CDeepDanbooruManager::HasModelBackup() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return !m_baselineTags.empty();
}

bool CDeepDanbooruManager::IsExpandedTag(const std::string& sTag) const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	if (m_baselineTags.empty())
	{
		return false;
	}
	return m_baselineTags.find(sTag) == m_baselineTags.end();
}

const std::vector<std::string>& CDeepDanbooruManager::Tags() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_tags;
}

const std::set<std::string>& CDeepDanbooruManager::TagSet() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_tagSet;
}

const std::set<std::string>& CDeepDanbooruManager::BaselineTags() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_baselineTags;
}

const std::vector<std::string>& CDeepDanbooruManager::VocabularyTags() const
{
	AiThreadSafety::Lock guard;
	EnsureSortedVocabulary();
	return m_sortedVocabularyTags;
}

std::vector<std::string> CDeepDanbooruManager::ExpandedTags() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	std::vector<std::string> expanded;
	if (!HasModelBackup())
	{
		return expanded;
	}
	for (size_t i = 0; i < m_tags.size(); ++i)
	{
		if (IsExpandedTag(m_tags[i]))
		{
			expanded.push_back(m_tags[i]);
		}
	}
	return expanded;
}

std::vector<std::string> CDeepDanbooruManager::CatalogDiff(
	const std::set<std::string>& catalogTagNames) const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	std::vector<std::string> catalogOnly;
	for (std::set<std::string>::const_iterator it = catalogTagNames.begin();
		it != catalogTagNames.end();
		++it)
	{
		if (m_tagSet.find(*it) == m_tagSet.end())
		{
			catalogOnly.push_back(*it);
		}
	}
	return catalogOnly;
}

std::string CDeepDanbooruManager::TagsFilePath() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_sTagsPath;
}

bool CDeepDanbooruManager::TagsFileExists() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_bTagsFileExists;
}

std::string CDeepDanbooruManager::ModelPath() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_sModelPath;
}

bool CDeepDanbooruManager::ModelFileExists() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	return m_bModelFileExists;
}

std::string CDeepDanbooruManager::ModelFingerprint() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	std::ostringstream ss;
	ss << m_sModelPath;
	if (m_bModelFileExists && m_modelMtime.IsValid())
	{
		ss << '|' << m_modelMtime.FormatISOCombined().ToStdString();
	}
	else
	{
		ss << "|missing";
	}
	return ss.str();
}

std::string CDeepDanbooruManager::VocabularyCacheKey() const
{
	AiThreadSafety::Lock guard;
	EnsureVocabularyFresh();
	std::ostringstream ss;
	ss << m_sTagsPath << '|' << m_tags.size() << '|';
	if (m_bTagsFileExists && m_tagsMtime.IsValid())
	{
		ss << m_tagsMtime.FormatISOCombined().ToStdString();
	}
	else
	{
		ss << "missing";
	}
	/* Generation changes on every InvalidateVocabularyCache(), so callers that
	   clear caches without a tags.txt mtime/size change still refresh. */
	ss << "|g" << m_unVocabularyGeneration;
	return ss.str();
}

namespace {

void ApplyTrainParamTiers(
	DeepDanbooruTrainParams&              params,
	int                                   nPendingFiles,
	int                                   nPendingTags,
	bool                                  bModelExists,
	const DeepDanbooruTrainReadiness&     readiness)
{
	if (readiness.eRecommendedMode == DeepDanbooruTrainMode::HeadOnly
		|| readiness.eRecommendedMode == DeepDanbooruTrainMode::PartialIdealButUnavailable)
	{
		params.bHeadOnly = true;
	}
	else if (readiness.eRecommendedMode == DeepDanbooruTrainMode::FullFinetune)
	{
		params.bHeadOnly = false;
	}

	int nTierMaxEpochs = 2;
	float fLrMult      = 0.05f;

	if (bModelExists && params.nTrainingDbImages < 100)
	{
		nTierMaxEpochs          = 1;
		fLrMult                 = 0.01f;
		params.bHeadOnly        = true;
		params.bNewImagesOnly   = (nPendingFiles > 0);
		params.bSkipCheckpoints = true;
	}
	else if (nPendingFiles <= 10 && nPendingTags <= 3)
	{
		nTierMaxEpochs = 2;
		fLrMult        = 0.05f;
		if (bModelExists && params.bHeadOnly)
		{
			params.bNewImagesOnly   = (nPendingFiles > 0);
			params.bSkipCheckpoints = true;
		}
	}
	else if (nPendingFiles <= 50 || nPendingTags <= 10)
	{
		nTierMaxEpochs = 5;
		fLrMult        = 0.2f;
		if (bModelExists && params.bHeadOnly)
		{
			params.bNewImagesOnly   = (nPendingFiles > 0);
			params.bSkipCheckpoints = true;
		}
	}
	else
	{
		nTierMaxEpochs = 8;
		fLrMult        = 0.5f;
		if (!params.bHeadOnly && nPendingFiles < DD_FULL_BATCH_MIN)
		{
			fLrMult = 0.2f;
		}
	}

	if (nPendingTags > 0 && !(bModelExists && params.nTrainingDbImages < 100))
	{
		++nTierMaxEpochs;
	}

	int nEpochs = nTierMaxEpochs;
	if (nEpochs > params.nMaxEpochCount)
	{
		nEpochs = params.nMaxEpochCount;
	}
	if (params.nTrainingDbImages < 100 && nEpochs > 3 && !params.bHeadOnly)
	{
		nEpochs = 3;
	}
	if (nEpochs < 1)
	{
		nEpochs = 1;
	}

	params.nEpochCount = nEpochs;
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const DeepDanbooruProjectTrainingContext ctx = cfg.LoadProjectTrainingContext();
	params.fLearningRate = ctx.fBaseLearningRate * fLrMult;
	if (params.fLearningRate <= 0.0f)
	{
		params.fLearningRate = 0.0001f;
	}
}

} // namespace

void BuildPendingTagCoverage(
	const std::vector<PFile>&        rPendingFiles,
	const std::vector<std::string>&  rPendingNewTags,
	std::vector<PendingTagCoverage>& rOutCoverage)
{
	rOutCoverage.clear();
	std::map<std::string, int> tagCounts;
	std::set<std::string> newTags(rPendingNewTags.begin(), rPendingNewTags.end());

	for (size_t i = 0; i < rPendingFiles.size(); ++i)
	{
		PFile pFile = rPendingFiles[i];
		if (NULL == pFile)
		{
			continue;
		}
		const std::vector<PTag>& rTags = pFile->getTags();
		for (size_t j = 0; j < rTags.size(); ++j)
		{
			if (NULL != rTags[j])
			{
				++tagCounts[rTags[j]->getName()];
			}
		}
	}

	for (std::set<std::string>::const_iterator it = newTags.begin();
		it != newTags.end(); ++it)
	{
		if (tagCounts.find(*it) == tagCounts.end())
		{
			tagCounts[*it] = 0;
		}
	}

	for (std::map<std::string, int>::const_iterator it = tagCounts.begin();
		it != tagCounts.end(); ++it)
	{
		PendingTagCoverage row;
		row.sTag                   = it->first;
		row.nPositivePendingFiles  = it->second;
		row.bIsNewTag              = (newTags.find(it->first) != newTags.end());
		rOutCoverage.push_back(row);
	}

	std::sort(
		rOutCoverage.begin(),
		rOutCoverage.end(),
		[](const PendingTagCoverage& a, const PendingTagCoverage& b)
		{
			if (a.bIsNewTag != b.bIsNewTag)
			{
				return a.bIsNewTag > b.bIsNewTag;
			}
			if (a.nPositivePendingFiles != b.nPositivePendingFiles)
			{
				return a.nPositivePendingFiles < b.nPositivePendingFiles;
			}
			return a.sTag < b.sTag;
		});
}

DeepDanbooruTrainReadiness AssessDeepDanbooruTrainReadiness(
	const DeepDanbooruTrainPreview& rPreview,
	const std::vector<PFile>&       rSelectedFiles,
	bool                            bUserWantsFullFinetune)
{
	DeepDanbooruTrainReadiness readiness;
	readiness.eLevel                   = DeepDanbooruTrainReadinessLevel::Good;
	readiness.eRecommendedMode         = DeepDanbooruTrainMode::HeadOnly;
	readiness.bPartialModeUnavailable = true;
	readiness.nPendingFiles           = static_cast<int>(rSelectedFiles.size());
	readiness.nPendingTags            = 0;
	readiness.nTrainingDbImages       = rPreview.recommended.nTrainingDbImages;
	readiness.nWorstTagPositives      = readiness.nPendingFiles;
	readiness.sWorstTagName.clear();
	readiness.nPendingExistingTags    = 0;
	readiness.nWorstExistingTagPositives = 0;
	readiness.sWorstExistingTagName.clear();
	readiness.bModelExists            = rPreview.bModelExists;
	readiness.sModelType              = DeepDanbooruConfig::instance().ResolveProjectModel().sModelType;

	std::vector<PendingTagCoverage> selectionCoverage;
	BuildPendingTagCoverage(
		rSelectedFiles,
		rPreview.pendingTagNames,
		selectionCoverage);

	std::set<std::string> pendingNewTags(
		rPreview.pendingTagNames.begin(),
		rPreview.pendingTagNames.end());

	for (size_t i = 0; i < selectionCoverage.size(); ++i)
	{
		const PendingTagCoverage& row = selectionCoverage[i];
		if (row.bIsNewTag && row.nPositivePendingFiles > 0)
		{
			++readiness.nPendingTags;
		}
	}

	int nWorstNewTag = std::numeric_limits<int>::max();
	for (size_t i = 0; i < selectionCoverage.size(); ++i)
	{
		const PendingTagCoverage& row = selectionCoverage[i];
		if (!row.bIsNewTag || row.nPositivePendingFiles <= 0)
		{
			continue;
		}
		if (row.nPositivePendingFiles < nWorstNewTag)
		{
			nWorstNewTag            = row.nPositivePendingFiles;
			readiness.sWorstTagName = row.sTag;
		}
	}
	if (nWorstNewTag != std::numeric_limits<int>::max())
	{
		readiness.nWorstTagPositives = nWorstNewTag;
	}
	else if (0 == readiness.nPendingFiles)
	{
		readiness.nWorstTagPositives = 0;
	}

	int nWorstExistingTag = std::numeric_limits<int>::max();
	for (size_t i = 0; i < selectionCoverage.size(); ++i)
	{
		const PendingTagCoverage& row = selectionCoverage[i];
		if (row.bIsNewTag || row.nPositivePendingFiles <= 0)
		{
			continue;
		}
		++readiness.nPendingExistingTags;
		if (row.nPositivePendingFiles < nWorstExistingTag)
		{
			nWorstExistingTag                = row.nPositivePendingFiles;
			readiness.sWorstExistingTagName  = row.sTag;
		}
	}
	if (nWorstExistingTag != std::numeric_limits<int>::max())
	{
		readiness.nWorstExistingTagPositives = nWorstExistingTag;
	}

	const int nTotalPendingFiles = static_cast<int>(rPreview.pendingFiles.size());
	const int nTotalPendingTags  = static_cast<int>(rPreview.pendingTagNames.size());
	if (0 == nTotalPendingFiles && 0 == nTotalPendingTags)
	{
		readiness.eLevel           = DeepDanbooruTrainReadinessLevel::Blocked;
		readiness.eRecommendedMode = DeepDanbooruTrainMode::HeadOnly;
		return readiness;
	}

	if (0 == readiness.nPendingFiles)
	{
		readiness.eLevel           = DeepDanbooruTrainReadinessLevel::Blocked;
		readiness.eRecommendedMode = DeepDanbooruTrainMode::HeadOnly;
		return readiness;
	}

	if (!readiness.bModelExists)
	{
		readiness.eRecommendedMode = DeepDanbooruTrainMode::FullFinetune;
	}
	else if (readiness.nPendingFiles < DD_HEAD_ONLY_BATCH_MAX)
	{
		readiness.eRecommendedMode = DeepDanbooruTrainMode::HeadOnly;
	}
	else if (readiness.nPendingFiles < DD_FULL_BATCH_MIN)
	{
		readiness.eRecommendedMode = DeepDanbooruTrainMode::PartialIdealButUnavailable;
	}
	else if (readiness.nPendingFiles >= DD_FULL_BATCH_MIN
		&& readiness.nTrainingDbImages >= 100
		&& (readiness.nPendingTags > 0
			? readiness.nWorstTagPositives >= DD_FULL_MIN_POSITIVES_PER_TAG
			: (0 == readiness.nPendingExistingTags
				|| readiness.nWorstExistingTagPositives
					>= DD_FINETUNE_FULL_MIN_POSITIVES_PER_TAG)))
	{
		readiness.eRecommendedMode = DeepDanbooruTrainMode::FullFinetune;
	}
	else
	{
		readiness.eRecommendedMode = DeepDanbooruTrainMode::HeadOnly;
	}

	bool bInsufficient = false;
	if (readiness.bModelExists && readiness.nPendingFiles < DD_MIN_PENDING_FILES_FINETUNE)
	{
		bInsufficient = true;
	}
	if (readiness.nPendingTags > 0
		&& readiness.nWorstTagPositives < DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG)
	{
		bInsufficient = true;
	}
	if (readiness.nPendingTags > 0
		&& readiness.nPendingFiles < readiness.nPendingTags * DD_MIN_FILES_PER_NEW_TAG)
	{
		bInsufficient = true;
	}
	if (0 == readiness.nPendingTags
		&& readiness.nPendingExistingTags > 0
		&& readiness.nWorstExistingTagPositives < DD_FINETUNE_MIN_POSITIVES_PER_TAG)
	{
		bInsufficient = true;
	}
	if (!readiness.bModelExists
		&& (readiness.nTrainingDbImages + readiness.nPendingFiles) < DD_MIN_TRAINING_DB_IMAGES)
	{
		bInsufficient = true;
	}
	if (bUserWantsFullFinetune)
	{
		if (readiness.nPendingFiles < DD_FULL_BATCH_MIN)
		{
			bInsufficient = true;
		}
		if (readiness.nPendingTags > 0
			&& readiness.nWorstTagPositives < DD_FULL_MIN_POSITIVES_PER_TAG)
		{
			bInsufficient = true;
		}
		if (0 == readiness.nPendingTags
			&& readiness.nPendingExistingTags > 0
			&& readiness.nWorstExistingTagPositives
				< DD_FINETUNE_FULL_MIN_POSITIVES_PER_TAG)
		{
			bInsufficient = true;
		}
	}

	if (bInsufficient)
	{
		readiness.eLevel = DeepDanbooruTrainReadinessLevel::Insufficient;
		return readiness;
	}

	bool bMarginal = false;
	if (readiness.nPendingFiles < DD_RECOMMENDED_PENDING_FILES)
	{
		bMarginal = true;
	}
	if (readiness.nPendingTags > 0
		&& readiness.nWorstTagPositives < DD_HEAD_ONLY_GOOD_POSITIVES_PER_TAG)
	{
		bMarginal = true;
	}
	if (0 == readiness.nPendingTags
		&& readiness.nPendingExistingTags > 0
		&& readiness.nWorstExistingTagPositives < DD_FINETUNE_GOOD_POSITIVES_PER_TAG)
	{
		bMarginal = true;
	}
	if (readiness.nPendingFiles >= DD_PARTIAL_BATCH_MIN
		&& readiness.nPendingFiles < DD_FULL_BATCH_MIN)
	{
		bMarginal = true;
	}
	if (readiness.bModelExists
		&& readiness.nTrainingDbImages < DD_RECOMMENDED_TRAINING_DB_IMAGES)
	{
		bMarginal = true;
	}

	readiness.eLevel = bMarginal
		? DeepDanbooruTrainReadinessLevel::Marginal
		: DeepDanbooruTrainReadinessLevel::Good;
	return readiness;
}

namespace {

int FeedbackSessionKey(int nSessionId, int nRowId)
{
	return nSessionId > 0 ? nSessionId : nRowId;
}

bool IsInterrogationFeedbackSource(const std::string& sSource)
{
	return sSource == "danbooru" || sSource == "clip";
}

} // namespace

DeepDanbooruTrainSupervision AssessDeepDanbooruTrainSupervision(
	const std::vector<PFile>& rSelectedFiles)
{
	DeepDanbooruTrainSupervision supervision;
	supervision.bWeakModelOnlyLabels = false;

	if (rSelectedFiles.empty())
	{
		return supervision;
	}

	std::vector<std::string> filePaths;
	filePaths.reserve(rSelectedFiles.size());
	for (size_t i = 0; i < rSelectedFiles.size(); ++i)
	{
		PFile pFile = rSelectedFiles[i];
		if (NULL == pFile)
		{
			continue;
		}
		const std::string sPath = pFile->GetFilePath();
		if (!sPath.empty())
		{
			filePaths.push_back(sPath);
		}
	}

	std::vector<FileFeedbackRow> feedbackRows;
	TagFeedbackStore::instance().LoadFeedbackForFiles(filePaths, feedbackRows);

	std::map<std::string, std::vector<const FileFeedbackRow*> > rowsByPath;
	for (size_t i = 0; i < feedbackRows.size(); ++i)
	{
		rowsByPath[feedbackRows[i].sImagePath].push_back(&feedbackRows[i]);
	}

	bool bAnyTaggedFile = false;
	for (size_t i = 0; i < rSelectedFiles.size(); ++i)
	{
		PFile pFile = rSelectedFiles[i];
		if (NULL == pFile || pFile->getTags().empty())
		{
			continue;
		}
		bAnyTaggedFile = true;

		const std::string sPath = pFile->GetFilePath();
		const std::map<std::string, std::vector<const FileFeedbackRow*> >::const_iterator itRows =
			rowsByPath.find(sPath);
		if (itRows == rowsByPath.end() || itRows->second.empty())
		{
			return supervision;
		}

		const std::vector<const FileFeedbackRow*>& rRows = itRows->second;
		for (size_t j = 0; j < rRows.size(); ++j)
		{
			const FileFeedbackRow& row = *rRows[j];
			if (row.sSource == "manual" && row.bAccepted)
			{
				return supervision;
			}
		}

		int nLatestInterrogateSession = 0;
		for (size_t j = 0; j < rRows.size(); ++j)
		{
			const FileFeedbackRow& row = *rRows[j];
			if (!IsInterrogationFeedbackSource(row.sSource))
			{
				continue;
			}
			nLatestInterrogateSession = std::max(
				nLatestInterrogateSession,
				FeedbackSessionKey(row.nSessionId, row.nRowId));
		}
		if (0 == nLatestInterrogateSession)
		{
			return supervision;
		}

		std::set<std::string> acceptedTags;
		for (size_t j = 0; j < rRows.size(); ++j)
		{
			const FileFeedbackRow& row = *rRows[j];
			if (!IsInterrogationFeedbackSource(row.sSource))
			{
				continue;
			}
			if (FeedbackSessionKey(row.nSessionId, row.nRowId) != nLatestInterrogateSession)
			{
				continue;
			}
			if (!row.bAccepted)
			{
				return supervision;
			}
			if (!row.sTag.empty())
			{
				acceptedTags.insert(row.sTag);
			}
		}

		const std::vector<PTag>& rTags = pFile->getTags();
		for (size_t j = 0; j < rTags.size(); ++j)
		{
			if (NULL == rTags[j])
			{
				continue;
			}
			if (acceptedTags.find(rTags[j]->getName()) == acceptedTags.end())
			{
				return supervision;
			}
		}
	}

	supervision.bWeakModelOnlyLabels = bAnyTaggedFile;
	return supervision;
}

bool IsPendingFileEligibleForTraining(
	PFile                                    pFile,
	const std::vector<PendingTagCoverage>&   rCoverage,
	const std::vector<std::string>&          rPendingNewTags,
	std::string*                             pStatusNoteOut)
{
	if (NULL != pStatusNoteOut)
	{
		pStatusNoteOut->clear();
	}
	if (NULL == pFile || pFile->getTags().empty())
	{
		return false;
	}

	std::map<std::string, int> tagCounts;
	for (size_t i = 0; i < rCoverage.size(); ++i)
	{
		tagCounts[rCoverage[i].sTag] = rCoverage[i].nPositivePendingFiles;
	}

	std::set<std::string> newTags(rPendingNewTags.begin(), rPendingNewTags.end());
	const std::vector<PTag>& rTags = pFile->getTags();
	std::string sBlockingTag;
	int nBlockingCount = std::numeric_limits<int>::max();

	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL == rTags[i])
		{
			continue;
		}
		const std::string sName = rTags[i]->getName();
		if (newTags.find(sName) == newTags.end())
		{
			continue;
		}
		const int nCount = tagCounts[sName];
		if (nCount < DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG
			&& nCount < nBlockingCount)
		{
			nBlockingCount = nCount;
			sBlockingTag   = sName;
		}
	}

	if (!sBlockingTag.empty())
	{
		if (NULL != pStatusNoteOut)
		{
			char szNote[DD_TRAIN_NOTE_BUF_SIZE];
			snprintf(
				szNote,
				sizeof(szNote),
				"%s %d/%d in selection",
				sBlockingTag.c_str(),
				nBlockingCount,
				DD_HEAD_ONLY_MIN_POSITIVES_PER_TAG);
			*pStatusNoteOut = szNote;
		}
		return false;
	}

	return true;
}

PendingFileTrainStatus ComputePendingFileTrainStatus(
	PFile                                    pFile,
	bool                                     bSelected,
	const std::vector<PendingTagCoverage>&   rCoverage,
	const std::vector<std::string>&          rPendingNewTags,
	std::string*                             pStatusNoteOut)
{
	if (NULL != pStatusNoteOut)
	{
		pStatusNoteOut->clear();
	}
	if (NULL == pFile)
	{
		return PendingFileTrainStatus::NotSelected;
	}
	if (pFile->getTags().empty())
	{
		return PendingFileTrainStatus::NoTrainingData;
	}

	std::string sBlockingNote;
	if (!IsPendingFileEligibleForTraining(
			pFile,
			rCoverage,
			rPendingNewTags,
			&sBlockingNote))
	{
		if (NULL != pStatusNoteOut)
		{
			*pStatusNoteOut = sBlockingNote;
		}
		return PendingFileTrainStatus::BlockedNewTagCoverage;
	}

	if (!bSelected)
	{
		return PendingFileTrainStatus::NotSelected;
	}

	return PendingFileTrainStatus::Ready;
}

void UpdatePendingFileTrainEntries(
	std::vector<PendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&           rSelectedPaths,
	const std::vector<PendingTagCoverage>& rCoverage,
	const std::vector<std::string>&        rPendingNewTags)
{
	for (size_t i = 0; i < rEntries.size(); ++i)
	{
		PendingFileTrainEntry& entry = rEntries[i];
		const bool bSelected = (rSelectedPaths.find(entry.sFilePath) != rSelectedPaths.end());
		entry.eStatus = ComputePendingFileTrainStatus(
			entry.pFile,
			bSelected,
			rCoverage,
			rPendingNewTags,
			&entry.sStatusNote);
	}
}

std::vector<std::string> CollectNewTagsOnFiles(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags)
{
	std::set<std::string> newTags(rPendingNewTags.begin(), rPendingNewTags.end());
	std::set<std::string> tagsOnFiles;

	for (size_t i = 0; i < rSelectedFiles.size(); ++i)
	{
		PFile pFile = rSelectedFiles[i];
		if (NULL == pFile)
		{
			continue;
		}
		const std::vector<PTag>& rTags = pFile->getTags();
		for (size_t j = 0; j < rTags.size(); ++j)
		{
			if (NULL == rTags[j])
			{
				continue;
			}
			const std::string sName = rTags[j]->getName();
			if (newTags.find(sName) != newTags.end())
			{
				tagsOnFiles.insert(sName);
			}
		}
	}

	return std::vector<std::string>(tagsOnFiles.begin(), tagsOnFiles.end());
}

void BuildDeepDanbooruTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	DeepDanbooruTrainOutcome&         rOut)
{
	rOut.newTags.clear();
	rOut.fineTunedTags.clear();
	rOut.bWillAppendTagsTxt = false;

	if (rSelectedFiles.empty())
	{
		return;
	}

	const std::vector<std::string> tagsToAdd =
		CollectNewTagsOnFiles(rSelectedFiles, rPendingNewTags);
	std::set<std::string> newTagSet(tagsToAdd.begin(), tagsToAdd.end());

	std::vector<PendingTagCoverage> coverage;
	BuildPendingTagCoverage(rSelectedFiles, rPendingNewTags, coverage);

	std::map<std::string, int> imageCounts;
	for (size_t i = 0; i < coverage.size(); ++i)
	{
		imageCounts[coverage[i].sTag] = coverage[i].nPositivePendingFiles;
	}

	for (std::set<std::string>::const_iterator it = newTagSet.begin();
		it != newTagSet.end(); ++it)
	{
		DeepDanbooruTrainTagOutcomeRow row;
		row.sTag              = *it;
		row.nSelectedImages   = imageCounts[*it];
		rOut.newTags.push_back(row);
	}

	for (size_t i = 0; i < coverage.size(); ++i)
	{
		const PendingTagCoverage& cov = coverage[i];
		if (newTagSet.find(cov.sTag) != newTagSet.end())
		{
			continue;
		}
		if (cov.nPositivePendingFiles <= 0)
		{
			continue;
		}
		if (!TagNameExistsInTagsFile(cov.sTag))
		{
			continue;
		}

		DeepDanbooruTrainTagOutcomeRow row;
		row.sTag            = cov.sTag;
		row.nSelectedImages = cov.nPositivePendingFiles;
		rOut.fineTunedTags.push_back(row);
	}

	std::sort(
		rOut.newTags.begin(),
		rOut.newTags.end(),
		[](const DeepDanbooruTrainTagOutcomeRow& a, const DeepDanbooruTrainTagOutcomeRow& b)
		{
			if (a.nSelectedImages != b.nSelectedImages)
			{
				return a.nSelectedImages < b.nSelectedImages;
			}
			return a.sTag < b.sTag;
		});
	std::sort(
		rOut.fineTunedTags.begin(),
		rOut.fineTunedTags.end(),
		[](const DeepDanbooruTrainTagOutcomeRow& a, const DeepDanbooruTrainTagOutcomeRow& b)
		{
			if (a.nSelectedImages != b.nSelectedImages)
			{
				return a.nSelectedImages < b.nSelectedImages;
			}
			return a.sTag < b.sTag;
		});

	rOut.bWillAppendTagsTxt = !tagsToAdd.empty();
}

DeepDanbooruTrainParams ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags)
{
	DeepDanbooruTrainPreview preview;
	preview.bModelExists = false;
	{
		const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
		ifstream modelFile(cfg.ModelPath().c_str());
		preview.bModelExists = modelFile.good();
	}
	preview.recommended.nTrainingDbImages = 0;
	preview.recommended.bBlocked            = (0 == nPendingFiles && 0 == nPendingTags);
	if (!preview.recommended.bBlocked)
	{
		const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
		const DeepDanbooruProjectTrainingContext ctx = cfg.LoadProjectTrainingContext();
		preview.recommended.nTrainingDbImages = DeepDanbooruConfig::CountTrainingDbImages(
			ctx.sTrainingDatabasePath,
			ctx.nMinimumTagCount);
	}
	preview.recommended.bBlocked = (0 == nPendingFiles && 0 == nPendingTags);
	preview.readiness.nPendingFiles     = nPendingFiles;
	preview.readiness.nPendingTags      = nPendingTags;
	preview.readiness.bModelExists      = preview.bModelExists;
	preview.readiness.nTrainingDbImages = preview.recommended.nTrainingDbImages;
	preview.readiness.eLevel = preview.recommended.bBlocked
		? DeepDanbooruTrainReadinessLevel::Blocked
		: DeepDanbooruTrainReadinessLevel::Good;
	return ComputeRecommendedTrainParams(preview);
}

DeepDanbooruTrainParams ComputeRecommendedTrainParams(
	const DeepDanbooruTrainPreview& rPreview)
{
	DeepDanbooruTrainParams params;
	params.nEpochCount       = 1;
	params.fLearningRate     = 0.001f;
	params.bBlocked          = (DeepDanbooruTrainReadinessLevel::Blocked == rPreview.readiness.eLevel);
	params.nTrainingDbImages = rPreview.recommended.nTrainingDbImages;
	params.nMaxEpochCount    = 10;
	params.bHeadOnly         = false;
	params.bNewImagesOnly    = false;
	params.bSkipCheckpoints  = false;

	if (params.bBlocked)
	{
		return params;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const DeepDanbooruProjectTrainingContext ctx = cfg.LoadProjectTrainingContext();
	params.nMaxEpochCount = (ctx.nProjectEpochCount > 0) ? ctx.nProjectEpochCount : 10;
	if (params.nTrainingDbImages <= 0)
	{
		params.nTrainingDbImages = DeepDanbooruConfig::CountTrainingDbImages(
			ctx.sTrainingDatabasePath,
			ctx.nMinimumTagCount);
	}

	ifstream modelFile(cfg.ModelPath().c_str());
	const bool bModelExists = modelFile.good();

	ApplyTrainParamTiers(
		params,
		rPreview.readiness.nPendingFiles,
		rPreview.readiness.nPendingTags,
		bModelExists,
		rPreview.readiness);
	return params;
}

DeepDanbooruTrainPreview BuildDeepDanbooruTrainPreview()
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	DeepDanbooruTrainPreview preview;
	preview.sProjectPath  = cfg.ProjectPath();
	preview.sModelPath    = cfg.ModelPath();
	preview.sDatabasePath = cfg.DatabasePath();
	preview.sImagesDir    = cfg.ImagesDir();
	preview.sPythonPath   = cfg.PythonPath();

	ifstream modelFile(preview.sModelPath.c_str());
	preview.bModelExists = modelFile.good();

	CDeepDanbooruManager& mgr = CDeepDanbooruManager::instance();
	mgr.RefreshPending();

	std::vector<PFile> pendingFiles;
	vector<PFile>* pFiles = mgr.GetNewFiles();
	if (NULL != pFiles)
	{
		for (size_t i = 0; i < pFiles->size(); ++i)
		{
			PFile pFile = (*pFiles)[i];
			if (NULL == pFile)
			{
				continue;
			}
			pendingFiles.push_back(pFile);

			PendingFileTrainEntry entry;
			entry.pFile      = pFile;
			entry.sFilePath = pFile->GetFilePath();
			char szLine[DD_FEEDBACK_LINE_BUF_SIZE];
			snprintf(
				szLine,
				sizeof(szLine),
				"%s (%d tags)",
				pFile->GetBaseName().c_str(),
				static_cast<int>(pFile->getTags().size()));
			entry.sDisplayLine = szLine;
			preview.pendingFiles.push_back(entry);

			preview.pendingFileLines.push_back(szLine);
		}
	}

	vector<PTag>* pTags = mgr.GetNewTags();
	if (NULL != pTags)
	{
		for (size_t i = 0; i < pTags->size(); ++i)
		{
			PTag pTag = (*pTags)[i];
			if (NULL != pTag)
			{
				preview.pendingTagNames.push_back(pTag->getName());
			}
		}
	}

	BuildPendingTagCoverage(pendingFiles, preview.pendingTagNames, preview.pendingTagCoverage);

	std::set<std::string> allSelectedPaths;
	for (size_t i = 0; i < preview.pendingFiles.size(); ++i)
	{
		allSelectedPaths.insert(preview.pendingFiles[i].sFilePath);
	}
	UpdatePendingFileTrainEntries(
		preview.pendingFiles,
		allSelectedPaths,
		preview.pendingTagCoverage,
		preview.pendingTagNames);

	const DeepDanbooruProjectTrainingContext ctx = cfg.LoadProjectTrainingContext();
	preview.recommended.nTrainingDbImages = DeepDanbooruConfig::CountTrainingDbImages(
		ctx.sTrainingDatabasePath,
		ctx.nMinimumTagCount);
	preview.recommended.bBlocked = (pendingFiles.empty() && preview.pendingTagNames.empty());

	preview.primaryFeedback = TagFeedbackStore::instance().CollectPrimaryFeedbackSummary(
		cfg.LastDdTrainAt());

	std::map<std::string, int> feedbackAccepts;
	std::map<std::string, int> feedbackRejects;
	for (size_t i = 0; i < preview.primaryFeedback.latestSessionRows.size(); ++i)
	{
		const CAiFeedbackRow& row = preview.primaryFeedback.latestSessionRows[i];
		if (row.bAccepted)
		{
			++feedbackAccepts[row.sImagePath];
		}
		else
		{
			++feedbackRejects[row.sImagePath];
		}
	}

	for (size_t i = 0; i < pendingFiles.size(); ++i)
	{
		PFile pFile = pendingFiles[i];
		if (NULL == pFile)
		{
			continue;
		}
		const std::string sPath = pFile->GetFilePath();
		char szLine[DD_PREVIEW_LINE_BUF_SIZE];
		const int nAccepts = feedbackAccepts[sPath];
		const int nRejects = feedbackRejects[sPath];
		if (nAccepts > 0 || nRejects > 0)
		{
			snprintf(
				szLine,
				sizeof(szLine),
				"%s - sync %d catalog tags; last session %d accept, %d reject",
				pFile->GetBaseName().c_str(),
				static_cast<int>(pFile->getTags().size()),
				nAccepts,
				nRejects);
		}
		else
		{
			snprintf(
				szLine,
				sizeof(szLine),
				"%s - sync %d catalog tags",
				pFile->GetBaseName().c_str(),
				static_cast<int>(pFile->getTags().size()));
		}
		preview.primaryFeedbackFileLines.push_back(szLine);
	}

	preview.readiness = AssessDeepDanbooruTrainReadiness(preview, pendingFiles, false);
	preview.recommended = ComputeRecommendedTrainParams(preview);
	return preview;
}

namespace {

std::vector<PFile> ResolveSelectedPendingFiles(
	const std::vector<std::string>& rSelectedPaths,
	const std::vector<PFile>&       rPendingFiles)
{
	std::vector<PFile> selected;
	for (size_t i = 0; i < rSelectedPaths.size(); ++i)
	{
		const std::string& sPath = rSelectedPaths[i];
		for (size_t j = 0; j < rPendingFiles.size(); ++j)
		{
			PFile pFile = rPendingFiles[j];
			if (NULL != pFile && pFile->GetFilePath() == sPath)
			{
				selected.push_back(pFile);
				break;
			}
		}
	}
	return selected;
}

const char* const TRAIN_UNDO_PRE_SUFFIX  = ".taggin_undo_pre";
const char* const TRAIN_UNDO_POST_SUFFIX = ".taggin_undo_post";

bool FileExistsOnDisk(const string& sPath)
{
	ifstream f(sPath.c_str(), ios::binary);
	return f.good();
}

bool CopyFileOnDisk(const string& sSrc, const string& sDest)
{
	ifstream src(sSrc.c_str(), ios::binary);
	ofstream dst(sDest.c_str(), ios::binary);
	if (!src || !dst)
	{
		return false;
	}
	dst << src.rdbuf();
	return dst.good();
}

string ResolveTrainingImageDestPath(PFile pFile)
{
	if (NULL == pFile)
	{
		return string();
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

	return JoinPath(JoinPath(cfg.ImagesDir(), string(cszPrefix)), sFileName);
}

bool ReadTrainingDbRow(const string& sMd5, DeepDanbooruTrainDbRowSnapshot& outRow)
{
	outRow.sMd5              = sMd5;
	outRow.bRowExisted       = false;
	outRow.sTagString        = string();
	outRow.nTagCountGeneral  = 0;
	outRow.sFileExt          = string();

	if (sMd5.empty())
	{
		return false;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	sqlite3* pDb = NULL;
	if (sqlite3_open(cfg.DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		return false;
	}

	if (!EnsureTrainingDatabaseSchema(pDb))
	{
		sqlite3_close(pDb);
		return false;
	}

	const char* pszSql =
		"SELECT tag_string, tag_count_general, file_ext FROM posts WHERE md5 = ?;";
	sqlite3_stmt* pStmt = NULL;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) != SQLITE_OK)
	{
		sqlite3_close(pDb);
		return false;
	}

	sqlite3_bind_text(pStmt, 1, sMd5.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		outRow.bRowExisted = true;
		const unsigned char* pszTags = sqlite3_column_text(pStmt, 0);
		outRow.sTagString = (NULL != pszTags)
			? string(reinterpret_cast<const char*>(pszTags))
			: string();
		outRow.nTagCountGeneral = sqlite3_column_int(pStmt, 1);
		const unsigned char* pszExt = sqlite3_column_text(pStmt, 2);
		outRow.sFileExt = (NULL != pszExt)
			? string(reinterpret_cast<const char*>(pszExt))
			: string();
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
	return true;
}

bool ApplyTrainingDbRow(const DeepDanbooruTrainDbRowSnapshot& row)
{
	if (row.sMd5.empty())
	{
		return false;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	sqlite3* pDb = NULL;
	if (sqlite3_open(cfg.DatabasePath().c_str(), &pDb) != SQLITE_OK)
	{
		return false;
	}

	if (!EnsureTrainingDatabaseSchema(pDb))
	{
		sqlite3_close(pDb);
		return false;
	}

	if (!row.bRowExisted)
	{
		const char* pszDelete = "DELETE FROM posts WHERE md5 = ?;";
		sqlite3_stmt* pDelete = NULL;
		if (sqlite3_prepare_v2(pDb, pszDelete, -1, &pDelete, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(pDelete, 1, row.sMd5.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_step(pDelete);
		}
		sqlite3_finalize(pDelete);
	}
	else
	{
		char szTagCount[32];
		snprintf(szTagCount, sizeof(szTagCount), "%d", row.nTagCountGeneral);

		const char* pszUpdate =
			"UPDATE posts SET tag_string = ?, tag_count_general = ?, file_ext = ? "
			"WHERE md5 = ?;";
		sqlite3_stmt* pUpdate = NULL;
		bool bUpdated = false;
		if (sqlite3_prepare_v2(pDb, pszUpdate, -1, &pUpdate, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(pUpdate, 1, row.sTagString.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pUpdate, 2, szTagCount, -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pUpdate, 3, row.sFileExt.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(pUpdate, 4, row.sMd5.c_str(), -1, SQLITE_TRANSIENT);
			bUpdated = (sqlite3_step(pUpdate) == SQLITE_DONE && sqlite3_changes(pDb) > 0);
		}
		sqlite3_finalize(pUpdate);

		if (!bUpdated)
		{
			const char* pszInsert =
				"INSERT INTO posts (md5, file_ext, tag_string, tag_count_general) "
				"VALUES (?, ?, ?, ?);";
			sqlite3_stmt* pInsert = NULL;
			if (sqlite3_prepare_v2(pDb, pszInsert, -1, &pInsert, NULL) == SQLITE_OK)
			{
				sqlite3_bind_text(pInsert, 1, row.sMd5.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pInsert, 2, row.sFileExt.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pInsert, 3, row.sTagString.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(pInsert, 4, szTagCount, -1, SQLITE_TRANSIENT);
				sqlite3_step(pInsert);
			}
			sqlite3_finalize(pInsert);
		}
	}

	sqlite3_close(pDb);
	return true;
}

void CapturePendingState(
	const vector<PFile>& pendingFiles,
	const vector<PTag>&  pendingTags,
	vector<string>&      outPaths,
	vector<string>&      outTagNames)
{
	outPaths.clear();
	outTagNames.clear();
	for (size_t i = 0; i < pendingFiles.size(); ++i)
	{
		if (NULL != pendingFiles[i])
		{
			outPaths.push_back(pendingFiles[i]->GetFilePath());
		}
	}
	for (size_t i = 0; i < pendingTags.size(); ++i)
	{
		if (NULL != pendingTags[i])
		{
			outTagNames.push_back(pendingTags[i]->getName());
		}
	}
}

void FillPreTrainSnapshot(
	const vector<PFile>&          selectedFiles,
	const vector<string>&         tagsToAdd,
	const vector<PFile>&          allPendingFiles,
	const vector<PTag>&           allPendingTags,
	DeepDanbooruTrainSnapshot&    outSnap)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	outSnap.sLastPrimaryTrainAt     = cfg.LastDdTrainAt();
	outSnap.bLastTrainHeadOnly = cfg.LastTrainHeadOnly();
	CapturePendingState(
		allPendingFiles,
		allPendingTags,
		outSnap.pendingFilePaths,
		outSnap.pendingTagNames);
	outSnap.tagsAddedToTagsTxt = tagsToAdd;

	const string sModelPath = cfg.ModelPath();
	const string sTagsPath  = cfg.TagsFilePath();
	outSnap.bHadModelBeforeTrain = FileExistsOnDisk(sModelPath);
	outSnap.sModelBackupPath     = sModelPath + TRAIN_UNDO_PRE_SUFFIX;
	outSnap.sTagsBackupPath      = sTagsPath + TRAIN_UNDO_PRE_SUFFIX;

	if (outSnap.bHadModelBeforeTrain)
	{
		CopyFileOnDisk(sModelPath, outSnap.sModelBackupPath);
	}
	if (FileExistsOnDisk(sTagsPath))
	{
		CopyFileOnDisk(sTagsPath, outSnap.sTagsBackupPath);
	}

	outSnap.files.clear();
	outSnap.files.reserve(selectedFiles.size());
	for (size_t i = 0; i < selectedFiles.size(); ++i)
	{
		PFile pFile = selectedFiles[i];
		if (NULL == pFile)
		{
			continue;
		}

		DeepDanbooruTrainFileSnapshot fileSnap;
		fileSnap.sCatalogFilePath     = pFile->GetFilePath();
		fileSnap.sTrainingImagePath   = ResolveTrainingImageDestPath(pFile);
		fileSnap.bCopiedTrainingImage = false;
		ReadTrainingDbRow(pFile->GetFileName(), fileSnap.dbRow);
		outSnap.files.push_back(fileSnap);
	}
}

void FillPostTrainSnapshot(
	CDeepDanbooruManager&            mgr,
	const DeepDanbooruTrainSnapshot& beforeSnap,
	DeepDanbooruTrainSnapshot&       outSnap)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	outSnap.sLastPrimaryTrainAt     = cfg.LastDdTrainAt();
	outSnap.bLastTrainHeadOnly = cfg.LastTrainHeadOnly();
	CapturePendingState(
		*mgr.GetNewFiles(),
		*mgr.GetNewTags(),
		outSnap.pendingFilePaths,
		outSnap.pendingTagNames);
	outSnap.tagsAddedToTagsTxt = beforeSnap.tagsAddedToTagsTxt;

	const string sModelPath = cfg.ModelPath();
	const string sTagsPath  = cfg.TagsFilePath();
	outSnap.bHadModelBeforeTrain = FileExistsOnDisk(sModelPath);
	outSnap.sModelBackupPath     = sModelPath + TRAIN_UNDO_POST_SUFFIX;
	outSnap.sTagsBackupPath      = sTagsPath + TRAIN_UNDO_POST_SUFFIX;

	if (outSnap.bHadModelBeforeTrain)
	{
		CopyFileOnDisk(sModelPath, outSnap.sModelBackupPath);
	}
	if (FileExistsOnDisk(sTagsPath))
	{
		CopyFileOnDisk(sTagsPath, outSnap.sTagsBackupPath);
	}

	outSnap.files.clear();
	outSnap.files.reserve(beforeSnap.files.size());
	for (size_t i = 0; i < beforeSnap.files.size(); ++i)
	{
		DeepDanbooruTrainFileSnapshot fileSnap = beforeSnap.files[i];
		PFile pFile = FindFileByPath(fileSnap.sCatalogFilePath);
		if (NULL != pFile)
		{
			ReadTrainingDbRow(pFile->GetFileName(), fileSnap.dbRow);
		}
		outSnap.files.push_back(fileSnap);
	}
}

bool ApplyDeepDanbooruTrainSnapshotImpl(const DeepDanbooruTrainSnapshot& snapshot)
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const string sModelPath = cfg.ModelPath();
	const string sTagsPath  = cfg.TagsFilePath();

	if (snapshot.bHadModelBeforeTrain)
	{
		if (!FileExistsOnDisk(snapshot.sModelBackupPath)
			|| !CopyFileOnDisk(snapshot.sModelBackupPath, sModelPath))
		{
			LOGERR("DeepDanbooru undo: failed to restore model from backup.");
			return false;
		}
	}
	else if (FileExistsOnDisk(sModelPath))
	{
		remove(sModelPath.c_str());
	}

	if (!FileExistsOnDisk(snapshot.sTagsBackupPath)
		|| !CopyFileOnDisk(snapshot.sTagsBackupPath, sTagsPath))
	{
		LOGERR("DeepDanbooru undo: failed to restore tags.txt from backup.");
		return false;
	}

	const bool bPostTrainState =
		snapshot.sModelBackupPath.size() >= strlen(TRAIN_UNDO_POST_SUFFIX)
		&& 0 == snapshot.sModelBackupPath.compare(
			snapshot.sModelBackupPath.size() - strlen(TRAIN_UNDO_POST_SUFFIX),
			string::npos,
			TRAIN_UNDO_POST_SUFFIX);

	for (size_t i = 0; i < snapshot.files.size(); ++i)
	{
		const DeepDanbooruTrainFileSnapshot& fileSnap = snapshot.files[i];
		if (!ApplyTrainingDbRow(fileSnap.dbRow))
		{
			LOGWARN(
				"DeepDanbooru undo: failed to restore training DB row for [%s].",
				fileSnap.sCatalogFilePath.c_str());
		}

		if (bPostTrainState)
		{
			if (fileSnap.bCopiedTrainingImage && !fileSnap.sCatalogFilePath.empty())
			{
				PFile pFile = FindFileByPath(fileSnap.sCatalogFilePath);
				if (NULL != pFile)
				{
					CopyFileToDeepDanbooruTrainingDirectory(pFile);
				}
			}
		}
		else if (fileSnap.bCopiedTrainingImage
			&& !fileSnap.sTrainingImagePath.empty()
			&& FileExistsOnDisk(fileSnap.sTrainingImagePath))
		{
			remove(fileSnap.sTrainingImagePath.c_str());
		}
	}

	CDeepDanbooruManager::instance().RestorePendingQueue(
		snapshot.pendingFilePaths,
		snapshot.pendingTagNames);

	DeepDanbooruConfig& cfgMut = DeepDanbooruConfig::instance();
	cfgMut.SetLastTrainHeadOnly(snapshot.bLastTrainHeadOnly);
	cfgMut.SetLastDdTrainAt(snapshot.sLastPrimaryTrainAt);
	cfgMut.InvalidateModelBackupCache();
	cfgMut.Save();
	return true;
}

} // namespace

bool DeepDanbooruApplyTrainSnapshot(const DeepDanbooruTrainSnapshot& snapshot)
{
	return ApplyDeepDanbooruTrainSnapshotImpl(snapshot);
}

bool CDeepDanbooruManager::SyncAndTrain(const DeepDanbooruTrainParams& params)
{
	AiThreadSafety::Lock guard;
	if (params.bBlocked)
	{
		LOGWARN("DeepDanbooru training blocked: no pending file or tag changes.");
		return false;
	}

	RefreshPending();

	if (params.selectedFilePaths.empty())
	{
		LOGWARN("DeepDanbooru training blocked: no files selected.");
		return false;
	}

	std::vector<PFile> selectedFiles = ResolveSelectedPendingFiles(
		params.selectedFilePaths,
		m_NewFiles);
	if (selectedFiles.empty())
	{
		LOGWARN("DeepDanbooru training blocked: selected files are missing or stale.");
		return false;
	}

	const std::vector<std::string> tagsToAdd = [&]() -> std::vector<std::string>
	{
		std::vector<std::string> pendingNewTagNames;
		for (size_t i = 0; i < m_NewTags.size(); ++i)
		{
			if (NULL != m_NewTags[i])
			{
				pendingNewTagNames.push_back(m_NewTags[i]->getName());
			}
		}
		return CollectNewTagsOnFiles(selectedFiles, pendingNewTagNames);
	}();

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const string sPendingManifest = PendingImagesManifestPath(cfg.DatabasePath());
	if (params.bNewImagesOnly)
	{
		WritePendingImagesManifest(selectedFiles, sPendingManifest);
	}

	DeepDanbooruTrainHistoryPayload historyPayload;
	FillPreTrainSnapshot(
		selectedFiles,
		tagsToAdd,
		m_NewFiles,
		m_NewTags,
		historyPayload.before);

	for (size_t i = 0; i < selectedFiles.size(); ++i)
	{
		PFile pFile = selectedFiles[i];
		if (NULL == pFile)
		{
			continue;
		}

		DeepDanbooruTrainFileSnapshot* pFileSnap = NULL;
		for (size_t j = 0; j < historyPayload.before.files.size(); ++j)
		{
			if (historyPayload.before.files[j].sCatalogFilePath == pFile->GetFilePath())
			{
				pFileSnap = &historyPayload.before.files[j];
				break;
			}
		}
		if (NULL == pFileSnap)
		{
			continue;
		}

		const bool bImageExistedBefore = FileExistsOnDisk(pFileSnap->sTrainingImagePath);

		if (!CopyFileToDeepDanbooruTrainingDirectory(pFile))
		{
			LOGERR(
				"Failed to copy file [%s] to DeepDanbooru training directory.",
				pFile->GetFilePath().c_str());
			continue;
		}

		pFileSnap->bCopiedTrainingImage =
			!bImageExistedBefore && FileExistsOnDisk(pFileSnap->sTrainingImagePath);
		DeepDanbooruAddFileToDatabase(pFile);
	}

	for (size_t i = 0; i < tagsToAdd.size(); ++i)
	{
		PTag pTag = FindTagByName(tagsToAdd[i]);
		if (NULL != pTag)
		{
			DeepDanbooruAddTagToTagsTextFileIfNotExist(pTag);
		}
	}

	if (!DeepDanbooruExpandModel())
	{
		LOGERR(
			"DeepDanbooru model expansion failed. Training aborted to keep "
			"tags.txt and model output dimensions aligned.");
		return false;
	}

	const bool bTrained = DeepDanbooruTrain(params);
	if (bTrained)
	{
		for (size_t i = 0; i < selectedFiles.size(); ++i)
		{
			RemoveNewFile(selectedFiles[i]);
		}
		for (size_t i = 0; i < tagsToAdd.size(); ++i)
		{
			PTag pTag = FindTagByName(tagsToAdd[i]);
			if (NULL != pTag)
			{
				RemoveNewTag(pTag);
			}
		}
		SavePendingToDisk();

		DeepDanbooruConfig& cfgMut = DeepDanbooruConfig::instance();
		cfgMut.SetLastTrainHeadOnly(params.bHeadOnly);
		cfgMut.SetLastDdTrainAt(wxDateTime::UNow().FormatISOCombined().ToStdString());
		cfgMut.Save();

		FillPostTrainSnapshot(*this, historyPayload.before, historyPayload.after);
		HistoryManager::instance().RecordDeepDanbooruTrain(historyPayload);
	}
	return bTrained;
}

bool DeepDanbooruDoesTagExist(Tag* pTag)
{
	return CDeepDanbooruManager::instance().DoesTagExist(pTag);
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
		LOGERR("DeepDanbooru: Failed to open tags file [%s]", sTagsPath.c_str());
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

	/* Primary suggestion model InvalidateVocabularyCache() clears the manager
	   tags.txt cache; CAiManager also drops its union bookkeeping.
	   TODO: replace with an event bus when available. */
	CAiManager::instance().InvalidateVocabularyCache(
		EAiVocabularyInvalidateTarget::Primary);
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
		LOGERR("DeepDanbooru: Failed to open database [%s]", cfg.DatabasePath().c_str());
		return;
	}

	if (!EnsureTrainingDatabaseSchema(pDb))
	{
		sqlite3_close(pDb);
		return;
	}

	const char* pszSelectSql = "SELECT id FROM posts WHERE md5 = ?;";
	sqlite3_stmt* pSelect = NULL;
	if (sqlite3_prepare_v2(pDb, pszSelectSql, -1, &pSelect, NULL) != SQLITE_OK)
	{
		LOGERR(
			"DeepDanbooru: Failed to prepare database query: %s",
			sqlite3_errmsg(pDb));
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
	oss << "expand-model "
		<< QuotePathForCmd(cfg.ProjectPath());

	wxArrayString outLines;
	const long nExit = RunDeepDanbooruModule(oss.str(), outLines);
	if (nExit < 0)
	{
		LOGERR("Failed to start DeepDanbooru expand-model process.");
		return false;
	}
	if (0 != nExit)
	{
		const std::string sDetail = FormatSubprocessOutputTail(outLines);
		if (!sDetail.empty())
		{
			LOGERR(
				"DeepDanbooru expand-model exited with code %ld: %s",
				nExit,
				sDetail.c_str());
		}
		else
		{
			LOGERR(
				"DeepDanbooru expand-model exited with code %ld. "
				"Check that tags.txt matches the model head size.",
				nExit);
		}
		return false;
	}
	return true;
}

bool DeepDanbooruTrain(const DeepDanbooruTrainParams& params)
{
	if (params.bBlocked)
	{
		LOGWARN("DeepDanbooru training blocked: no pending file or tag changes.");
		return false;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	ostringstream oss;
	oss << "train-project "
		<< QuotePathForCmd(cfg.ProjectPath());

	ifstream modelFile(cfg.ModelPath().c_str());
	if (modelFile.good())
	{
		oss << " --source-model " << QuotePathForCmd(cfg.ModelPath());
	}

	oss << " --epoch-count " << params.nEpochCount;
	oss.precision(9);
	oss << " --learning-rate " << params.fLearningRate;

	if (params.bHeadOnly)
	{
		oss << " --head-only";
	}
	if (params.bNewImagesOnly)
	{
		const string sManifest = PendingImagesManifestPath(cfg.DatabasePath());
		oss << " --new-images-file " << QuotePathForCmd(sManifest);
	}
	if (params.bSkipCheckpoints || params.bHeadOnly)
	{
		oss << " --skip-checkpoints";
	}

	wxArrayString outLines;
	const long nExit = RunDeepDanbooruModule(oss.str(), outLines);
	if (nExit < 0)
	{
		LOGERR("Failed to start DeepDanbooru training process.");
		return false;
	}
	if (0 != nExit)
	{
		const std::string sDetail = FormatSubprocessOutputTail(outLines);
		if (!sDetail.empty())
		{
			LOGERR(
				"DeepDanbooru train-project exited with code %ld: %s",
				nExit,
				sDetail.c_str());
		}
		else
		{
			LOGERR("DeepDanbooru train-project exited with code %ld.", nExit);
		}
		return false;
	}
	return true;
}

vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateDanbooru(PFile pFile)
{
	vector<DeepDanbooruTagSuggestion> suggestions;
	if (NULL == pFile)
	{
		return suggestions;
	}

	if (TryInterrogateWithCamJson(pFile, suggestions))
	{
		return suggestions;
	}

	DeepDanbooruConfig::instance().EnsureDefaults();
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	ostringstream oss;
	oss << "evaluate "
		<< QuotePathForCmd(pFile->GetFilePath())
		<< " --project-path "
		<< QuotePathForCmd(cfg.ProjectPath())
		<< " --threshold 0.0"
		<< " --allow-gpu";

	wxArrayString outLines;
	const long nRc = RunDeepDanbooruModule(oss.str(), outLines);
	if (nRc < 0)
	{
		LOGERR("Failed to start DeepDanbooru evaluate process.");
		return suggestions;
	}
	if (0 != nRc)
	{
		const std::string sDetail = FormatSubprocessOutputTail(outLines);
		if (!sDetail.empty())
		{
			LOGERR(
				"DeepDanbooru evaluate exited with code %ld: %s",
				nRc,
				sDetail.c_str());
		}
		else
		{
			LOGERR(
				"DeepDanbooru evaluate exited with code %ld. "
				"If tags.txt has more entries than the model output, run expand-model.",
				nRc);
		}
		return suggestions;
	}

	for (size_t nLine = 0; nLine < outLines.GetCount(); ++nLine)
	{
		const string sLine = outLines[nLine].ToStdString();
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

CLocalizeTagsResult DeepDanbooruLocalizeTags(
	PFile                          pFile,
	const std::vector<std::string>& rTagNames)
{
	CLocalizeTagsResult result;
	if (NULL == pFile || rTagNames.empty())
	{
		return result;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	wxFileName fnTemp;
	fnTemp.AssignTempFileName(wxT("taggin_dd_tags_"));
	const std::string sTagsFile = fnTemp.GetFullPath().ToStdString();
	{
		std::ofstream out(sTagsFile.c_str());
		if (!out)
		{
			return result;
		}
		for (size_t i = 0; i < rTagNames.size(); ++i)
		{
			if (!rTagNames[i].empty())
			{
				out << rTagNames[i] << '\n';
			}
		}
	}

	std::ostringstream oss;
	oss << "--mode localize"
		<< " --project-path " << QuotePathForCmd(cfg.ProjectPath())
		<< " --image " << QuotePathForCmd(pFile->GetFilePath())
		<< " --tags-file " << QuotePathForCmd(sTagsFile)
		<< " --allow-gpu";

	wxArrayString outLines;
	const long nRc = RunTagginDdLocalizeScript(oss.str(), outLines);
	wxRemoveFile(fnTemp.GetFullPath());
	if (0 != nRc)
	{
		LOGWARN("DeepDanbooru CAM localize exited with code %ld.", nRc);
		return result;
	}

	const std::string sJson = JoinWxArrayLines(outLines);
	if (!SpatialCamJson::ParseLocalizeJson(sJson, result))
	{
		LOGWARN("DeepDanbooru CAM localize JSON parse failed.");
	}
	return result;
}

vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateImage(PFile pFile)
{
	return AiTypeAdapters::FromNeutral(
		CAiManager::instance().Interrogate(pFile).suggestions);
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
		LOGERR("Failed to copy image to [%s]", sDestPath.c_str());
		return false;
	}

	dst << src.rdbuf();
	return true;
}
