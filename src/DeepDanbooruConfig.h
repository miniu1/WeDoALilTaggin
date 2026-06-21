#ifndef DEEPDANBOORU_CONFIG_H
#define DEEPDANBOORU_CONFIG_H

#include <string>

/* Persisted DeepDanbooru / model-feedback settings (settings.ini). */
class DeepDanbooruConfig
{
public:
	static DeepDanbooruConfig& instance();

	DeepDanbooruConfig(const DeepDanbooruConfig&)            = delete;
	DeepDanbooruConfig& operator=(const DeepDanbooruConfig&) = delete;

	void Load();
	void Save();

	const std::string& RootDir() const { return m_sRootDir; }
	const std::string& ProjectName() const { return m_sProjectName; }
	const std::string& PythonPath() const { return m_sPythonPath; }
	const std::string& DatabasePath() const { return m_sDatabasePath; }
	const std::string& ImagesDir() const { return m_sImagesDir; }
	float              DefaultThreshold() const { return m_fDefaultThreshold; }
	bool               AutoAddInterrogation() const { return m_bAutoAddInterrogation; }

	void SetRootDir(const std::string& s);
	void SetProjectName(const std::string& s);
	void SetPythonPath(const std::string& s);
	void SetDatabasePath(const std::string& s);
	void SetImagesDir(const std::string& s);
	void SetDefaultThreshold(float f);
	void SetAutoAddInterrogation(bool b);

	std::string ProjectPath() const;
	std::string TagsFilePath() const;
	std::string ModelPath() const;

	/* Per-tag score threshold; falls back to DefaultThreshold(). */
	float ThresholdForTag(const std::string& sTag) const;
	void  SetThresholdForTag(const std::string& sTag, float f);

private:
	DeepDanbooruConfig();

	std::string m_sRootDir;
	std::string m_sProjectName;
	std::string m_sPythonPath;
	std::string m_sDatabasePath;
	std::string m_sImagesDir;
	float       m_fDefaultThreshold;
	bool        m_bAutoAddInterrogation;
};

#endif
