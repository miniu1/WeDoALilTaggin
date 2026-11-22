#include "ClipInterrogator.h"

#include "Ai/AiThreadSafety.h"
#include "BufferSizes.h"
#include "ClipManualTags.h"
#include "ClipProfiles.h"
#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "Models/DeepDanbooruModel.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"
#include "Top.h"
#include "Util.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

#include <wx/arrstr.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>

#if defined(_WIN32)
#include <windows.h>
#include "logging/Logging.h"
#endif

namespace {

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

std::string ResolveClipScriptsDir(const DeepDanbooruConfig& cfg)
{
	const std::string sConfigured = cfg.ClipScriptsDir();
	if (!sConfigured.empty())
	{
		return sConfigured;
	}
	wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
	fn.SetFullName(wxEmptyString);
	fn.AppendDir(wxT("scripts"));
	fn.AppendDir(wxT("taggin_clip"));
	/* Must pass wxPATH_GET_VOLUME: GetPath(wxPATH_NATIVE) is flags=0 and drops the drive. */
	return fn.GetPath(wxPATH_GET_VOLUME, wxPATH_NATIVE).ToStdString();
}

bool TagNameExistsInProjectTagsFile(const std::string& sTagName)
{
	CDeepDanbooruModel& ddModel = CDeepDanbooruModel::instance();
	ddModel.EnsureFresh();
	return ddModel.ContainsTag(sTagName);
}

bool WriteTagListFile(const std::string& sPath, const std::vector<std::string>& rTags)
{
	std::ofstream out(sPath.c_str());
	if (!out)
	{
		return false;
	}
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		out << rTags[i] << '\n';
	}
	return true;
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

	HANDLE hStdoutRead = NULL;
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
	char        buffer[CLIP_SUBPROCESS_READ_BUF_SIZE];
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
	return wxExecute(wxString(oss.str().c_str(), wxConvUTF8), outLines, wxEXEC_SYNC | wxEXEC_HIDE_CONSOLE);
}
#endif

float ParseJsonNumber(const std::string& sText, size_t nPos, size_t* pnEnd)
{
	if (NULL != pnEnd)
	{
		*pnEnd = nPos;
	}
	char* pEnd = NULL;
	const double dValue = strtod(sText.c_str() + nPos, &pEnd);
	if (NULL == pEnd || pEnd == sText.c_str() + nPos)
	{
		return 0.0f;
	}
	if (NULL != pnEnd)
	{
		*pnEnd = static_cast<size_t>(pEnd - sText.c_str());
	}
	return static_cast<float>(dValue);
}

std::string ParseJsonString(const std::string& sText, size_t nPos, size_t* pnEnd)
{
	if (NULL != pnEnd)
	{
		*pnEnd = nPos;
	}
	while (nPos < sText.size() && isspace(static_cast<unsigned char>(sText[nPos])))
	{
		++nPos;
	}
	if (nPos >= sText.size() || '"' != sText[nPos])
	{
		return std::string();
	}
	++nPos;
	std::string sOut;
	while (nPos < sText.size())
	{
		const char c = sText[nPos];
		if ('"' == c)
		{
			if (NULL != pnEnd)
			{
				*pnEnd = nPos + 1;
			}
			return sOut;
		}
		if ('\\' == c && nPos + 1 < sText.size())
		{
			++nPos;
			sOut += sText[nPos];
		}
		else
		{
			sOut += c;
		}
		++nPos;
	}
	return std::string();
}

bool ParseClipJsonSuggestionArray(
	const std::string&                      sJson,
	const char*                             pszArrayKey,
	std::vector<DeepDanbooruTagSuggestion>* pOut)
{
	if (NULL == pOut || NULL == pszArrayKey)
	{
		return false;
	}
	pOut->clear();

	const std::string sKey = std::string("\"") + pszArrayKey + "\"";
	const size_t nArr = sJson.find(sKey);
	if (std::string::npos == nArr)
	{
		return false;
	}
	size_t nPos = sJson.find('[', nArr);
	if (std::string::npos == nPos)
	{
		return false;
	}
	++nPos;

	while (nPos < sJson.size())
	{
		while (nPos < sJson.size()
			&& (isspace(static_cast<unsigned char>(sJson[nPos])) || ',' == sJson[nPos]))
		{
			++nPos;
		}
		if (nPos >= sJson.size() || ']' == sJson[nPos])
		{
			break;
		}
		if ('{' != sJson[nPos])
		{
			break;
		}

		DeepDanbooruTagSuggestion item;
		item.sSource = "clip";

		const size_t nTagKey = sJson.find("\"tag\"", nPos);
		if (std::string::npos != nTagKey)
		{
			size_t nEnd = 0;
			const size_t nColon = sJson.find(':', nTagKey);
			if (std::string::npos != nColon)
			{
				item.sTag = ParseJsonString(sJson, nColon + 1, &nEnd);
			}
		}

		const size_t nScoreKey = sJson.find("\"score\"", nPos);
		if (std::string::npos != nScoreKey)
		{
			size_t nEnd = 0;
			const size_t nColon = sJson.find(':', nScoreKey);
			if (std::string::npos != nColon)
			{
				item.fScore = ParseJsonNumber(sJson, nColon + 1, &nEnd);
			}
		}

		const size_t nObjEnd = sJson.find('}', nPos);
		if (!item.sTag.empty())
		{
			const float fBias = TagFeedbackStore::instance().ScoreBiasForTag(item.sTag);
			item.fScore += fBias;
			pOut->push_back(item);
		}
		if (std::string::npos == nObjEnd)
		{
			break;
		}
		nPos = nObjEnd + 1;
	}

	return true;
}

bool ParseClipJsonPayload(
	const std::string&                      sJson,
	std::vector<DeepDanbooruTagSuggestion>* pOut,
	std::string*                            psError,
	std::vector<DeepDanbooruTagSuggestion>* pBelowThreshold)
{
	if (NULL == pOut)
	{
		return false;
	}
	pOut->clear();
	if (NULL != pBelowThreshold)
	{
		pBelowThreshold->clear();
	}

	const size_t nErrKey = sJson.find("\"error\"");
	if (std::string::npos != nErrKey)
	{
		size_t nEnd = 0;
		const size_t nColon = sJson.find(':', nErrKey);
		if (std::string::npos != nColon)
		{
			const std::string sErr = ParseJsonString(sJson, nColon + 1, &nEnd);
			if (NULL != psError)
			{
				*psError = sErr;
			}
			LOGWARN("CLIP interrogation: %s", sErr.c_str());
		}
	}

	const bool bParsedSuggestions =
		ParseClipJsonSuggestionArray(sJson, "suggestions", pOut);
	if (NULL != pBelowThreshold)
	{
		ParseClipJsonSuggestionArray(sJson, "below_threshold", pBelowThreshold);
	}
	return bParsedSuggestions;
}

} // namespace

namespace Clip
{

std::vector<std::string> BuildTagList(const DeepDanbooruConfig& cfg)
{
	/* Copy candidate names under the managers lock; callers may release before
	   writing temp files or spawning Python. */
	AiThreadSafety::Lock guard;

	TagManager::instance().ReconcileTags();

	CDeepDanbooruModel& ddModel = CDeepDanbooruModel::instance();
	ddModel.EnsureFresh();

	std::set<std::string> tagSet;

	const std::vector<std::string>& rTagsTxt = ddModel.Tags();
	for (size_t i = 0; i < rTagsTxt.size(); ++i)
	{
		if (cfg.IsExpandedTag(rTagsTxt[i]))
		{
			tagSet.insert(rTagsTxt[i]);
		}
	}

	const std::vector<PTag>& rTags = TagManager::instance().tags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL == rTags[i])
		{
			continue;
		}
		const std::string sName = rTags[i]->getName();
		if (sName.empty())
		{
			continue;
		}
		if (cfg.IsExpandedTag(sName) || !ddModel.ContainsTag(sName))
		{
			tagSet.insert(sName);
		}
	}
	return std::vector<std::string>(tagSet.begin(), tagSet.end());
}

std::string ResolveScriptsDirectory(const DeepDanbooruConfig& cfg)
{
	return ResolveClipScriptsDir(cfg);
}

std::vector<DeepDanbooruTagSuggestion> InterrogateImage(PFile pFile)
{
	return InterrogateImageEx(pFile, NULL);
}

std::vector<DeepDanbooruTagSuggestion> InterrogateImageEx(
	PFile pFile,
	std::vector<DeepDanbooruTagSuggestion>* pBelowThreshold)
{
	std::vector<DeepDanbooruTagSuggestion> suggestions;
	if (NULL == pFile)
	{
		return suggestions;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	const std::vector<std::string> clipTags = BuildTagList(cfg);
	if (clipTags.empty())
	{
		LOGWARN(
			"CLIP interrogation skipped: no candidate tags. "
			"Check Settings > AI model > Model status for diagnostics.");
		return suggestions;
	}

	const std::string sScriptsDir = ResolveClipScriptsDir(cfg);
	const std::string sScriptPath = JoinPath(sScriptsDir, "interrogate.py");
	std::ifstream scriptCheck(sScriptPath.c_str());
	if (!scriptCheck.good())
	{
		LOGWARN("CLIP script not found: %s", sScriptPath.c_str());
		return suggestions;
	}

	wxFileName fnTemp;
	fnTemp.AssignTempFileName(wxT("taggin_clip_tags"));
	const std::string sTagsFile = fnTemp.GetFullPath().ToStdString();
	if (!WriteTagListFile(sTagsFile, clipTags))
	{
		LOGERR("Failed to write CLIP tags temp file.");
		return suggestions;
	}

	const std::string sPromptBank = JoinPath(sScriptsDir, "prompt_bank.json");

	const std::vector<ClipManualTagPair> exemplarPairs = CollectManualClipTagPairs(cfg);
	wxFileName fnManifest;
	fnManifest.AssignTempFileName(wxT("taggin_clip_manifest"));
	const std::string sManifestPath = fnManifest.GetFullPath().ToStdString();
	const bool bWroteManifest =
		!exemplarPairs.empty() && WriteClipExemplarManifest(sManifestPath, exemplarPairs);

	const ClipInterrogationProfile profile =
		ResolveClipProfile(sScriptsDir, cfg.ClipModelName());
	const std::string sProfilesFile = ClipProfilesFilePath(sScriptsDir);

	std::ostringstream oss;
	oss << "--image " << QuotePathForCmd(pFile->GetFilePath())
		<< " --tags-file " << QuotePathForCmd(sTagsFile)
		<< " --prompt-bank " << QuotePathForCmd(sPromptBank)
		<< " --threshold " << cfg.ClipThreshold()
		<< " --profiles-file " << QuotePathForCmd(sProfilesFile)
		<< " --relative-margin " << profile.fRelativeMargin
		<< " --prototype-floor " << profile.fPrototypeFloor
		<< " --ambiguity-spread " << profile.fAmbiguitySpread
		<< " --model " << cfg.ClipModelName()
		<< " --pretrained " << cfg.ClipPretrainedName()
		<< " --device cuda";
	if (bWroteManifest)
	{
		oss << " --manifest " << QuotePathForCmd(sManifestPath);
	}

	const std::string sLoraPath = cfg.ClipLoraPath();
	if (!sLoraPath.empty())
	{
		oss << " --lora " << QuotePathForCmd(sLoraPath);
	}
	if (cfg.ClipInterrogateDebug() && NULL != pBelowThreshold)
	{
		oss << " --debug";
	}

	wxArrayString outLines;
	const long nRc = RunPythonScript(cfg.PythonPath(), sScriptPath, oss.str(), outLines);
	wxRemoveFile(wxString(sTagsFile.c_str(), wxConvUTF8));
	if (bWroteManifest)
	{
		wxRemoveFile(wxString(sManifestPath.c_str(), wxConvUTF8));
	}

	if (nRc != 0)
	{
		LOGERR("CLIP interrogation exited with code %ld.", nRc);
		if (outLines.GetCount() > 0)
		{
			LOGWARN("CLIP output: %s", outLines[0].ToStdString().c_str());
		}
	}

	std::string sJson;
	for (size_t i = 0; i < outLines.GetCount(); ++i)
	{
		const std::string sLine = outLines[i].ToStdString();
		if (!sLine.empty() && '{' == sLine[0])
		{
			sJson = sLine;
		}
	}
	if (sJson.empty())
	{
		std::string sAccum;
		for (size_t i = 0; i < outLines.GetCount(); ++i)
		{
			sAccum += outLines[i].ToStdString();
			if (i + 1 < outLines.GetCount())
			{
				sAccum += '\n';
			}
		}
		const size_t nStart = sAccum.find('{');
		const size_t nEnd   = sAccum.rfind('}');
		if (nStart != std::string::npos && nEnd != std::string::npos && nEnd > nStart)
		{
			sJson = sAccum.substr(nStart, nEnd - nStart + 1);
		}
		else if (!sAccum.empty())
		{
			sJson = sAccum;
		}
	}

	std::string sError;
	ParseClipJsonPayload(sJson, &suggestions, &sError, pBelowThreshold);

	return suggestions;
}

TrainLoraPreview BuildTrainLoraPreview()
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	TrainLoraPreview preview;
	preview.nEpochs         = 3;
	preview.fLearningRate   = 1e-5f;
	preview.bBlocked        = false;
	preview.nUniqueImages   = 0;
	preview.nRejectedRows   = 0;
	preview.nMissingFileRows = 0;

	wxFileName fnDb(wxStandardPaths::Get().GetExecutablePath());
	fnDb.SetFullName(wxT("feedback.sqlite"));
	preview.sFeedbackDbPath = fnDb.GetFullPath().ToStdString();

	wxFileName fnCsv(wxStandardPaths::Get().GetTempDir(), wxT("taggin_clip_feedback.csv"));
	preview.sTempCsvPath = fnCsv.GetFullPath().ToStdString();

	wxFileName fnOut;
	fnOut.AssignDir(wxString(cfg.ProjectPath().c_str(), wxConvUTF8));
	fnOut.SetFullName(wxT("clip_lora.pt"));
	preview.sOutputPath = fnOut.GetFullPath().ToStdString();

	preview.sPythonPath     = cfg.PythonPath();
	preview.sClipModel      = cfg.ClipModelName();
	preview.sClipPretrained = cfg.ClipPretrainedName();

	const std::string sScriptsDir = ResolveClipScriptsDir(cfg);
	preview.sScriptPath           = JoinPath(sScriptsDir, "train_lora.py");
	std::ifstream scriptCheck(preview.sScriptPath.c_str());
	preview.bScriptExists = scriptCheck.good();

	const TagFeedbackTrainCollection collection = CollectMergedClipTrainSamples();
	preview.nRejectedRows    = collection.nRejectedRows;
	preview.nMissingFileRows = collection.nMissingFileRows;

	std::map<std::string, int> tagCounts;
	std::set<std::string>      uniqueImages;

	for (size_t i = 0; i < collection.acceptedSamples.size(); ++i)
	{
		const TagFeedbackTrainRow& row = collection.acceptedSamples[i];
		uniqueImages.insert(row.sImagePath);
		++tagCounts[row.sTag];

		wxFileName fnImage(wxString(row.sImagePath.c_str(), wxConvUTF8));
		char       szLine[CLIP_OUTPUT_LINE_BUF_SIZE];
		snprintf(
			szLine,
			sizeof(szLine),
			"%s — %s (%s)",
			fnImage.GetFullName().ToStdString().c_str(),
			row.sTag.c_str(),
			row.sSource.c_str());
		preview.pairLines.push_back(szLine);
	}

	preview.nUniqueImages = static_cast<int>(uniqueImages.size());

	for (std::map<std::string, int>::const_iterator it = tagCounts.begin();
		 it != tagCounts.end();
		 ++it)
	{
		TrainLoraTagSummary summary;
		summary.sTag       = it->first;
		summary.nPairCount = it->second;
		preview.tagSummaries.push_back(summary);
	}

	if (static_cast<int>(collection.acceptedSamples.size())
			< TrainLoraPreview::MIN_PAIRS
		|| !preview.bScriptExists)
	{
		preview.bBlocked = true;
	}

	return preview;
}

bool TrainLoraFromFeedback(const std::string& sFeedbackCsvPath, std::string* psError)
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	const std::string sScriptsDir = ResolveClipScriptsDir(cfg);
	const std::string sScriptPath = JoinPath(sScriptsDir, "train_lora.py");
	std::ifstream scriptCheck(sScriptPath.c_str());
	if (!scriptCheck.good())
	{
		if (NULL != psError)
		{
			*psError = Localization::instance().GetString(
					STRING_ID::STR_CLIP_TRAIN_SCRIPT_MISSING).ToStdString();
		}
		return false;
	}

	wxFileName fnOut;
	fnOut.AssignDir(wxString(cfg.ProjectPath().c_str(), wxConvUTF8));
	fnOut.SetFullName(wxT("clip_lora.pt"));
	const std::string sOutput = fnOut.GetFullPath().ToStdString();

	std::ostringstream oss;
	oss << "--feedback-csv " << QuotePathForCmd(sFeedbackCsvPath)
		<< " --output " << QuotePathForCmd(sOutput)
		<< " --model " << cfg.ClipModelName()
		<< " --pretrained " << cfg.ClipPretrainedName();

	wxArrayString outLines;
	const long nRc = RunPythonScript(cfg.PythonPath(), sScriptPath, oss.str(), outLines);
	if (0 != nRc)
	{
		if (NULL != psError && outLines.GetCount() > 0)
		{
			*psError = outLines[outLines.GetCount() - 1].ToStdString();
		}
		return false;
	}

	cfg.SetClipLoraPath(sOutput);
	cfg.Save();
	return true;
}

namespace {

bool ParseFloatArray(const std::string& sJson, size_t nPos, std::vector<float>& rOut, size_t* pnEnd)
{
	bool bRet = false;
	rOut.clear();
	while (nPos < sJson.size() && isspace(static_cast<unsigned char>(sJson[nPos])))
	{
		++nPos;
	}
	if (nPos >= sJson.size() || '[' != sJson[nPos])
	{
		bRet = false;
	}
	else
	{
		++nPos;
		bRet = true;
		while (nPos < sJson.size())
		{
			while (nPos < sJson.size()
				&& (isspace(static_cast<unsigned char>(sJson[nPos])) || ',' == sJson[nPos]))
			{
				++nPos;
			}
			if (nPos >= sJson.size())
			{
				bRet = false;
				break;
			}
			if (']' == sJson[nPos])
			{
				++nPos;
				break;
			}
			size_t nEnd = nPos;
			const float fValue = ParseJsonNumber(sJson, nPos, &nEnd);
			if (nEnd == nPos)
			{
				bRet = false;
				break;
			}
			rOut.push_back(fValue);
			nPos = nEnd;
		}
	}
	if (NULL != pnEnd)
	{
		*pnEnd = nPos;
	}
	return bRet;
}

bool ParseEncodeTextJson(
	const std::string& sJson,
	std::vector<std::pair<std::string, std::vector<float> > >& rOut,
	std::string* psError)
{
	rOut.clear();
	const size_t nErrKey = sJson.find("\"error\"");
	if (std::string::npos != nErrKey)
	{
		const size_t nColon = sJson.find(':', nErrKey);
		if (std::string::npos != nColon && NULL != psError)
		{
			size_t nEnd = 0;
			*psError = ParseJsonString(sJson, nColon + 1, &nEnd);
		}
		return false;
	}

	const size_t nArrKey = sJson.find("\"embeddings\"");
	if (std::string::npos == nArrKey)
	{
		if (NULL != psError)
		{
			*psError = "encode_text.py output missing embeddings array";
		}
		return false;
	}
	size_t nPos = sJson.find('[', nArrKey);
	if (std::string::npos == nPos)
	{
		if (NULL != psError)
		{
			*psError = "encode_text.py embeddings array not found";
		}
		return false;
	}
	++nPos;

	while (nPos < sJson.size())
	{
		while (nPos < sJson.size()
			&& (isspace(static_cast<unsigned char>(sJson[nPos])) || ',' == sJson[nPos]))
		{
			++nPos;
		}
		if (nPos >= sJson.size() || ']' == sJson[nPos])
		{
			break;
		}
		if ('{' != sJson[nPos])
		{
			break;
		}

		std::string sText;
		std::vector<float> vector;
		const size_t nObjEnd = sJson.find('}', nPos);
		if (std::string::npos == nObjEnd)
		{
			break;
		}

		const size_t nTextKey = sJson.find("\"text\"", nPos);
		if (std::string::npos != nTextKey && nTextKey < nObjEnd)
		{
			const size_t nColon = sJson.find(':', nTextKey);
			if (std::string::npos != nColon)
			{
				size_t nEnd = 0;
				sText = ParseJsonString(sJson, nColon + 1, &nEnd);
			}
		}

		const size_t nVecKey = sJson.find("\"vector\"", nPos);
		if (std::string::npos != nVecKey && nVecKey < nObjEnd)
		{
			const size_t nColon = sJson.find(':', nVecKey);
			if (std::string::npos != nColon)
			{
				size_t nEnd = 0;
				if (!ParseFloatArray(sJson, nColon + 1, vector, &nEnd))
				{
					if (NULL != psError)
					{
						*psError = "failed to parse embedding vector";
					}
					return false;
				}
			}
		}

		if (!sText.empty() && !vector.empty())
		{
			rOut.push_back(std::make_pair(sText, vector));
		}
		nPos = nObjEnd + 1;
	}
	return true;
}

} /* anonymous namespace */

bool EncodeTextEmbeddings(
	const DeepDanbooruConfig&                  cfg,
	const std::vector<std::string>&            rTexts,
	std::vector<std::pair<std::string, std::vector<float> > >& rOutEmbeddings,
	std::string*                               psError)
{
	bool bRet = false;
	rOutEmbeddings.clear();

	if (rTexts.empty())
	{
		bRet = true;
	}
	else
	{
		const std::string sScriptsDir = ResolveScriptsDirectory(cfg);
		const std::string sScriptPath = JoinPath(sScriptsDir, "encode_text.py");
		std::ifstream scriptCheck(sScriptPath.c_str());
		if (!scriptCheck.good())
		{
			if (NULL != psError)
			{
				*psError = "CLIP encode_text.py not found: " + sScriptPath;
			}
			bRet = false;
		}
		else
		{
			wxFileName fnTemp;
			fnTemp.AssignTempFileName(wxT("taggin_clip_texts"));
			const std::string sTextsFile = fnTemp.GetFullPath().ToStdString();
			if (!WriteTagListFile(sTextsFile, rTexts))
			{
				if (NULL != psError)
				{
					*psError = "Failed to write CLIP texts temp file.";
				}
				bRet = false;
			}
			else
			{
				const std::string sPromptBank = JoinPath(sScriptsDir, "prompt_bank.json");
				std::ostringstream oss;
				oss << "--texts-file " << QuotePathForCmd(sTextsFile)
					<< " --prompt-bank " << QuotePathForCmd(sPromptBank)
					<< " --model " << cfg.ClipModelName()
					<< " --pretrained " << cfg.ClipPretrainedName()
					<< " --device cuda";
				const std::string sLoraPath = cfg.ClipLoraPath();
				if (!sLoraPath.empty())
				{
					oss << " --lora " << QuotePathForCmd(sLoraPath);
				}

				wxArrayString outLines;
				const long nRc =
					RunPythonScript(cfg.PythonPath(), sScriptPath, oss.str(), outLines);
				wxRemoveFile(wxString(sTextsFile.c_str(), wxConvUTF8));

				if (0 != nRc)
				{
					if (NULL != psError)
					{
						if (outLines.GetCount() > 0)
						{
							*psError = outLines[outLines.GetCount() - 1].ToStdString();
						}
						else
						{
							*psError = "encode_text.py exited with an error";
						}
					}
					bRet = false;
				}
				else
				{
					std::string sJson;
					for (size_t i = 0; i < outLines.GetCount(); ++i)
					{
						sJson += outLines[i].ToStdString();
					}
					bRet = ParseEncodeTextJson(sJson, rOutEmbeddings, psError);
				}
			}
		}
	}
	return bRet;
}

} /* namespace Clip */
