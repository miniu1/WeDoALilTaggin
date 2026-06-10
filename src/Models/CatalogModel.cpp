#define _CRT_SECURE_NO_WARNINGS
#include "CatalogModel.h"

#include "DeepDanbooru.h"
#include "HistoryManager.h"
#include "TagManager.h"
#include "UiIds.h"

#include <wx/log.h>

#include <cstdio>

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
	pFile->SetFilePath(sPath.ToStdString());

	if (!TagManager::instance().addFile(pFile))
	{
		delete pFile;
		return NULL;
	}

	if (TagManager::instance().SaveFileToDatabase(pFile))
	{
		/* Record only after the DB row exists so the snapshot captures a
		   valid file id for Undo. */
		HistoryManager::instance().RecordFileAdded(pFile);

		FILE* pNewFilesTextFile = fopen(NEW_FILES_FILEPATH, "a");
		if (NULL == pNewFilesTextFile)
		{
			wxLogError("Failed to open file: %s", NEW_FILES_FILEPATH);
		}
		else
		{
			fprintf(pNewFilesTextFile, "%s\n", pFile->GetFilePath().c_str());
			fclose(pNewFilesTextFile);
		}

		CDeepDanbooruManager::instance().AddNewFile(pFile);
	}

	FireChanged();
	return pFile;
}

bool CatalogModel::Remove(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	const FileSnapshot snap = HistoryManager::CaptureFile(pFile);

	if (!TagManager::instance().DeleteFileFromDatabase(pFile))
	{
		wxLogError("Could not remove the file from the database.");
		return false;
	}

	if (!TagManager::instance().removeFile(pFile))
	{
		wxLogError("Removed from database but failed to unregister the file in memory.");
		return false;
	}

	HistoryManager::instance().RecordFileDeleted(snap);
	FireChanged();
	return true;
}

bool CatalogModel::Save(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	const bool bOk = TagManager::instance().SaveFileToDatabase(pFile);
	if (bOk)
	{
		FireChanged();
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
