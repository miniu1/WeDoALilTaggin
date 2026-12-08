#ifndef AI_CONFIG_MODEL_H
#define AI_CONFIG_MODEL_H

#include "IAiConfigModel.h"

class IAiConfigStore;

class AiConfigModel : public IAiConfigModel
{
public:
	explicit AiConfigModel(IAiConfigStore& rStore);

	float PrimaryThreshold() const override;
	float SecondaryThreshold() const override;
	float ExpandedTagThreshold() const override;
	bool  AutoAddInterrogationEnabled() const override;

	InterrogateBackend InterrogateBackendMode() const override;
	PrimaryImageBackend PrimaryImageBackendMode() const override;
	bool ClipAutoPromote() const override;
	int  ClipPromoteAcceptCount() const override;
	bool ClipInterrogateDebug() const override;

	std::string ModelFingerprint() const override;
	std::string RootDir() const override;
	std::string ProjectName() const override;
	std::string PythonPath() const override;
	std::string DatabasePath() const override;
	std::string ImagesDir() const override;
	std::string ClipScriptsDir() const override;
	std::string WdScriptsDir() const override;
	std::string WdModelDir() const override;
	std::string WdModelRepo() const override;
	std::string BaselineProjectName() const override;

	void SetRootDir(const std::string& sRootDir) override;
	void SetProjectName(const std::string& sProjectName) override;
	void SetPythonPath(const std::string& sPythonPath) override;
	void SetDatabasePath(const std::string& sDatabasePath) override;
	void SetImagesDir(const std::string& sImagesDir) override;
	void SetPrimaryThreshold(float fThreshold) override;
	void SetExpandedTagThreshold(float fThreshold) override;
	void SetAutoAddInterrogationEnabled(bool bEnabled) override;
	void SetInterrogateBackendMode(InterrogateBackend eMode) override;
	void SetPrimaryImageBackendMode(PrimaryImageBackend eMode) override;
	void SetSecondaryThreshold(float fThreshold) override;
	void SetClipScriptsDir(const std::string& sScriptsDir) override;
	void SetClipPromoteAcceptCount(int nCount) override;
	void SetClipAutoPromote(bool bEnabled) override;
	void SetClipInterrogateDebug(bool bEnabled) override;
	void SetWdScriptsDir(const std::string& sScriptsDir) override;
	void SetWdModelDir(const std::string& sModelDir) override;
	void SetWdModelRepo(const std::string& sModelRepo) override;

	void Save() override;
	bool ResetAiModelToBaseline(std::string* psError) override;

private:
	IAiConfigStore& m_rStore;
};

#endif
