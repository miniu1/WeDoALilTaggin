#include "Media/OpenWithDefaultApp.h"

#include "logging/Logging.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#pragma comment(lib, "shell32.lib")
#endif

namespace {

#ifdef _WIN32
const wchar_t* const kOpenVerb = L"open";
const int            kShellShowNormal = SW_SHOWNORMAL;

std::wstring MultiByteToWide(const std::string& sText, UINT unCodePage, DWORD dwFlags)
{
	std::wstring sWide;
	const int nSrcLen = static_cast<int>(sText.size());
	const int nLen = MultiByteToWideChar(unCodePage, dwFlags, sText.c_str(), nSrcLen, NULL, 0);
	if (nLen > 0)
	{
		sWide.resize(static_cast<size_t>(nLen));
		MultiByteToWideChar(unCodePage, dwFlags, sText.c_str(), nSrcLen, &sWide[0], nLen);
	}
	return sWide;
}

std::wstring CatalogPathToWide(const std::string& sPath)
{
	std::wstring sWide;
	if (!sPath.empty())
	{
		sWide = MultiByteToWide(sPath, CP_UTF8, MB_ERR_INVALID_CHARS);
		if (sWide.empty())
		{
			sWide = MultiByteToWide(sPath, CP_ACP, 0);
		}
	}
	return sWide;
}
#endif

} /* anonymous namespace */

namespace OpenWithDefaultApp
{

bool Open(const std::string& sUtf8Path)
{
	bool bOk = false;

	if (sUtf8Path.empty())
	{
		LOGERR("OpenWithDefaultApp: empty path");
	}
#ifdef _WIN32
	else
	{
		const std::wstring sWide = CatalogPathToWide(sUtf8Path);
		if (sWide.empty())
		{
			LOGERR("OpenWithDefaultApp: path conversion failed");
		}
		else
		{
			/* SE_ERR_* errors are <= 32; success returns a HINSTANCE value > 32. */
			const INT_PTR nResult = reinterpret_cast<INT_PTR>(
				ShellExecuteW(
					NULL,
					kOpenVerb,
					sWide.c_str(),
					NULL,
					NULL,
					kShellShowNormal));
			if (nResult <= 32)
			{
				LOGERR(
					"OpenWithDefaultApp: ShellExecuteW failed (%lld) for %s",
					static_cast<long long>(nResult),
					sUtf8Path.c_str());
			}
			else
			{
				bOk = true;
			}
		}
	}
#else
	else
	{
		(void)sUtf8Path;
		LOGINFO("OpenWithDefaultApp: not implemented on this platform");
	}
#endif

	return bOk;
}

} /* namespace OpenWithDefaultApp */
