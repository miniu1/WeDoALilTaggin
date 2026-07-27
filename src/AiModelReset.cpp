#include "AiModelReset.h"

#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "Top.h"
#include "Util.h"

#include <wx/dir.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/time.h>

#include "sqlite3.h"

namespace {

wxString ToWxPath(const std::string& sPath)
{
	return wxString(sPath.c_str(), wxConvUTF8);
}

std::string LocUtf8(STRING_ID eId)
{
	return std::string(Localization::instance().GetString(eId).utf8_str());
}

std::string LocFmtPath(STRING_ID eId, const std::string& sPath)
{
	return std::string(wxString::Format(
		Localization::instance().GetString(eId),
		wxString::FromUTF8(sPath.c_str())).utf8_str());
}

bool RemoveDirectoryRecursive(const wxString& sDirPath)
{
	wxDir dir(sDirPath);
	if (!dir.IsOpened())
	{
		return !wxDirExists(sDirPath);
	}

	wxString sEntry;
	bool bHasEntry = dir.GetFirst(
		&sEntry,
		wxEmptyString,
		wxDIR_DIRS | wxDIR_FILES | wxDIR_HIDDEN);

	while (bHasEntry)
	{
		const wxString sFull = sDirPath + wxFileName::GetPathSeparator() + sEntry;
		if (wxDirExists(sFull))
		{
			if (!RemoveDirectoryRecursive(sFull))
			{
				return false;
			}
		}
		else if (!wxRemoveFile(sFull))
		{
			return false;
		}
		bHasEntry = dir.GetNext(&sEntry);
	}

	return wxRmdir(sDirPath);
}

bool ClearDirectoryContents(const wxString& sDirPath)
{
	if (!wxDirExists(sDirPath))
	{
		return wxDir::Make(sDirPath, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
	}

	wxDir dir(sDirPath);
	if (!dir.IsOpened())
	{
		return false;
	}

	wxString sEntry;
	bool bHasEntry = dir.GetFirst(
		&sEntry,
		wxEmptyString,
		wxDIR_DIRS | wxDIR_FILES | wxDIR_HIDDEN);

	while (bHasEntry)
	{
		const wxString sFull = sDirPath + wxFileName::GetPathSeparator() + sEntry;
		if (wxDirExists(sFull))
		{
			if (!RemoveDirectoryRecursive(sFull))
			{
				return false;
			}
		}
		else
		{
			wxRemoveFile(sFull);
		}
		bHasEntry = dir.GetNext(&sEntry);
	}

	return true;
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
			wxLogError("AiModelReset: schema create failed: %s", pszErr);
			sqlite3_free(pszErr);
		}
		return false;
	}
	return true;
}

bool ResetTrainingDatabase(const std::string& sDatabasePath, std::string* psError)
{
	if (sDatabasePath.empty())
	{
		if (NULL != psError)
		{
			*psError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_DB_PATH);
		}
		return false;
	}

	const wxString sDbPath = ToWxPath(sDatabasePath);
	wxRemoveFile(sDbPath);

	const wxString sParent = wxPathOnly(sDbPath);
	if (!sParent.empty() && !wxDirExists(sParent))
	{
		wxDir::Make(sParent, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
	}

	sqlite3* pDb = NULL;
	if (sqlite3_open(sDatabasePath.c_str(), &pDb) != SQLITE_OK)
	{
		if (NULL != pDb)
		{
			sqlite3_close(pDb);
		}
		if (NULL != psError)
		{
			*psError = LocFmtPath(
				STRING_ID::STR_SETTINGS_AI_RESET_ERR_DB_CREATE_FMT, sDatabasePath);
		}
		return false;
	}

	const bool bOk = EnsureTrainingDatabaseSchema(pDb);
	sqlite3_close(pDb);

	if (!bOk && NULL != psError)
	{
		*psError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_DB_SCHEMA);
	}
	return bOk;
}

void RemoveProjectModelFiles(const std::string& sProjectPath)
{
	wxDir dir(ToWxPath(sProjectPath));
	if (!dir.IsOpened())
	{
		return;
	}

	wxString sEntry;
	bool bHasEntry = dir.GetFirst(&sEntry, wxEmptyString, wxDIR_FILES);
	while (bHasEntry)
	{
		const std::string sName = sEntry.ToStdString();
		if (sName.compare(0, 6, "model-") == 0)
		{
			wxRemoveFile(ToWxPath(JoinPath(sProjectPath, sName)));
		}
		bHasEntry = dir.GetNext(&sEntry);
	}
}

bool RemovePathIfExists(const std::string& sPath)
{
	const wxString sWxPath = ToWxPath(sPath);
	if (wxDirExists(sWxPath))
	{
		return RemoveDirectoryRecursive(sWxPath);
	}
	if (wxFileExists(sWxPath))
	{
		return wxRemoveFile(sWxPath);
	}
	return true;
}

bool CreateStagingDirectory(wxString& sOutDir)
{
	const wxString sBase = wxStandardPaths::Get().GetTempDir();
	for (int nAttempt = 0; nAttempt < 16; ++nAttempt)
	{
		sOutDir.Printf(
			wxT("%s%c%s_%u_%d"),
			sBase.c_str(),
			wxFileName::GetPathSeparator(),
			wxT("taggin_dd_reset"),
			static_cast<unsigned>(wxGetUTCTimeMillis().GetValue()),
			nAttempt);
		if (wxDirExists(sOutDir))
		{
			continue;
		}
		if (wxDir::Make(sOutDir, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL))
		{
			return true;
		}
	}
	return false;
}

} // namespace

AiModelResetResult ResetAiModelToBaseline(const DeepDanbooruConfig& cfg)
{
	AiModelResetResult result;
	result.bSuccess = false;

	const std::string sBaselineProject = DeepDanbooruConfig::BaselineProjectName();
	const std::string sActiveProjectPath = cfg.ProjectPath();
	const std::string sBaselineProjectPath =
		JoinPath(cfg.RootDir(), sBaselineProject);

	if (sActiveProjectPath.empty() || sBaselineProjectPath.empty())
	{
		result.sError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_ROOT_PROJECT);
		return result;
	}

	if (!wxDirExists(ToWxPath(sBaselineProjectPath)))
	{
		result.sError = LocFmtPath(
			STRING_ID::STR_SETTINGS_AI_RESET_ERR_BASELINE_FOLDER_FMT,
			sBaselineProjectPath);
		return result;
	}

	const DeepDanbooruProjectModelInfo baselineModel =
		DeepDanbooruConfig::ResolveProjectModel(cfg.RootDir(), sBaselineProject);
	if (baselineModel.sModelPath.empty() || !baselineModel.bModelFileExists)
	{
		result.sError = LocFmtPath(
			STRING_ID::STR_SETTINGS_AI_RESET_ERR_BASELINE_MODEL_FMT,
			baselineModel.sModelPath);
		return result;
	}

	const std::string sBaselineTags = JoinPath(sBaselineProjectPath, "tags.txt");
	if (!wxFileExists(ToWxPath(sBaselineTags)))
	{
		result.sError = LocFmtPath(
			STRING_ID::STR_SETTINGS_AI_RESET_ERR_BASELINE_TAGS_FMT, sBaselineTags);
		return result;
	}

	const std::string sBaselineBackup =
		JoinPath(sBaselineProjectPath, "tags.txt.model_backup");
	const bool bHasBaselineBackup = wxFileExists(ToWxPath(sBaselineBackup));

	wxString sTempDir;
	if (!CreateStagingDirectory(sTempDir))
	{
		result.sError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_TEMP_DIR);
		return result;
	}

	const wxString sTempModel = sTempDir + wxFileName::GetPathSeparator() + wxT("model.h5");
	const wxString sTempTags = sTempDir + wxFileName::GetPathSeparator() + wxT("tags.txt");
	const wxString sTempBackup = sTempDir + wxFileName::GetPathSeparator() + wxT("tags.txt.model_backup");

	if (!wxCopyFile(ToWxPath(baselineModel.sModelPath), sTempModel, true)
		|| !wxCopyFile(ToWxPath(sBaselineTags), sTempTags, true))
	{
		result.sError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_STAGE_MODEL_TAGS);
		RemoveDirectoryRecursive(sTempDir);
		return result;
	}
	if (bHasBaselineBackup
		&& !wxCopyFile(ToWxPath(sBaselineBackup), sTempBackup, true))
	{
		result.sError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_STAGE_BACKUP);
		RemoveDirectoryRecursive(sTempDir);
		return result;
	}

	if (!wxDirExists(ToWxPath(sActiveProjectPath)))
	{
		wxDir::Make(ToWxPath(sActiveProjectPath), wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
	}

	RemoveProjectModelFiles(sActiveProjectPath);
	RemovePathIfExists(JoinPath(sActiveProjectPath, "checkpoints"));
	RemovePathIfExists(JoinPath(sActiveProjectPath, "backup"));
	RemovePathIfExists(cfg.TagsFilePath());
	RemovePathIfExists(JoinPath(sActiveProjectPath, "tags.txt.model_backup"));

	const DeepDanbooruProjectModelInfo activeModel = cfg.ResolveProjectModel();
	const std::string sActiveModelPath = activeModel.sModelPath.empty()
		? JoinPath(sActiveProjectPath, "model-" + baselineModel.sModelType + ".h5")
		: activeModel.sModelPath;

	if (!wxCopyFile(sTempModel, ToWxPath(sActiveModelPath), true)
		|| !wxCopyFile(sTempTags, ToWxPath(cfg.TagsFilePath()), true))
	{
		result.sError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_RESTORE_MODEL_TAGS);
		RemoveDirectoryRecursive(sTempDir);
		return result;
	}
	if (bHasBaselineBackup
		&& !wxCopyFile(sTempBackup, ToWxPath(JoinPath(sActiveProjectPath, "tags.txt.model_backup")), true))
	{
		result.sError = LocUtf8(STRING_ID::STR_SETTINGS_AI_RESET_ERR_RESTORE_BACKUP);
		RemoveDirectoryRecursive(sTempDir);
		return result;
	}

	RemoveDirectoryRecursive(sTempDir);

	if (!ClearDirectoryContents(ToWxPath(cfg.ImagesDir())))
	{
		result.sError = LocFmtPath(
			STRING_ID::STR_SETTINGS_AI_RESET_ERR_CLEAR_IMAGES_FMT, cfg.ImagesDir());
		return result;
	}

	if (!ResetTrainingDatabase(cfg.DatabasePath(), &result.sError))
	{
		return result;
	}

	const std::string sPendingManifest =
		JoinPath(ParentDirectoryOfFile(cfg.DatabasePath()), "pending_images.txt");
	RemovePathIfExists(sPendingManifest);

	CDeepDanbooruManager::instance().ClearPendingQueue();

	DeepDanbooruConfig& mutableCfg = DeepDanbooruConfig::instance();
	mutableCfg.SetLastTrainHeadOnly(false);
	mutableCfg.InvalidateModelBackupCache();
	mutableCfg.Save();

	result.bSuccess = true;
	return result;
}
