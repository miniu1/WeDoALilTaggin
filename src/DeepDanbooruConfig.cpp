#include "DeepDanbooruConfig.h"

#include "Ai/AiThreadSafety.h"

#include "Localization.h"
#include "Models/DeepDanbooruModel.h"
#include "Top.h"
#include "Util.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

#include <wx/config.h>
#include <wx/fileconf.h>
#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>

#include "sqlite3.h"

namespace {

const wxChar* const CONFIG_PATH  = wxT("settings.ini");
const wxChar* const CONFIG_GROUP = wxT("deepdanbooru");

const wxChar* const KEY_ROOT_DIR      = wxT("root_dir");
const wxChar* const KEY_PROJECT_NAME  = wxT("project_name");
const wxChar* const KEY_PYTHON_PATH   = wxT("python_path");
const wxChar* const KEY_DATABASE_PATH = wxT("database_path");
const wxChar* const KEY_IMAGES_DIR    = wxT("images_dir");
const wxChar* const KEY_THRESHOLD     = wxT("default_threshold");
const wxChar* const KEY_EXPANDED_THRESHOLD = wxT("expanded_tag_threshold");
const wxChar* const KEY_AUTO_ADD      = wxT("auto_add_interrogation");
const wxChar* const KEY_INTERROGATE_BACKEND = wxT("interrogate_backend");
const wxChar* const KEY_PRIMARY_IMAGE_BACKEND = wxT("primary_image_backend");
const wxChar* const KEY_CLIP_THRESHOLD = wxT("clip_threshold");
const wxChar* const KEY_CLIP_SCRIPTS_DIR = wxT("clip_scripts_dir");
const wxChar* const KEY_CLIP_MODEL = wxT("clip_model");
const wxChar* const KEY_CLIP_PRETRAINED = wxT("clip_pretrained");
const wxChar* const KEY_CLIP_LORA = wxT("clip_lora_path");
const wxChar* const KEY_CLIP_PROMOTE_COUNT = wxT("clip_promote_accept_count");
const wxChar* const KEY_CLIP_AUTO_PROMOTE = wxT("clip_auto_promote");
const wxChar* const KEY_CLIP_INTERROGATE_DEBUG = wxT("clip_interrogate_debug");
const wxChar* const KEY_WD_SCRIPTS_DIR = wxT("wd_scripts_dir");
const wxChar* const KEY_WD_MODEL_DIR = wxT("wd_model_dir");
const wxChar* const KEY_WD_MODEL_REPO = wxT("wd_model_repo");
const wxChar* const KEY_LAST_TRAIN_HEAD_ONLY = wxT("last_train_head_only");
const wxChar* const KEY_LAST_DD_TRAIN_AT     = wxT("last_dd_train_at");

const char* DEFAULT_WD_MODEL_REPO = "SmilingWolf/wd-vit-large-tagger-v3";

const wxChar* const THRESHOLD_GROUP = wxT("tag_thresholds");

const char* DEFAULT_ROOT_DIR =
	"G:\\DeepDanbooru\\";
const char* DEFAULT_PROJECT_NAME =
	"deepdanbooru-v3-20211112-sgd-e28";
const char* DEFAULT_DATABASE_PATH =
	"C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\test.db";
const char* DEFAULT_IMAGES_DIR =
	"C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\images";
const char* DEFAULT_MODEL_TYPE = "resnet_custom_v2";

void ApplyPathSetting(const wxString& sValue, const char* pszDefault, std::string& out)
{
	if (!sValue.empty())
	{
		out = sValue.ToStdString();
	}
	else
	{
		out = pszDefault;
	}
}

std::string ExtractJsonStringValue(const std::string& sContent, const char* pszKey)
{
	const std::string sNeedle = std::string("\"") + pszKey + "\"";
	const size_t nKeyPos = sContent.find(sNeedle);
	if (std::string::npos == nKeyPos)
	{
		return std::string();
	}
	size_t nPos = sContent.find(':', nKeyPos + sNeedle.size());
	if (std::string::npos == nPos)
	{
		return std::string();
	}
	while (nPos < sContent.size()
		&& (' ' == sContent[nPos] || '\t' == sContent[nPos] || '\r' == sContent[nPos] || '\n' == sContent[nPos] || ':' == sContent[nPos]))
	{
		++nPos;
	}
	if (nPos >= sContent.size() || '"' != sContent[nPos])
	{
		return std::string();
	}
	++nPos;
	std::string sValue;
	while (nPos < sContent.size() && '"' != sContent[nPos])
	{
		if ('\\' == sContent[nPos] && nPos + 1 < sContent.size())
		{
			++nPos;
		}
		sValue += sContent[nPos];
		++nPos;
	}
	return sValue;
}

std::string ReadProjectModelType(const std::string& sProjectPath, bool* pbProjectJsonFound)
{
	if (NULL != pbProjectJsonFound)
	{
		*pbProjectJsonFound = false;
	}
	const std::string sJsonPath = JoinPath(sProjectPath, "project.json");
	std::ifstream in(sJsonPath.c_str());
	if (!in)
	{
		return DEFAULT_MODEL_TYPE;
	}
	if (NULL != pbProjectJsonFound)
	{
		*pbProjectJsonFound = true;
	}
	std::ostringstream ss;
	ss << in.rdbuf();
	const std::string sModelType = ExtractJsonStringValue(ss.str(), "model");
	if (sModelType.empty())
	{
		return DEFAULT_MODEL_TYPE;
	}
	return sModelType;
}

bool ExtractJsonNumberAfterKey(
	const std::string& sContent,
	const char*        pszKey,
	double*            pdOut)
{
	if (NULL == pdOut || NULL == pszKey)
	{
		return false;
	}
	const std::string sNeedle = std::string("\"") + pszKey + "\"";
	const size_t nKeyPos = sContent.find(sNeedle);
	if (std::string::npos == nKeyPos)
	{
		return false;
	}
	size_t nPos = sContent.find(':', nKeyPos + sNeedle.size());
	if (std::string::npos == nPos)
	{
		return false;
	}
	++nPos;
	while (nPos < sContent.size()
		&& (' ' == sContent[nPos] || '\t' == sContent[nPos]
			|| '\r' == sContent[nPos] || '\n' == sContent[nPos]))
	{
		++nPos;
	}
	if (nPos >= sContent.size())
	{
		return false;
	}
	char* pEnd = NULL;
	const double dValue = strtod(sContent.c_str() + nPos, &pEnd);
	if (pEnd == sContent.c_str() + nPos)
	{
		return false;
	}
	*pdOut = dValue;
	return true;
}

std::string ReadProjectJsonContent(const std::string& sProjectPath, bool* pbFound)
{
	if (NULL != pbFound)
	{
		*pbFound = false;
	}
	const std::string sJsonPath = JoinPath(sProjectPath, "project.json");
	std::ifstream in(sJsonPath.c_str());
	if (!in)
	{
		return std::string();
	}
	if (NULL != pbFound)
	{
		*pbFound = true;
	}
	std::ostringstream ss;
	ss << in.rdbuf();
	return ss.str();
}

float ReadProjectBaseLearningRate(const std::string& sJsonContent)
{
	double dValue = 0.0;
	if (ExtractJsonNumberAfterKey(sJsonContent, "learning_rate", &dValue))
	{
		return static_cast<float>(dValue);
	}
	const size_t nSchedulePos = sJsonContent.find("\"learning_rates\"");
	if (std::string::npos != nSchedulePos)
	{
		const std::string sTail = sJsonContent.substr(nSchedulePos);
		if (ExtractJsonNumberAfterKey(sTail, "learning_rate", &dValue))
		{
			return static_cast<float>(dValue);
		}
	}
	return 0.001f;
}

int ReadProjectJsonInt(const std::string& sJsonContent, const char* pszKey, int nDefault)
{
	double dValue = 0.0;
	if (ExtractJsonNumberAfterKey(sJsonContent, pszKey, &dValue))
	{
		return static_cast<int>(dValue);
	}
	return nDefault;
}

bool FileExistsAtPath(const std::string& sPath)
{
	std::ifstream in(sPath.c_str());
	return in.good();
}

std::string VenvPythonRelativeToDir(const wxString& sDir)
{
	wxFileName fn;
	fn.AssignDir(sDir);
	fn.AppendDir(wxT(".venv"));
#if defined(_WIN32)
	fn.AppendDir(wxT("Scripts"));
	fn.SetFullName(wxT("python.exe"));
#else
	fn.AppendDir(wxT("bin"));
	fn.SetFullName(wxT("python"));
#endif
	return fn.GetFullPath(wxPATH_NATIVE).ToStdString();
}

std::string ResolveDefaultPythonPath()
{
	// Check for ./WeDoALilTaggin/Debug/.venv
	wxFileName fnExe(wxStandardPaths::Get().GetExecutablePath());
	const std::string sBesideExe = VenvPythonRelativeToDir(fnExe.GetPath());
	if (FileExistsAtPath(sBesideExe))
	{
		return sBesideExe;
	}

	// Check for ./WeDoALilTaggin/.venv
	fnExe.RemoveLastDir();
	const std::string sBesideParent = VenvPythonRelativeToDir(fnExe.GetPath());
	if (FileExistsAtPath(sBesideParent))
	{
		return sBesideParent;
	}

	/* Prefer repo-root path when venv has not been created yet (setup_venv default target). */
	return sBesideParent;
}

} // namespace

std::string DeepDanbooruConfig::DefaultPythonPath()
{
	return ResolveDefaultPythonPath();
}

DeepDanbooruConfig& DeepDanbooruConfig::instance()
{
	static DeepDanbooruConfig s;
	return s;
}

std::string DeepDanbooruConfig::RootDir() const
{
	AiThreadSafety::Lock guard;
	return m_sRootDir;
}

std::string DeepDanbooruConfig::ProjectName() const
{
	AiThreadSafety::Lock guard;
	return m_sProjectName;
}

std::string DeepDanbooruConfig::PythonPath() const
{
	AiThreadSafety::Lock guard;
	return m_sPythonPath;
}

std::string DeepDanbooruConfig::DatabasePath() const
{
	AiThreadSafety::Lock guard;
	return m_sDatabasePath;
}

std::string DeepDanbooruConfig::ImagesDir() const
{
	AiThreadSafety::Lock guard;
	return m_sImagesDir;
}

float DeepDanbooruConfig::DefaultThreshold() const
{
	AiThreadSafety::Lock guard;
	return m_fDefaultThreshold;
}

float DeepDanbooruConfig::ExpandedTagThreshold() const
{
	AiThreadSafety::Lock guard;
	return m_fExpandedTagThreshold;
}

bool DeepDanbooruConfig::AutoAddInterrogation() const
{
	AiThreadSafety::Lock guard;
	return m_bAutoAddInterrogation;
}

InterrogateBackend DeepDanbooruConfig::InterrogateBackendMode() const
{
	AiThreadSafety::Lock guard;
	return m_interrogateBackend;
}

PrimaryImageBackend DeepDanbooruConfig::PrimaryImageBackendMode() const
{
	AiThreadSafety::Lock guard;
	return m_primaryImageBackend;
}

float DeepDanbooruConfig::ClipThreshold() const
{
	AiThreadSafety::Lock guard;
	return m_fClipThreshold;
}

std::string DeepDanbooruConfig::ClipScriptsDir() const
{
	AiThreadSafety::Lock guard;
	return m_sClipScriptsDir;
}

std::string DeepDanbooruConfig::ClipModelName() const
{
	AiThreadSafety::Lock guard;
	return m_sClipModelName;
}

std::string DeepDanbooruConfig::ClipPretrainedName() const
{
	AiThreadSafety::Lock guard;
	return m_sClipPretrainedName;
}

std::string DeepDanbooruConfig::ClipLoraPath() const
{
	AiThreadSafety::Lock guard;
	return m_sClipLoraPath;
}

int DeepDanbooruConfig::ClipPromoteAcceptCount() const
{
	AiThreadSafety::Lock guard;
	return m_nClipPromoteAcceptCount;
}

bool DeepDanbooruConfig::ClipAutoPromote() const
{
	AiThreadSafety::Lock guard;
	return m_bClipAutoPromote;
}

bool DeepDanbooruConfig::ClipInterrogateDebug() const
{
	AiThreadSafety::Lock guard;
	return m_bClipInterrogateDebug;
}

std::string DeepDanbooruConfig::WdScriptsDir() const
{
	AiThreadSafety::Lock guard;
	return m_sWdScriptsDir;
}

std::string DeepDanbooruConfig::WdModelDir() const
{
	AiThreadSafety::Lock guard;
	return m_sWdModelDir;
}

std::string DeepDanbooruConfig::WdModelRepo() const
{
	AiThreadSafety::Lock guard;
	return m_sWdModelRepo;
}

bool DeepDanbooruConfig::LastTrainHeadOnly() const
{
	AiThreadSafety::Lock guard;
	return m_bLastTrainHeadOnly;
}

std::string DeepDanbooruConfig::LastDdTrainAt() const
{
	AiThreadSafety::Lock guard;
	return m_sLastDdTrainAt;
}

DeepDanbooruConfig::DeepDanbooruConfig()
	: m_sRootDir(DEFAULT_ROOT_DIR),
	  m_sProjectName(DEFAULT_PROJECT_NAME),
	  m_sPythonPath(DefaultPythonPath()),
	  m_sDatabasePath(DEFAULT_DATABASE_PATH),
	  m_sImagesDir(DEFAULT_IMAGES_DIR),
	  m_fDefaultThreshold(0.5f),
	  m_fExpandedTagThreshold(0.65f),
	  m_bAutoAddInterrogation(false),
	  m_interrogateBackend(InterrogateBackend::Both),
	  m_primaryImageBackend(PrimaryImageBackend::WdV3),
	  m_fClipThreshold(0.22f),
	  m_sClipScriptsDir(),
	  m_sClipModelName("ViT-B-32"),
	  m_sClipPretrainedName("openai"),
	  m_sClipLoraPath(),
	  m_nClipPromoteAcceptCount(25),
	  m_bClipAutoPromote(true),
	  m_bClipInterrogateDebug(false),
	  m_sWdScriptsDir(),
	  m_sWdModelDir(),
	  m_sWdModelRepo(DEFAULT_WD_MODEL_REPO),
	  m_bLastTrainHeadOnly(false),
	  m_sLastDdTrainAt()
{
	Load();
}

void DeepDanbooruConfig::Load()
{
	AiThreadSafety::Lock guard;
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(CONFIG_GROUP);

	wxString sValue;
	config.Read(KEY_ROOT_DIR, &sValue, wxString(DEFAULT_ROOT_DIR, wxConvUTF8));
	ApplyPathSetting(sValue, DEFAULT_ROOT_DIR, m_sRootDir);
	config.Read(KEY_PROJECT_NAME, &sValue, wxString(DEFAULT_PROJECT_NAME, wxConvUTF8));
	ApplyPathSetting(sValue, DEFAULT_PROJECT_NAME, m_sProjectName);
	const std::string sDefaultPython = DefaultPythonPath();
	config.Read(KEY_PYTHON_PATH, &sValue, wxString(sDefaultPython.c_str(), wxConvUTF8));
	ApplyPathSetting(sValue, sDefaultPython.c_str(), m_sPythonPath);
	config.Read(KEY_DATABASE_PATH, &sValue, wxString(DEFAULT_DATABASE_PATH, wxConvUTF8));
	ApplyPathSetting(sValue, DEFAULT_DATABASE_PATH, m_sDatabasePath);
	config.Read(KEY_IMAGES_DIR, &sValue, wxString(DEFAULT_IMAGES_DIR, wxConvUTF8));
	ApplyPathSetting(sValue, DEFAULT_IMAGES_DIR, m_sImagesDir);
	config.Read(KEY_THRESHOLD, &m_fDefaultThreshold, 0.5f);
	config.Read(KEY_EXPANDED_THRESHOLD, &m_fExpandedTagThreshold, 0.65f);
	config.Read(KEY_AUTO_ADD, &m_bAutoAddInterrogation, false);
	long nBackend = static_cast<long>(InterrogateBackend::Both);
	config.Read(KEY_INTERROGATE_BACKEND, &nBackend, static_cast<long>(InterrogateBackend::Both));
	if (nBackend < static_cast<long>(InterrogateBackend::Both)
		|| nBackend > static_cast<long>(InterrogateBackend::ClipOnly))
	{
		nBackend = static_cast<long>(InterrogateBackend::Both);
	}
	m_interrogateBackend = static_cast<InterrogateBackend>(nBackend);
	long nPrimary = static_cast<long>(PrimaryImageBackend::WdV3);
	config.Read(
		KEY_PRIMARY_IMAGE_BACKEND,
		&nPrimary,
		static_cast<long>(PrimaryImageBackend::WdV3));
	if (nPrimary < static_cast<long>(PrimaryImageBackend::DeepDanbooru)
		|| nPrimary > static_cast<long>(PrimaryImageBackend::WdV3))
	{
		nPrimary = static_cast<long>(PrimaryImageBackend::WdV3);
	}
	m_primaryImageBackend = static_cast<PrimaryImageBackend>(nPrimary);
	config.Read(KEY_CLIP_THRESHOLD, &m_fClipThreshold, 0.22f);
	config.Read(KEY_CLIP_SCRIPTS_DIR, &sValue, wxEmptyString);
	m_sClipScriptsDir = sValue.ToStdString();
	config.Read(KEY_CLIP_MODEL, &sValue, wxT("ViT-B-32"));
	m_sClipModelName = sValue.ToStdString();
	config.Read(KEY_CLIP_PRETRAINED, &sValue, wxT("openai"));
	m_sClipPretrainedName = sValue.ToStdString();
	config.Read(KEY_CLIP_LORA, &sValue, wxEmptyString);
	m_sClipLoraPath = sValue.ToStdString();
	config.Read(KEY_CLIP_PROMOTE_COUNT, &m_nClipPromoteAcceptCount, 25);
	config.Read(KEY_CLIP_AUTO_PROMOTE, &m_bClipAutoPromote, true);
	config.Read(KEY_CLIP_INTERROGATE_DEBUG, &m_bClipInterrogateDebug, false);
	config.Read(KEY_WD_SCRIPTS_DIR, &sValue, wxEmptyString);
	m_sWdScriptsDir = sValue.ToStdString();
	config.Read(KEY_WD_MODEL_DIR, &sValue, wxEmptyString);
	m_sWdModelDir = sValue.ToStdString();
	config.Read(
		KEY_WD_MODEL_REPO,
		&sValue,
		wxString(DEFAULT_WD_MODEL_REPO, wxConvUTF8));
	m_sWdModelRepo = sValue.ToStdString();
	if (m_sWdModelRepo.empty())
	{
		m_sWdModelRepo = DEFAULT_WD_MODEL_REPO;
	}
	config.Read(KEY_LAST_TRAIN_HEAD_ONLY, &m_bLastTrainHeadOnly, false);
	config.Read(KEY_LAST_DD_TRAIN_AT, &sValue, wxEmptyString);
	m_sLastDdTrainAt = sValue.ToStdString();
	InvalidateModelBackupCache();
	EnsureDefaults();
}

void DeepDanbooruConfig::EnsureDefaults()
{
	AiThreadSafety::Lock guard;
	const std::string sDefaultPython = DefaultPythonPath();
	ApplyPathSetting(wxString(m_sRootDir.c_str(), wxConvUTF8), DEFAULT_ROOT_DIR, m_sRootDir);
	ApplyPathSetting(wxString(m_sProjectName.c_str(), wxConvUTF8), DEFAULT_PROJECT_NAME, m_sProjectName);
	if (m_sPythonPath.empty() || !FileExistsAtPath(m_sPythonPath))
	{
		m_sPythonPath = sDefaultPython;
	}
	ApplyPathSetting(wxString(m_sDatabasePath.c_str(), wxConvUTF8), DEFAULT_DATABASE_PATH, m_sDatabasePath);
	ApplyPathSetting(wxString(m_sImagesDir.c_str(), wxConvUTF8), DEFAULT_IMAGES_DIR, m_sImagesDir);
}

void DeepDanbooruConfig::Save()
{
	AiThreadSafety::Lock guard;
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(CONFIG_GROUP);
	config.Write(KEY_ROOT_DIR, wxString(m_sRootDir.c_str(), wxConvUTF8));
	config.Write(KEY_PROJECT_NAME, wxString(m_sProjectName.c_str(), wxConvUTF8));
	config.Write(KEY_PYTHON_PATH, wxString(m_sPythonPath.c_str(), wxConvUTF8));
	config.Write(KEY_DATABASE_PATH, wxString(m_sDatabasePath.c_str(), wxConvUTF8));
	config.Write(KEY_IMAGES_DIR, wxString(m_sImagesDir.c_str(), wxConvUTF8));
	config.Write(KEY_THRESHOLD, m_fDefaultThreshold);
	config.Write(KEY_EXPANDED_THRESHOLD, m_fExpandedTagThreshold);
	config.Write(KEY_AUTO_ADD, m_bAutoAddInterrogation);
	config.Write(KEY_INTERROGATE_BACKEND, static_cast<long>(m_interrogateBackend));
	config.Write(KEY_PRIMARY_IMAGE_BACKEND, static_cast<long>(m_primaryImageBackend));
	config.Write(KEY_CLIP_THRESHOLD, m_fClipThreshold);
	config.Write(KEY_CLIP_SCRIPTS_DIR, wxString(m_sClipScriptsDir.c_str(), wxConvUTF8));
	config.Write(KEY_CLIP_MODEL, wxString(m_sClipModelName.c_str(), wxConvUTF8));
	config.Write(KEY_CLIP_PRETRAINED, wxString(m_sClipPretrainedName.c_str(), wxConvUTF8));
	config.Write(KEY_CLIP_LORA, wxString(m_sClipLoraPath.c_str(), wxConvUTF8));
	config.Write(KEY_CLIP_PROMOTE_COUNT, m_nClipPromoteAcceptCount);
	config.Write(KEY_CLIP_AUTO_PROMOTE, m_bClipAutoPromote);
	config.Write(KEY_CLIP_INTERROGATE_DEBUG, m_bClipInterrogateDebug);
	config.Write(KEY_WD_SCRIPTS_DIR, wxString(m_sWdScriptsDir.c_str(), wxConvUTF8));
	config.Write(KEY_WD_MODEL_DIR, wxString(m_sWdModelDir.c_str(), wxConvUTF8));
	config.Write(KEY_WD_MODEL_REPO, wxString(m_sWdModelRepo.c_str(), wxConvUTF8));
	config.Write(KEY_LAST_TRAIN_HEAD_ONLY, m_bLastTrainHeadOnly);
	config.Write(KEY_LAST_DD_TRAIN_AT, wxString(m_sLastDdTrainAt.c_str(), wxConvUTF8));
	config.Flush();
}

void DeepDanbooruConfig::SetRootDir(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty())
	{
		m_sRootDir = s;
		InvalidateModelBackupCache();
	}
}
void DeepDanbooruConfig::SetProjectName(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty())
	{
		m_sProjectName = s;
		InvalidateModelBackupCache();
	}
}
void DeepDanbooruConfig::SetPythonPath(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty())
	{
		m_sPythonPath = s;
	}
}
void DeepDanbooruConfig::SetDatabasePath(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty())
	{
		m_sDatabasePath = s;
	}
}
void DeepDanbooruConfig::SetImagesDir(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty())
	{
		m_sImagesDir = s;
	}
}
void DeepDanbooruConfig::SetDefaultThreshold(float f)
{
	AiThreadSafety::Lock guard;
	m_fDefaultThreshold = f;
}
void DeepDanbooruConfig::SetExpandedTagThreshold(float f)
{
	AiThreadSafety::Lock guard;
	m_fExpandedTagThreshold = f;
}
void DeepDanbooruConfig::SetAutoAddInterrogation(bool b)
{
	AiThreadSafety::Lock guard;
	m_bAutoAddInterrogation = b;
}
void DeepDanbooruConfig::SetInterrogateBackendMode(InterrogateBackend mode)
{
	AiThreadSafety::Lock guard;
	m_interrogateBackend = mode;
}
void DeepDanbooruConfig::SetPrimaryImageBackendMode(PrimaryImageBackend mode)
{
	AiThreadSafety::Lock guard;
	m_primaryImageBackend = mode;
}
void DeepDanbooruConfig::SetClipThreshold(float f)
{
	AiThreadSafety::Lock guard;
	m_fClipThreshold = f;
}
void DeepDanbooruConfig::SetClipScriptsDir(const std::string& s)
{
	AiThreadSafety::Lock guard;
	m_sClipScriptsDir = s;
}
void DeepDanbooruConfig::SetClipModelName(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty()) { m_sClipModelName = s; }
}
void DeepDanbooruConfig::SetClipPretrainedName(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty()) { m_sClipPretrainedName = s; }
}
void DeepDanbooruConfig::SetClipLoraPath(const std::string& s)
{
	AiThreadSafety::Lock guard;
	m_sClipLoraPath = s;
}
void DeepDanbooruConfig::SetClipPromoteAcceptCount(int n)
{
	AiThreadSafety::Lock guard;
	if (n > 0) { m_nClipPromoteAcceptCount = n; }
}
void DeepDanbooruConfig::SetClipAutoPromote(bool b)
{
	AiThreadSafety::Lock guard;
	m_bClipAutoPromote = b;
}
void DeepDanbooruConfig::SetClipInterrogateDebug(bool b)
{
	AiThreadSafety::Lock guard;
	m_bClipInterrogateDebug = b;
}
void DeepDanbooruConfig::SetWdScriptsDir(const std::string& s)
{
	AiThreadSafety::Lock guard;
	m_sWdScriptsDir = s;
}
void DeepDanbooruConfig::SetWdModelDir(const std::string& s)
{
	AiThreadSafety::Lock guard;
	m_sWdModelDir = s;
}
void DeepDanbooruConfig::SetWdModelRepo(const std::string& s)
{
	AiThreadSafety::Lock guard;
	if (!s.empty())
	{
		m_sWdModelRepo = s;
	}
}
void DeepDanbooruConfig::SetLastTrainHeadOnly(bool b)
{
	AiThreadSafety::Lock guard;
	m_bLastTrainHeadOnly = b;
}
void DeepDanbooruConfig::SetLastDdTrainAt(const std::string& s)
{
	AiThreadSafety::Lock guard;
	m_sLastDdTrainAt = s;
}

std::string DeepDanbooruConfig::ModelFingerprint() const
{
	AiThreadSafety::Lock guard;
	const std::string sPath = ModelPath();
	std::ostringstream ss;
	ss << sPath;
	const wxString sWxPath(sPath.c_str(), wxConvUTF8);
	if (wxFileExists(sWxPath))
	{
		const wxDateTime dt = wxFileModificationTime(sWxPath);
		if (dt.IsValid())
		{
			ss << '|' << dt.FormatISOCombined().ToStdString();
		}
	}
	else
	{
		ss << "|missing";
	}
	return ss.str();
}

bool DeepDanbooruConfig::HasModelBackupSnapshot() const
{
	AiThreadSafety::Lock guard;
	CDeepDanbooruModel::instance().EnsureFresh();
	return CDeepDanbooruModel::instance().HasModelBackup();
}

std::set<std::string> DeepDanbooruConfig::ModelBackupTags() const
{
	AiThreadSafety::Lock guard;
	CDeepDanbooruModel::instance().EnsureFresh();
	return CDeepDanbooruModel::instance().BaselineTags();
}

std::string DeepDanbooruConfig::LastTrainModeLabel() const
{
	AiThreadSafety::Lock guard;
	const STRING_ID eId = m_bLastTrainHeadOnly
		? STRING_ID::STR_SETTINGS_AI_STATUS_TRAIN_HEAD_ONLY
		: STRING_ID::STR_SETTINGS_AI_STATUS_TRAIN_FULL_OR_UNKNOWN;
	return Localization::instance().GetString(eId).ToStdString();
}

const char* DeepDanbooruConfig::BaselineProjectName()
{
	return DEFAULT_PROJECT_NAME;
}

std::string DeepDanbooruConfig::ProjectPath() const
{
	AiThreadSafety::Lock guard;
	return JoinPath(m_sRootDir, m_sProjectName);
}

std::string DeepDanbooruConfig::TagsFilePath() const
{
	AiThreadSafety::Lock guard;
	return JoinPath(ProjectPath(), "tags.txt");
}

DeepDanbooruProjectModelInfo DeepDanbooruConfig::ResolveProjectModel(
	const std::string& sRootDir,
	const std::string& sProjectName)
{
	DeepDanbooruProjectModelInfo info;
	info.bModelFileExists = false;
	info.bProjectJsonFound = false;

	if (sRootDir.empty() || sProjectName.empty())
	{
		info.sModelType = DEFAULT_MODEL_TYPE;
		info.sModelPath.clear();
		return info;
	}

	const std::string sProjectPath = JoinPath(sRootDir, sProjectName);
	info.sModelType = ReadProjectModelType(sProjectPath, &info.bProjectJsonFound);
	info.sModelPath = JoinPath(sProjectPath, std::string("model-") + info.sModelType + ".h5");
	info.bModelFileExists = FileExistsAtPath(info.sModelPath);
	return info;
}

DeepDanbooruProjectModelInfo DeepDanbooruConfig::ResolveProjectModel() const
{
	AiThreadSafety::Lock guard;
	return ResolveProjectModel(m_sRootDir, m_sProjectName);
}

std::string DeepDanbooruConfig::ModelPath() const
{
	AiThreadSafety::Lock guard;
	return ResolveProjectModel().sModelPath;
}

DeepDanbooruProjectTrainingContext DeepDanbooruConfig::LoadProjectTrainingContext(
	const std::string& sRootDir,
	const std::string& sProjectName)
{
	DeepDanbooruProjectTrainingContext ctx;
	ctx.nProjectEpochCount  = 10;
	ctx.fBaseLearningRate   = 0.001f;
	ctx.nMinimumTagCount    = 20;
	ctx.bProjectJsonFound   = false;

	if (sRootDir.empty() || sProjectName.empty())
	{
		return ctx;
	}

	const std::string sProjectPath = JoinPath(sRootDir, sProjectName);
	const std::string sJsonContent = ReadProjectJsonContent(sProjectPath, &ctx.bProjectJsonFound);
	if (!ctx.bProjectJsonFound || sJsonContent.empty())
	{
		return ctx;
	}

	ctx.nProjectEpochCount = ReadProjectJsonInt(sJsonContent, "epoch_count", ctx.nProjectEpochCount);
	ctx.fBaseLearningRate  = ReadProjectBaseLearningRate(sJsonContent);
	ctx.nMinimumTagCount   = ReadProjectJsonInt(sJsonContent, "minimum_tag_count", ctx.nMinimumTagCount);

	const std::string sDbPath = ExtractJsonStringValue(sJsonContent, "database_path");
	if (!sDbPath.empty())
	{
		ctx.sTrainingDatabasePath = sDbPath;
	}
	return ctx;
}

DeepDanbooruProjectTrainingContext DeepDanbooruConfig::LoadProjectTrainingContext() const
{
	AiThreadSafety::Lock guard;
	return LoadProjectTrainingContext(m_sRootDir, m_sProjectName);
}

int DeepDanbooruConfig::CountTrainingDbImages(
	const std::string& sDatabasePath,
	int                nMinimumTagCount)
{
	if (sDatabasePath.empty())
	{
		return 0;
	}

	sqlite3* pDb = NULL;
	if (sqlite3_open(sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		return 0;
	}

	const char* pszSql =
		"SELECT COUNT(*) FROM posts "
		"WHERE (file_ext = 'png' OR file_ext = 'jpg' OR file_ext = 'jpeg') "
		"AND (tag_count_general >= ?);";
	sqlite3_stmt* pStmt = NULL;
	int nCount          = 0;
	if (sqlite3_prepare_v2(pDb, pszSql, -1, &pStmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_int(pStmt, 1, nMinimumTagCount);
		if (sqlite3_step(pStmt) == SQLITE_ROW)
		{
			nCount = sqlite3_column_int(pStmt, 0);
		}
	}
	sqlite3_finalize(pStmt);
	sqlite3_close(pDb);
	return nCount;
}

float DeepDanbooruConfig::ThresholdForTag(const std::string& sTag) const
{
	AiThreadSafety::Lock guard;
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(THRESHOLD_GROUP);
	double dValue = m_fDefaultThreshold;
	if (config.Read(wxString(sTag.c_str(), wxConvUTF8), &dValue, m_fDefaultThreshold))
	{
		return static_cast<float>(dValue);
	}
	if (IsExpandedTag(sTag))
	{
		return m_fExpandedTagThreshold;
	}
	return m_fDefaultThreshold;
}

void DeepDanbooruConfig::SetThresholdForTag(const std::string& sTag, float f)
{
	AiThreadSafety::Lock guard;
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(THRESHOLD_GROUP);
	config.Write(wxString(sTag.c_str(), wxConvUTF8), f);
	config.Flush();
}

void DeepDanbooruConfig::InvalidateModelBackupCache()
{
	AiThreadSafety::Lock guard;
	CDeepDanbooruModel::instance().Invalidate();
}

bool DeepDanbooruConfig::IsExpandedTag(const std::string& sTag) const
{
	AiThreadSafety::Lock guard;
	CDeepDanbooruModel::instance().EnsureFresh();
	return CDeepDanbooruModel::instance().IsExpandedTag(sTag);
}
