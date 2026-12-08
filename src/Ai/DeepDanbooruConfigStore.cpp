#include "Ai/DeepDanbooruConfigStore.h"

#include "AiModelReset.h"
#include "DeepDanbooruConfig.h"

CDeepDanbooruConfigStore& CDeepDanbooruConfigStore::instance()
{
	static CDeepDanbooruConfigStore s_instance;
	return s_instance;
}

float CDeepDanbooruConfigStore::PrimaryThreshold() const
{
	return DeepDanbooruConfig::instance().DefaultThreshold();
}

float CDeepDanbooruConfigStore::SecondaryThreshold() const
{
	return DeepDanbooruConfig::instance().ClipThreshold();
}

float CDeepDanbooruConfigStore::ExpandedTagThreshold() const
{
	return DeepDanbooruConfig::instance().ExpandedTagThreshold();
}

bool CDeepDanbooruConfigStore::AutoAddInterrogationEnabled() const
{
	return DeepDanbooruConfig::instance().AutoAddInterrogation();
}

std::string CDeepDanbooruConfigStore::ModelFingerprint() const
{
	return DeepDanbooruConfig::instance().ModelFingerprint();
}

InterrogateBackend CDeepDanbooruConfigStore::InterrogateBackendMode() const
{
	return DeepDanbooruConfig::instance().InterrogateBackendMode();
}

PrimaryImageBackend CDeepDanbooruConfigStore::PrimaryImageBackendMode() const
{
	return DeepDanbooruConfig::instance().PrimaryImageBackendMode();
}

bool CDeepDanbooruConfigStore::ClipAutoPromote() const
{
	return DeepDanbooruConfig::instance().ClipAutoPromote();
}

int CDeepDanbooruConfigStore::ClipPromoteAcceptCount() const
{
	return DeepDanbooruConfig::instance().ClipPromoteAcceptCount();
}

bool CDeepDanbooruConfigStore::ClipInterrogateDebug() const
{
	return DeepDanbooruConfig::instance().ClipInterrogateDebug();
}

std::string CDeepDanbooruConfigStore::RootDir() const
{
	return DeepDanbooruConfig::instance().RootDir();
}

std::string CDeepDanbooruConfigStore::ProjectName() const
{
	return DeepDanbooruConfig::instance().ProjectName();
}

std::string CDeepDanbooruConfigStore::PythonPath() const
{
	return DeepDanbooruConfig::instance().PythonPath();
}

std::string CDeepDanbooruConfigStore::DatabasePath() const
{
	return DeepDanbooruConfig::instance().DatabasePath();
}

std::string CDeepDanbooruConfigStore::ImagesDir() const
{
	return DeepDanbooruConfig::instance().ImagesDir();
}

std::string CDeepDanbooruConfigStore::ClipScriptsDir() const
{
	return DeepDanbooruConfig::instance().ClipScriptsDir();
}

std::string CDeepDanbooruConfigStore::WdScriptsDir() const
{
	return DeepDanbooruConfig::instance().WdScriptsDir();
}

std::string CDeepDanbooruConfigStore::WdModelDir() const
{
	return DeepDanbooruConfig::instance().WdModelDir();
}

std::string CDeepDanbooruConfigStore::WdModelRepo() const
{
	return DeepDanbooruConfig::instance().WdModelRepo();
}

std::string CDeepDanbooruConfigStore::BaselineProjectName() const
{
	return std::string(DeepDanbooruConfig::BaselineProjectName());
}

void CDeepDanbooruConfigStore::SetRootDir(const std::string& sRootDir)
{
	DeepDanbooruConfig::instance().SetRootDir(sRootDir);
}

void CDeepDanbooruConfigStore::SetProjectName(const std::string& sProjectName)
{
	DeepDanbooruConfig::instance().SetProjectName(sProjectName);
}

void CDeepDanbooruConfigStore::SetPythonPath(const std::string& sPythonPath)
{
	DeepDanbooruConfig::instance().SetPythonPath(sPythonPath);
}

void CDeepDanbooruConfigStore::SetDatabasePath(const std::string& sDatabasePath)
{
	DeepDanbooruConfig::instance().SetDatabasePath(sDatabasePath);
}

void CDeepDanbooruConfigStore::SetImagesDir(const std::string& sImagesDir)
{
	DeepDanbooruConfig::instance().SetImagesDir(sImagesDir);
}

void CDeepDanbooruConfigStore::SetPrimaryThreshold(float fThreshold)
{
	DeepDanbooruConfig::instance().SetDefaultThreshold(fThreshold);
}

void CDeepDanbooruConfigStore::SetExpandedTagThreshold(float fThreshold)
{
	DeepDanbooruConfig::instance().SetExpandedTagThreshold(fThreshold);
}

void CDeepDanbooruConfigStore::SetAutoAddInterrogationEnabled(bool bEnabled)
{
	DeepDanbooruConfig::instance().SetAutoAddInterrogation(bEnabled);
}

void CDeepDanbooruConfigStore::SetInterrogateBackendMode(InterrogateBackend eMode)
{
	DeepDanbooruConfig::instance().SetInterrogateBackendMode(eMode);
}

void CDeepDanbooruConfigStore::SetPrimaryImageBackendMode(PrimaryImageBackend eMode)
{
	DeepDanbooruConfig::instance().SetPrimaryImageBackendMode(eMode);
}

void CDeepDanbooruConfigStore::SetSecondaryThreshold(float fThreshold)
{
	DeepDanbooruConfig::instance().SetClipThreshold(fThreshold);
}

void CDeepDanbooruConfigStore::SetClipScriptsDir(const std::string& sScriptsDir)
{
	DeepDanbooruConfig::instance().SetClipScriptsDir(sScriptsDir);
}

void CDeepDanbooruConfigStore::SetClipPromoteAcceptCount(int nCount)
{
	DeepDanbooruConfig::instance().SetClipPromoteAcceptCount(nCount);
}

void CDeepDanbooruConfigStore::SetClipAutoPromote(bool bEnabled)
{
	DeepDanbooruConfig::instance().SetClipAutoPromote(bEnabled);
}

void CDeepDanbooruConfigStore::SetClipInterrogateDebug(bool bEnabled)
{
	DeepDanbooruConfig::instance().SetClipInterrogateDebug(bEnabled);
}

void CDeepDanbooruConfigStore::SetWdScriptsDir(const std::string& sScriptsDir)
{
	DeepDanbooruConfig::instance().SetWdScriptsDir(sScriptsDir);
}

void CDeepDanbooruConfigStore::SetWdModelDir(const std::string& sModelDir)
{
	DeepDanbooruConfig::instance().SetWdModelDir(sModelDir);
}

void CDeepDanbooruConfigStore::SetWdModelRepo(const std::string& sModelRepo)
{
	DeepDanbooruConfig::instance().SetWdModelRepo(sModelRepo);
}

void CDeepDanbooruConfigStore::Save()
{
	DeepDanbooruConfig::instance().Save();
}

bool CDeepDanbooruConfigStore::ResetAiModelToBaseline(std::string* psError)
{
	bool bSuccess = false;
	const AiModelResetResult Result = ::ResetAiModelToBaseline(DeepDanbooruConfig::instance());
	if (Result.bSuccess)
	{
		bSuccess = true;
	}
	else if (NULL != psError)
	{
		*psError = Result.sError;
	}
	return bSuccess;
}
