#define _CRT_SECURE_NO_WARNINGS
#include "CatalogModel.h"

#include "Ai/IAiFeedbackStore.h"
#include "Ai/IAiTrainingEngine.h"
#include "Media/ThumbnailProviders.h"
#include "TagManager.h"

#include "logging/Logging.h"

CatalogModel::CatalogModel(IAiTrainingEngine& rTraining, IAiFeedbackStore& rFeedback)
	: m_rTraining(rTraining),
	  m_rFeedback(rFeedback)
{
}

const std::vector<PFile>& CatalogModel::Files() const
{
	return TagManager::instance().files();
}

PFile CatalogModel::AddFromPath(const wxString& sPath)
{
	if (sPath.empty())
	{
		return NULL;
	}

	PFile pFile = new File();
	/* Catalog paths are UTF-8 (views, DB lookups and AI scripts decode them so). */
	pFile->SetFilePath(sPath.ToStdString(wxConvUTF8));

	if (!TagManager::instance().CommitNewFile(pFile))
	{
		return NULL;
	}

	m_rTraining.AddNewFile(pFile);
	FireChanged();
	return pFile;
}

bool CatalogModel::Remove(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	m_rTraining.RemoveNewFile(pFile);

	const std::string sFilePath = pFile->GetFilePath();

	if (!TagManager::instance().DeleteFile(pFile))
	{
		LOGERR("Could not remove the file from the catalog.");
		return false;
	}

	if (!sFilePath.empty())
	{
		m_rFeedback.DeleteFeedbackForPath(sFilePath);
	}

	FireChanged();
	return true;
}

bool CatalogModel::Save(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	const bool bOk = TagManager::instance().PersistFile(pFile);
	if (bOk)
	{
		FireChanged();
	}
	return bOk;
}

bool CatalogModel::DeleteAll()
{
	bool bOk = false;

	if (!TagManager::instance().DeleteAll())
	{
	}
	else
	{
		FireChanged();
		bOk = true;
	}

	return bOk;
}

std::string CatalogModel::DatabasePath() const
{
	const char* pszPath = TagManager::instance().DatabasePath();
	return (NULL != pszPath) ? pszPath : "";
}

void CatalogModel::SetDatabasePath(const std::string& sPath)
{
	TagManager::instance().SetDatabasePath(sPath.c_str());
}

CThumbnail CatalogModel::LoadThumbnail(PFile pFile) const
{
	CThumbnail thumb;
	if (NULL != pFile)
	{
		thumb.eKind = pFile->GetMediaKind();
		const IThumbnailProvider* const pProvider =
			CThumbnailProviderRegistry::instance().Find(thumb.eKind);
		if ((NULL != pProvider) && !pProvider->Load(pFile->GetFilePath(), thumb.Image))
		{
			thumb.Image = wxImage();
		}
	}
	return thumb;
}

void CatalogModel::NotifyChanged()
{
	FireChanged();
}

void CatalogModel::FireChanged()
{
	if (m_fnOnChanged)
	{
		m_fnOnChanged();
	}
}
