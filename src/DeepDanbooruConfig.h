#ifndef DEEPDANBOORU_CONFIG_H
#define DEEPDANBOORU_CONFIG_H

#include "Ai/AiConfigTypes.h"
#include "Ai/AiTrainingTypes.h"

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
using DeepDanbooruTrainParams = CAiTrainParams;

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

	/* String/scalar getters return by value under AiThreadSafety::Lock. */
	std::string        RootDir() const;
	std::string        ProjectName() const;
	std::string        PythonPath() const;
	std::string        DatabasePath() const;
	std::string        ImagesDir() const;
	float              DefaultThreshold() const;
	float              ExpandedTagThreshold() const;
	bool               AutoAddInterrogation() const;
	InterrogateBackend InterrogateBackendMode() const;
	PrimaryImageBackend PrimaryImageBackendMode() const;
	float              ClipThreshold() const;
	std::string        ClipScriptsDir() const;
	std::string        ClipModelName() const;
	std::string        ClipPretrainedName() const;
	std::string        ClipLoraPath() const;
	int                ClipPromoteAcceptCount() const;
	bool               ClipAutoPromote() const;
	bool               ClipInterrogateDebug() const;
	std::string        WdScriptsDir() const;
	std::string        WdModelDir() const;
	std::string        WdModelRepo() const;
	bool               LastTrainHeadOnly() const;
	std::string        LastDdTrainAt() const;
	bool               HasModelBackupSnapshot() const;
	std::string        LastTrainModeLabel() const;
	std::string        ModelFingerprint() const;
	std::set<std::string> ModelBackupTags() const;

	void SetRootDir(const std::string& s);
	void SetProjectName(const std::string& s);
	void SetPythonPath(const std::string& s);
	void SetDatabasePath(const std::string& s);
	void SetImagesDir(const std::string& s);
	void SetDefaultThreshold(float f);
	void SetExpandedTagThreshold(float f);
	void SetAutoAddInterrogation(bool b);
	void SetInterrogateBackendMode(InterrogateBackend mode);
	void SetPrimaryImageBackendMode(PrimaryImageBackend mode);
	void SetClipThreshold(float f);
	void SetClipScriptsDir(const std::string& s);
	void SetClipModelName(const std::string& s);
	void SetClipPretrainedName(const std::string& s);
	void SetClipLoraPath(const std::string& s);
	void SetClipPromoteAcceptCount(int n);
	void SetClipAutoPromote(bool b);
	void SetClipInterrogateDebug(bool b);
	void SetWdScriptsDir(const std::string& s);
	void SetWdModelDir(const std::string& s);
	void SetWdModelRepo(const std::string& s);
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

	std::string m_sRootDir;
	std::string m_sProjectName;
	std::string m_sPythonPath;
	std::string m_sDatabasePath;
	std::string m_sImagesDir;
	float       m_fDefaultThreshold;
	float       m_fExpandedTagThreshold;
	bool        m_bAutoAddInterrogation;
	InterrogateBackend m_interrogateBackend;
	PrimaryImageBackend m_primaryImageBackend;
	float       m_fClipThreshold;
	std::string m_sClipScriptsDir;
	std::string m_sClipModelName;
	std::string m_sClipPretrainedName;
	std::string m_sClipLoraPath;
	int         m_nClipPromoteAcceptCount;
	bool        m_bClipAutoPromote;
	bool        m_bClipInterrogateDebug;
	std::string m_sWdScriptsDir;
	std::string m_sWdModelDir;
	std::string m_sWdModelRepo;
	bool        m_bLastTrainHeadOnly;
	std::string m_sLastDdTrainAt;
};

#endif
