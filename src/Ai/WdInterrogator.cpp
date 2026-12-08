#include "Ai/WdInterrogator.h"

#include "Ai/WdSuggestionJson.h"
#include "Ai/WdTagNames.h"
#include "BufferSizes.h"
#include "DeepDanbooruConfig.h"
#include "logging/Logging.h"

#include <fstream>
#include <mutex>
#include <sstream>
#include <vector>

#include <wx/arrstr.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace {

const char* const kDefaultModelRepo = "SmilingWolf/wd-vit-large-tagger-v3";
const char* const kModelOnnxName    = "model.onnx";
const char* const kLabelsCsvName    = "selected_tags.csv";
const char* const kSourceId         = "wd-v3";

std::mutex              g_vocabMutex;
std::vector<std::string> g_vocabTags;
std::string             g_vocabCacheKey;
bool                    g_bVocabLoaded = false;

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

long RunPythonScript(
	const std::string& sPythonExe,
	const std::string& sScriptPath,
	const std::string& sArgs,
	wxArrayString&     outLines)
{
	SECURITY_ATTRIBUTES sa;
	ZeroMemory(&sa, sizeof(sa));
	sa.nLength        = sizeof(sa);
	sa.bInheritHandle = TRUE;

	HANDLE hStdoutRead  = NULL;
	HANDLE hStdoutWrite = NULL;
	if (!CreatePipe(&hStdoutRead, &hStdoutWrite, &sa, 0))
	{
		return -1;
	}
	SetHandleInformation(hStdoutRead, HANDLE_FLAG_INHERIT, 0);

	STARTUPINFOW si;
	ZeroMemory(&si, sizeof(si));
	si.cb          = sizeof(si);
	si.dwFlags     = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	si.hStdOutput  = hStdoutWrite;
	si.hStdError   = hStdoutWrite;
	si.hStdInput   = GetStdHandle(STD_INPUT_HANDLE);

	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));

	std::ostringstream oss;
	oss << QuotePathForCmd(sPythonExe) << ' '
		<< QuotePathForCmd(sScriptPath) << ' ' << sArgs;
	const std::string sCmdLine = oss.str();
	const std::wstring sCmdWide = Utf8ToWide(sCmdLine);
	std::vector<wchar_t> cmdBuf(sCmdWide.begin(), sCmdWide.end());
	cmdBuf.push_back(L'\0');

	if (!CreateProcessW(
			NULL,
			&cmdBuf[0],
			NULL,
			NULL,
			TRUE,
			CREATE_NO_WINDOW,
			NULL,
			NULL,
			&si,
			&pi))
	{
		CloseHandle(hStdoutWrite);
		CloseHandle(hStdoutRead);
		return -1;
	}
	CloseHandle(hStdoutWrite);

	std::string sAccum;
	char        buffer[WD_SUBPROCESS_READ_BUF_SIZE];
	DWORD       dwRead = 0;
	while (ReadFile(hStdoutRead, buffer, sizeof(buffer) - 1, &dwRead, NULL) && dwRead > 0)
	{
		buffer[dwRead] = '\0';
		sAccum += buffer;
	}
	AppendTextAsOutputLines(sAccum, outLines);
	CloseHandle(hStdoutRead);

	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD dwExit = 1;
	GetExitCodeProcess(pi.hProcess, &dwExit);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	return static_cast<long>(dwExit);
}
#else
long RunPythonScript(
	const std::string& sPythonExe,
	const std::string& sScriptPath,
	const std::string& sArgs,
	wxArrayString&     outLines)
{
	std::ostringstream oss;
	oss << QuotePathForCmd(sPythonExe) << ' '
		<< QuotePathForCmd(sScriptPath) << ' ' << sArgs;
	return wxExecute(
		wxString(oss.str().c_str(), wxConvUTF8),
		outLines,
		wxEXEC_SYNC | wxEXEC_HIDE_CONSOLE);
}
#endif

std::string JoinWxArrayLines(const wxArrayString& rLines)
{
	std::ostringstream oss;
	for (size_t i = 0; i < rLines.GetCount(); ++i)
	{
		if (0 != i)
		{
			oss << '\n';
		}
		oss << rLines[i].ToUTF8();
	}
	return oss.str();
}

bool LoadVocabularyFromCsv(const std::string& sCsvPath, std::vector<std::string>& rOut)
{
	rOut.clear();
	std::ifstream in(sCsvPath.c_str());
	if (!in)
	{
		return false;
	}

	std::string sLine;
	bool        bHeader = true;
	while (std::getline(in, sLine))
	{
		if (bHeader)
		{
			bHeader = false;
			continue;
		}
		if (sLine.empty())
		{
			continue;
		}
		/* selected_tags.csv: tag_id,name,category,count */
		size_t nFirst = sLine.find(',');
		if (std::string::npos == nFirst)
		{
			continue;
		}
		size_t nSecond = sLine.find(',', nFirst + 1);
		if (std::string::npos == nSecond)
		{
			continue;
		}
		std::string sName = sLine.substr(nFirst + 1, nSecond - nFirst - 1);
		if (!sName.empty() && '"' == sName[0] && '"' == sName[sName.size() - 1] && sName.size() >= 2)
		{
			sName = sName.substr(1, sName.size() - 2);
		}
		const std::string sNorm = WdTagNames::Normalize(sName);
		if (!sNorm.empty())
		{
			rOut.push_back(sNorm);
		}
	}
	return !rOut.empty();
}

void EnsureVocabularyLocked()
{
	if (g_bVocabLoaded)
	{
		return;
	}

	const std::string sModelDir = Wd::ResolveModelDirectory();
	wxFileName fnCsv(wxString(sModelDir.c_str(), wxConvUTF8), wxString(kLabelsCsvName, wxConvUTF8));
	const std::string sCsvPath = fnCsv.GetFullPath().ToStdString();
	std::vector<std::string> tags;
	if (LoadVocabularyFromCsv(sCsvPath, tags))
	{
		g_vocabTags = tags;
		g_vocabCacheKey = sCsvPath + "|" + Wd::DefaultModelRepo();
		g_bVocabLoaded = true;
	}
}

} /* anonymous namespace */

namespace Wd
{

std::string DefaultModelRepo()
{
	return kDefaultModelRepo;
}

std::string ResolveScriptsDirectory()
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const std::string sConfigured = cfg.WdScriptsDir();
	if (!sConfigured.empty())
	{
		return sConfigured;
	}
	wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
	fn.SetFullName(wxEmptyString);
	fn.AppendDir(wxT("scripts"));
	fn.AppendDir(wxT("taggin_wd"));
	return fn.GetPath(wxPATH_GET_VOLUME, wxPATH_NATIVE).ToStdString();
}

std::string ResolveModelDirectory()
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const std::string sConfigured = cfg.WdModelDir();
	if (!sConfigured.empty())
	{
		return sConfigured;
	}

	wxFileName fn;
	fn.AssignDir(wxStandardPaths::Get().GetUserLocalDataDir());
	fn.AppendDir(wxT("WeDoALilTaggin"));
	fn.AppendDir(wxT("models"));
	fn.AppendDir(wxT("wd-vit-large-tagger-v3"));
	return fn.GetPath(wxPATH_GET_VOLUME, wxPATH_NATIVE).ToStdString();
}

std::vector<CTagSuggestion> InterrogateImage(PFile pFile)
{
	std::vector<CTagSuggestion> suggestions;
	if (NULL == pFile)
	{
		return suggestions;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	const std::string sScriptsDir = ResolveScriptsDirectory();
	wxFileName fnScript(
		wxString(sScriptsDir.c_str(), wxConvUTF8),
		wxT("interrogate.py"));
	const std::string sScriptPath = fnScript.GetFullPath().ToStdString();
	if (!fnScript.FileExists())
	{
		LOGERR("WD interrogate script missing: %s", sScriptPath.c_str());
		return suggestions;
	}

	const std::string sModelDir = ResolveModelDirectory();
	wxFileName::Mkdir(
		wxString(sModelDir.c_str(), wxConvUTF8),
		wxS_DIR_DEFAULT,
		wxPATH_MKDIR_FULL);

	const std::string sModelRepo = cfg.WdModelRepo().empty()
		? DefaultModelRepo()
		: cfg.WdModelRepo();
	const float fThreshold = cfg.DefaultThreshold();

	std::ostringstream ossArgs;
	ossArgs << "--image " << QuotePathForCmd(pFile->GetFilePath())
		<< " --model-repo " << QuotePathForCmd(sModelRepo)
		<< " --model-dir " << QuotePathForCmd(sModelDir)
		<< " --threshold " << fThreshold;

	wxArrayString outLines;
	const long nRc = RunPythonScript(
		cfg.PythonPath(),
		sScriptPath,
		ossArgs.str(),
		outLines);
	const std::string sJson = JoinWxArrayLines(outLines);
	std::string sError;
	if (!ParseSuggestionsJson(sJson, &suggestions, &sError))
	{
		if (!sError.empty())
		{
			LOGERR("WD interrogation failed: %s", sError.c_str());
		}
		else
		{
			LOGERR(
				"WD interrogation JSON parse failed (exit %ld).",
				nRc);
		}
		suggestions.clear();
		return suggestions;
	}
	if (!sError.empty())
	{
		LOGWARN("WD interrogation: %s", sError.c_str());
	}

	/* Refresh vocab after first successful model materialization. */
	{
		std::lock_guard<std::mutex> lock(g_vocabMutex);
		g_bVocabLoaded = false;
		EnsureVocabularyLocked();
	}

	(void)kSourceId;
	(void)kModelOnnxName;
	return suggestions;
}

const std::vector<std::string>& VocabularyTags()
{
	std::lock_guard<std::mutex> lock(g_vocabMutex);
	EnsureVocabularyLocked();
	return g_vocabTags;
}

std::string VocabularyCacheKey()
{
	std::lock_guard<std::mutex> lock(g_vocabMutex);
	EnsureVocabularyLocked();
	return g_vocabCacheKey;
}

void InvalidateVocabularyCache()
{
	std::lock_guard<std::mutex> lock(g_vocabMutex);
	g_vocabTags.clear();
	g_vocabCacheKey.clear();
	g_bVocabLoaded = false;
}

bool VocabularyContains(const std::string& sTag)
{
	const std::string sNorm = WdTagNames::Normalize(sTag);
	if (sNorm.empty())
	{
		return false;
	}
	std::lock_guard<std::mutex> lock(g_vocabMutex);
	EnsureVocabularyLocked();
	for (size_t i = 0; i < g_vocabTags.size(); ++i)
	{
		if (g_vocabTags[i] == sNorm)
		{
			return true;
		}
	}
	return false;
}

} /* namespace Wd */
