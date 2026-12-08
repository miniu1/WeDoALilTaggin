#include "AiConfigModel.h"

#include "Ai/IAiConfigStore.h"

AiConfigModel::AiConfigModel(IAiConfigStore& rStore)
	: m_rStore(rStore)
{
}

float AiConfigModel::PrimaryThreshold() const
{
	return m_rStore.PrimaryThreshold();
}

float AiConfigModel::SecondaryThreshold() const
{
	return m_rStore.SecondaryThreshold();
}

float AiConfigModel::ExpandedTagThreshold() const
{
	return m_rStore.ExpandedTagThreshold();
}

bool AiConfigModel::AutoAddInterrogationEnabled() const
{
	return m_rStore.AutoAddInterrogationEnabled();
}

InterrogateBackend AiConfigModel::InterrogateBackendMode() const
{
	return m_rStore.InterrogateBackendMode();
}

PrimaryImageBackend AiConfigModel::PrimaryImageBackendMode() const
{
	return m_rStore.PrimaryImageBackendMode();
}

bool AiConfigModel::ClipAutoPromote() const
{
	return m_rStore.ClipAutoPromote();
}

int AiConfigModel::ClipPromoteAcceptCount() const
{
	return m_rStore.ClipPromoteAcceptCount();
}

bool AiConfigModel::ClipInterrogateDebug() const
{
	return m_rStore.ClipInterrogateDebug();
}

std::string AiConfigModel::ModelFingerprint() const
{
	return m_rStore.ModelFingerprint();
}

std::string AiConfigModel::RootDir() const
{
	return m_rStore.RootDir();
}

std::string AiConfigModel::ProjectName() const
{
	return m_rStore.ProjectName();
}

std::string AiConfigModel::PythonPath() const
{
	return m_rStore.PythonPath();
}

std::string AiConfigModel::DatabasePath() const
{
	return m_rStore.DatabasePath();
}

std::string AiConfigModel::ImagesDir() const
{
	return m_rStore.ImagesDir();
}

std::string AiConfigModel::ClipScriptsDir() const
{
	return m_rStore.ClipScriptsDir();
}

std::string AiConfigModel::WdScriptsDir() const
{
	return m_rStore.WdScriptsDir();
}

std::string AiConfigModel::WdModelDir() const
{
	return m_rStore.WdModelDir();
}

std::string AiConfigModel::WdModelRepo() const
{
	return m_rStore.WdModelRepo();
}

std::string AiConfigModel::BaselineProjectName() const
{
	return m_rStore.BaselineProjectName();
}

void AiConfigModel::SetRootDir(const std::string& sRootDir)
{
	m_rStore.SetRootDir(sRootDir);
}

void AiConfigModel::SetProjectName(const std::string& sProjectName)
{
	m_rStore.SetProjectName(sProjectName);
}

void AiConfigModel::SetPythonPath(const std::string& sPythonPath)
{
	m_rStore.SetPythonPath(sPythonPath);
}

void AiConfigModel::SetDatabasePath(const std::string& sDatabasePath)
{
	m_rStore.SetDatabasePath(sDatabasePath);
}

void AiConfigModel::SetImagesDir(const std::string& sImagesDir)
{
	m_rStore.SetImagesDir(sImagesDir);
}

void AiConfigModel::SetPrimaryThreshold(float fThreshold)
{
	m_rStore.SetPrimaryThreshold(fThreshold);
}

void AiConfigModel::SetExpandedTagThreshold(float fThreshold)
{
	m_rStore.SetExpandedTagThreshold(fThreshold);
}

void AiConfigModel::SetAutoAddInterrogationEnabled(bool bEnabled)
{
	m_rStore.SetAutoAddInterrogationEnabled(bEnabled);
}

void AiConfigModel::SetInterrogateBackendMode(InterrogateBackend eMode)
{
	m_rStore.SetInterrogateBackendMode(eMode);
}

void AiConfigModel::SetPrimaryImageBackendMode(PrimaryImageBackend eMode)
{
	m_rStore.SetPrimaryImageBackendMode(eMode);
}

void AiConfigModel::SetSecondaryThreshold(float fThreshold)
{
	m_rStore.SetSecondaryThreshold(fThreshold);
}

void AiConfigModel::SetClipScriptsDir(const std::string& sScriptsDir)
{
	m_rStore.SetClipScriptsDir(sScriptsDir);
}

void AiConfigModel::SetClipPromoteAcceptCount(int nCount)
{
	m_rStore.SetClipPromoteAcceptCount(nCount);
}

void AiConfigModel::SetClipAutoPromote(bool bEnabled)
{
	m_rStore.SetClipAutoPromote(bEnabled);
}

void AiConfigModel::SetClipInterrogateDebug(bool bEnabled)
{
	m_rStore.SetClipInterrogateDebug(bEnabled);
}

void AiConfigModel::SetWdScriptsDir(const std::string& sScriptsDir)
{
	m_rStore.SetWdScriptsDir(sScriptsDir);
}

void AiConfigModel::SetWdModelDir(const std::string& sModelDir)
{
	m_rStore.SetWdModelDir(sModelDir);
}

void AiConfigModel::SetWdModelRepo(const std::string& sModelRepo)
{
	m_rStore.SetWdModelRepo(sModelRepo);
}

void AiConfigModel::Save()
{
	m_rStore.Save();
}

bool AiConfigModel::ResetAiModelToBaseline(std::string* psError)
{
	return m_rStore.ResetAiModelToBaseline(psError);
}
