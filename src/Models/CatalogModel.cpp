#define _CRT_SECURE_NO_WARNINGS
#include "CatalogModel.h"

#include "Ai/IAiFeedbackStore.h"
#include "Ai/IAiTrainingEngine.h"
#include "Media/MediaDurationProbe.h"
#include "Media/MediaFileType.h"
#include "Media/ThumbnailProviders.h"
#include "TagManager.h"

#include <wx/filefn.h>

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
	PFile pAdded = NULL;

	/* Catalog paths are UTF-8 (views, DB lookups and AI scripts decode them so). */
	const std::string sUtf8Path = sPath.ToStdString(wxConvUTF8);
	if (sUtf8Path.empty())
	{
		LOGWARN("Add file requested with an empty path");
	}
	else if (!wxFileExists(sPath))
	{
		LOGWARN("Add file requested for [%s], but it does not exist or is a folder", sUtf8Path.c_str());
	}
	else
	{
		PFile pFile = new File();
		pFile->SetFilePath(sUtf8Path);
		LOGINFO(
			"Adding file [%s] (media kind %d)",
			sUtf8Path.c_str(),
			static_cast<int>(pFile->GetMediaKind()));

		/* CommitNewFile deletes pFile on failure and logs the reason. */
		if (!TagManager::instance().CommitNewFile(pFile))
		{
			LOGWARN("File [%s] was not added to the catalog", sUtf8Path.c_str());
		}
		else
		{
			m_rTraining.AddNewFile(pFile);
			FireChanged();
			pAdded = pFile;
		}
	}

	return pAdded;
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


bool CatalogModel::EnsureDurationMs(PFile pFile, int64_t* pnOutMs)
{
	bool bOk = false;

	if (NULL == pnOutMs)
	{
		LOGERR("EnsureDurationMs: out pointer is NULL");
	}
	else if (NULL == pFile)
	{
		LOGERR("EnsureDurationMs: file is NULL");
	}
	else if (TagManager::instance().LoadFileDurationMs(pFile, pnOutMs))
	{
		bOk = true;
	}
	else if (EMediaKind::Video != pFile->GetMediaKind())
	{
		*pnOutMs = 0;
	}
	else
	{
		int64_t nProbedMs = 0;
		if (!MediaDurationProbe::ProbeDurationMs(pFile->GetFilePath(), &nProbedMs))
		{
			*pnOutMs = 0;
			LOGINFO("EnsureDurationMs: probe failed for %s", pFile->GetFilePath().c_str());
		}
		else if (!TagManager::instance().SaveFileDurationMs(pFile, nProbedMs))
		{
			*pnOutMs = nProbedMs;
			bOk = true;
			LOGERR("EnsureDurationMs: cache write failed; returning probed value");
		}
		else
		{
			*pnOutMs = nProbedMs;
			bOk = true;
		}
	}

	return bOk;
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
