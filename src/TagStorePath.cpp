#include "TagStorePath.h"

#include "Top.h"

#include <cstdio>
#include <string>

namespace {

bool TagStoreFileExists(const char* pszPath)
{
	bool bExists = false;
	if (NULL != pszPath && '\0' != pszPath[0])
	{
		FILE* pFile = fopen(pszPath, "rb");
		if (NULL != pFile)
		{
			fclose(pFile);
			bExists = true;
		}
	}
	return bExists;
}

bool TagStorePathNonEmpty(const char* pszPath)
{
	return (NULL != pszPath && '\0' != pszPath[0]);
}

std::string TagStoreJoinDirFile(const char* pszDirectory, const char* pszFile)
{
	std::string sPath;
	if (TagStorePathNonEmpty(pszDirectory))
	{
		sPath = pszDirectory;
		const char cLast = sPath[sPath.size() - 1];
		if (cLast != '\\' && cLast != '/')
		{
			sPath += PATH_DELIMITOR;
		}
		sPath += pszFile;
	}
	return sPath;
}

} /* anonymous namespace */

std::string ResolveTagStoreDatabasePath(
	const char* pszOverride,
	const char* pszExecutableDirectory,
	const char* pszEnvironmentValue)
{
	std::string sPath;

	if (TagStorePathNonEmpty(pszOverride))
	{
		sPath = pszOverride;
	}
	else if (TagStorePathNonEmpty(pszEnvironmentValue))
	{
		sPath = pszEnvironmentValue;
	}
	else if (TagStoreFileExists(TAG_STORE_DEFAULT_FILENAME))
	{
		sPath = TAG_STORE_DEFAULT_FILENAME;
	}
	else
	{
		const std::string sBesideExe = TagStoreJoinDirFile(
			pszExecutableDirectory,
			TAG_STORE_DEFAULT_FILENAME);
		if (TagStoreFileExists(sBesideExe.c_str()))
		{
			sPath = sBesideExe;
		}
		else
		{
			sPath = TAG_STORE_DEFAULT_FILENAME;
		}
	}

	return sPath;
}
