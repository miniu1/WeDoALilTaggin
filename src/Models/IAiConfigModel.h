#ifndef I_AI_CONFIG_MODEL_H
#define I_AI_CONFIG_MODEL_H

#include "Ai/AiConfigTypes.h"

#include <string>

/* UI mediator for AI preferences (thresholds, backend mode, paths, auto-add). */
class IAiConfigModel
{
public:
	virtual ~IAiConfigModel() {}

	virtual float PrimaryThreshold() const = 0;
	virtual float SecondaryThreshold() const = 0;
	virtual float ExpandedTagThreshold() const = 0;
	virtual bool  AutoAddInterrogationEnabled() const = 0;

	virtual InterrogateBackend InterrogateBackendMode() const = 0;
	virtual PrimaryImageBackend PrimaryImageBackendMode() const = 0;
	virtual bool ClipAutoPromote() const = 0;
	virtual int  ClipPromoteAcceptCount() const = 0;
	virtual bool ClipInterrogateDebug() const = 0;

	virtual std::string ModelFingerprint() const = 0;
	virtual std::string RootDir() const = 0;
	virtual std::string ProjectName() const = 0;
	virtual std::string PythonPath() const = 0;
	virtual std::string DatabasePath() const = 0;
	virtual std::string ImagesDir() const = 0;
	virtual std::string ClipScriptsDir() const = 0;
	virtual std::string WdScriptsDir() const = 0;
	virtual std::string WdModelDir() const = 0;
	virtual std::string WdModelRepo() const = 0;
	virtual std::string BaselineProjectName() const = 0;

	virtual void SetRootDir(const std::string& sRootDir) = 0;
	virtual void SetProjectName(const std::string& sProjectName) = 0;
	virtual void SetPythonPath(const std::string& sPythonPath) = 0;
	virtual void SetDatabasePath(const std::string& sDatabasePath) = 0;
	virtual void SetImagesDir(const std::string& sImagesDir) = 0;
	virtual void SetPrimaryThreshold(float fThreshold) = 0;
	virtual void SetExpandedTagThreshold(float fThreshold) = 0;
	virtual void SetAutoAddInterrogationEnabled(bool bEnabled) = 0;
	virtual void SetInterrogateBackendMode(InterrogateBackend eMode) = 0;
	virtual void SetPrimaryImageBackendMode(PrimaryImageBackend eMode) = 0;
	virtual void SetSecondaryThreshold(float fThreshold) = 0;
	virtual void SetClipScriptsDir(const std::string& sScriptsDir) = 0;
	virtual void SetClipPromoteAcceptCount(int nCount) = 0;
	virtual void SetClipAutoPromote(bool bEnabled) = 0;
	virtual void SetClipInterrogateDebug(bool bEnabled) = 0;
	virtual void SetWdScriptsDir(const std::string& sScriptsDir) = 0;
	virtual void SetWdModelDir(const std::string& sModelDir) = 0;
	virtual void SetWdModelRepo(const std::string& sModelRepo) = 0;

	virtual void Save() = 0;
	virtual bool ResetAiModelToBaseline(std::string* psError) = 0;
};

#endif
