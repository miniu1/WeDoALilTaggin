#ifndef DEEPDANBOORU_CONFIG_H
#define DEEPDANBOORU_CONFIG_H

#include <set>
#include <string>
#include <vector>

/* Resolved from project.json: model-{type}.h5 (same path interrogation uses). */
struct DeepDanbooruProjectModelInfo
{
	std::string sModelType;
	std::string sModelPath;
	bool        bModelFileExists;
	bool        bProjectJsonFound;
};

/* Training hyperparameters read from project.json (train-project defaults). */
struct DeepDanbooruProjectTrainingContext
{
	int         nProjectEpochCount;
	float       fBaseLearningRate;
	int         nMinimumTagCount;
	std::string sTrainingDatabasePath;
	bool        bProjectJsonFound;
};

/* User-facing / computed training run settings. */
struct DeepDanbooruTrainParams
{
	int   nEpochCount;
	float fLearningRate;
	bool  bBlocked;
	int   nTrainingDbImages;
	int   nMaxEpochCount;
	bool  bHeadOnly;
	bool  bNewImagesOnly;
	bool  bSkipCheckpoints;
	std::vector<std::string> selectedFilePaths;
};

enum class InterrogateBackend
{
	Both          = 0,
	DanbooruOnly  = 1,
	ClipOnly      = 2
};

/* Persisted DeepDanbooru / model-feedback settings (settings.ini). */
class DeepDanbooruConfig
{
public:
	static DeepDanbooruConfig& instance();

	DeepDanbooruConfig(const DeepDanbooruConfig&)            = delete;
	DeepDanbooruConfig& operator=(const DeepDanbooruConfig&) = delete;

	void Load();
	void Save();
	void EnsureDefaults();

	/* App-local venv interpreter: <exe_dir>/.venv or <exe_parent>/.venv (repo root when running from Debug/). */
	static std::string DefaultPythonPath();

	const std::string& RootDir() const { return m_sRootDir; }
	const std::string& ProjectName() const { return m_sProjectName; }
	const std::string& PythonPath() const { return m_sPythonPath; }
	const std::string& DatabasePath() const { return m_sDatabasePath; }
	const std::string& ImagesDir() const { return m_sImagesDir; }
	float              DefaultThreshold() const { return m_fDefaultThreshold; }
	float              ExpandedTagThreshold() const { return m_fExpandedTagThreshold; }
	bool               AutoAddInterrogation() const { return m_bAutoAddInterrogation; }
	InterrogateBackend InterrogateBackendMode() const { return m_interrogateBackend; }
	float              ClipThreshold() const { return m_fClipThreshold; }
	const std::string& ClipScriptsDir() const { return m_sClipScriptsDir; }
	const std::string& ClipModelName() const { return m_sClipModelName; }
	const std::string& ClipPretrainedName() const { return m_sClipPretrainedName; }
	const std::string& ClipLoraPath() const { return m_sClipLoraPath; }
	int                ClipPromoteAcceptCount() const { return m_nClipPromoteAcceptCount; }
	bool               ClipAutoPromote() const { return m_bClipAutoPromote; }
	bool               ClipInterrogateDebug() const { return m_bClipInterrogateDebug; }
	bool               LastTrainHeadOnly() const { return m_bLastTrainHeadOnly; }
	const std::string& LastDdTrainAt() const { return m_sLastDdTrainAt; }
	bool               HasModelBackupSnapshot() const;
	std::string        LastTrainModeLabel() const;
	std::string        ModelFingerprint() const;
	const std::set<std::string>& ModelBackupTags() const;

	void SetRootDir(const std::string& s);
	void SetProjectName(const std::string& s);
	void SetPythonPath(const std::string& s);
	void SetDatabasePath(const std::string& s);
	void SetImagesDir(const std::string& s);
	void SetDefaultThreshold(float f);
	void SetExpandedTagThreshold(float f);
	void SetAutoAddInterrogation(bool b);
	void SetInterrogateBackendMode(InterrogateBackend mode);
	void SetClipThreshold(float f);
	void SetClipScriptsDir(const std::string& s);
	void SetClipModelName(const std::string& s);
	void SetClipPretrainedName(const std::string& s);
	void SetClipLoraPath(const std::string& s);
	void SetClipPromoteAcceptCount(int n);
	void SetClipAutoPromote(bool b);
	void SetClipInterrogateDebug(bool b);
	void SetLastTrainHeadOnly(bool b);
	void SetLastDdTrainAt(const std::string& s);

	void InvalidateModelBackupCache();

	std::string ProjectPath() const;
	std::string TagsFilePath() const;
	std::string ModelPath() const;

	/* Known-good DeepDanbooru project used to restore model/tags on reset. */
	static const char* BaselineProjectName();

	DeepDanbooruProjectModelInfo ResolveProjectModel() const;
	static DeepDanbooruProjectModelInfo ResolveProjectModel(
		const std::string& sRootDir,
		const std::string& sProjectName);

	DeepDanbooruProjectTrainingContext LoadProjectTrainingContext() const;
	static DeepDanbooruProjectTrainingContext LoadProjectTrainingContext(
		const std::string& sRootDir,
		const std::string& sProjectName);

	static int CountTrainingDbImages(
		const std::string& sDatabasePath,
		int                nMinimumTagCount);

	/* Per-tag score threshold; expanded tags use ExpandedTagThreshold(). */
	float ThresholdForTag(const std::string& sTag) const;
	void  SetThresholdForTag(const std::string& sTag, float f);

	/* True when tag was added after tags.txt.model_backup (post-expand vocabulary). */
	bool IsExpandedTag(const std::string& sTag) const;

private:
	DeepDanbooruConfig();

	void EnsureModelBackupTagsLoaded() const;

	std::string m_sRootDir;
	std::string m_sProjectName;
	std::string m_sPythonPath;
	std::string m_sDatabasePath;
	std::string m_sImagesDir;
	float       m_fDefaultThreshold;
	float       m_fExpandedTagThreshold;
	bool        m_bAutoAddInterrogation;
	InterrogateBackend m_interrogateBackend;
	float       m_fClipThreshold;
	std::string m_sClipScriptsDir;
	std::string m_sClipModelName;
	std::string m_sClipPretrainedName;
	std::string m_sClipLoraPath;
	int         m_nClipPromoteAcceptCount;
	bool        m_bClipAutoPromote;
	bool        m_bClipInterrogateDebug;
	bool        m_bLastTrainHeadOnly;
	std::string m_sLastDdTrainAt;

	mutable bool               m_bModelBackupTagsLoaded;
	mutable std::set<std::string> m_modelBackupTags;
};

#endif
