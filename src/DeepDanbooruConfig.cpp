#include "DeepDanbooruConfig.h"

#include "Top.h"

#include <wx/config.h>

namespace {

const wxChar* const CONFIG_PATH  = wxT("settings.ini");
const wxChar* const CONFIG_GROUP = wxT("deepdanbooru");

const wxChar* const KEY_ROOT_DIR      = wxT("root_dir");
const wxChar* const KEY_PROJECT_NAME  = wxT("project_name");
const wxChar* const KEY_PYTHON_PATH   = wxT("python_path");
const wxChar* const KEY_DATABASE_PATH = wxT("database_path");
const wxChar* const KEY_IMAGES_DIR    = wxT("images_dir");
const wxChar* const KEY_THRESHOLD     = wxT("default_threshold");
const wxChar* const KEY_AUTO_ADD      = wxT("auto_add_interrogation");

const wxChar* const THRESHOLD_GROUP = wxT("tag_thresholds");

const char* DEFAULT_ROOT_DIR =
	"G:\\DeepDanbooru\\";
const char* DEFAULT_PROJECT_NAME =
	"deepdanbooru-v3-20211112-sgd-e28";
const char* DEFAULT_PYTHON_PATH =
	"G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe";
const char* DEFAULT_DATABASE_PATH =
	"C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\test.db";
const char* DEFAULT_IMAGES_DIR =
	"C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\images";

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

} // namespace

DeepDanbooruConfig& DeepDanbooruConfig::instance()
{
	static DeepDanbooruConfig s;
	return s;
}

DeepDanbooruConfig::DeepDanbooruConfig()
	: m_sRootDir(DEFAULT_ROOT_DIR),
	  m_sProjectName(DEFAULT_PROJECT_NAME),
	  m_sPythonPath(DEFAULT_PYTHON_PATH),
	  m_sDatabasePath(DEFAULT_DATABASE_PATH),
	  m_sImagesDir(DEFAULT_IMAGES_DIR),
	  m_fDefaultThreshold(0.5f),
	  m_bAutoAddInterrogation(false)
{
	Load();
}

void DeepDanbooruConfig::Load()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(CONFIG_GROUP);

	wxString sValue;
	if (config.Read(KEY_ROOT_DIR, &sValue, wxString(DEFAULT_ROOT_DIR, wxConvUTF8)))
	{
		m_sRootDir = sValue.ToStdString();
	}
	if (config.Read(KEY_PROJECT_NAME, &sValue, wxString(DEFAULT_PROJECT_NAME, wxConvUTF8)))
	{
		m_sProjectName = sValue.ToStdString();
	}
	if (config.Read(KEY_PYTHON_PATH, &sValue, wxString(DEFAULT_PYTHON_PATH, wxConvUTF8)))
	{
		m_sPythonPath = sValue.ToStdString();
	}
	if (config.Read(KEY_DATABASE_PATH, &sValue, wxString(DEFAULT_DATABASE_PATH, wxConvUTF8)))
	{
		m_sDatabasePath = sValue.ToStdString();
	}
	if (config.Read(KEY_IMAGES_DIR, &sValue, wxString(DEFAULT_IMAGES_DIR, wxConvUTF8)))
	{
		m_sImagesDir = sValue.ToStdString();
	}
	config.Read(KEY_THRESHOLD, &m_fDefaultThreshold, 0.5f);
	config.Read(KEY_AUTO_ADD, &m_bAutoAddInterrogation, false);
}

void DeepDanbooruConfig::Save()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(CONFIG_GROUP);
	config.Write(KEY_ROOT_DIR, wxString(m_sRootDir.c_str(), wxConvUTF8));
	config.Write(KEY_PROJECT_NAME, wxString(m_sProjectName.c_str(), wxConvUTF8));
	config.Write(KEY_PYTHON_PATH, wxString(m_sPythonPath.c_str(), wxConvUTF8));
	config.Write(KEY_DATABASE_PATH, wxString(m_sDatabasePath.c_str(), wxConvUTF8));
	config.Write(KEY_IMAGES_DIR, wxString(m_sImagesDir.c_str(), wxConvUTF8));
	config.Write(KEY_THRESHOLD, m_fDefaultThreshold);
	config.Write(KEY_AUTO_ADD, m_bAutoAddInterrogation);
	config.Flush();
}

void DeepDanbooruConfig::SetRootDir(const std::string& s) { m_sRootDir = s; }
void DeepDanbooruConfig::SetProjectName(const std::string& s) { m_sProjectName = s; }
void DeepDanbooruConfig::SetPythonPath(const std::string& s) { m_sPythonPath = s; }
void DeepDanbooruConfig::SetDatabasePath(const std::string& s) { m_sDatabasePath = s; }
void DeepDanbooruConfig::SetImagesDir(const std::string& s) { m_sImagesDir = s; }
void DeepDanbooruConfig::SetDefaultThreshold(float f) { m_fDefaultThreshold = f; }
void DeepDanbooruConfig::SetAutoAddInterrogation(bool b) { m_bAutoAddInterrogation = b; }

std::string DeepDanbooruConfig::ProjectPath() const
{
	return JoinPath(m_sRootDir, m_sProjectName);
}

std::string DeepDanbooruConfig::TagsFilePath() const
{
	return JoinPath(ProjectPath(), "tags.txt");
}

std::string DeepDanbooruConfig::ModelPath() const
{
	return JoinPath(ProjectPath(), "model-resnet_custom_v2.h5");
}

float DeepDanbooruConfig::ThresholdForTag(const std::string& sTag) const
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(THRESHOLD_GROUP);
	double dValue = m_fDefaultThreshold;
	if (config.Read(wxString(sTag.c_str(), wxConvUTF8), &dValue, m_fDefaultThreshold))
	{
		return static_cast<float>(dValue);
	}
	return m_fDefaultThreshold;
}

void DeepDanbooruConfig::SetThresholdForTag(const std::string& sTag, float f)
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(THRESHOLD_GROUP);
	config.Write(wxString(sTag.c_str(), wxConvUTF8), f);
	config.Flush();
}
