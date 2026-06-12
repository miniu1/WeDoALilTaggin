#define _CRT_SECURE_NO_WARNINGS
#include "CatalogModel.h"

#include "DeepDanbooru.h"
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

	if (!TagManager::instance().CommitNewFile(pFile))
	{
		return NULL;
	}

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
	FireChanged();
	return pFile;
}

bool CatalogModel::Remove(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}

	if (!TagManager::instance().DeleteFile(pFile))
	{
		wxLogError("Could not remove the file from the catalog.");
		return false;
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
