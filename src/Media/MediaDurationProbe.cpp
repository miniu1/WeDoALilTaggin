#include "Media/MediaDurationProbe.h"

#include "logging/Logging.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <propsys.h>
#include <propkey.h>
#include <propvarutil.h>
#include <shobjidl.h>

#pragma comment(lib, "propsys.lib")
#pragma comment(lib, "ole32.lib")
#endif

namespace {

#ifdef _WIN32
const int64_t kHundredNsPerMs = 10000;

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

namespace MediaDurationProbe
{

bool ProbeDurationMs(const std::string& sPath, int64_t* pnOutMs)
{
	bool bOk = false;

	if (NULL != pnOutMs)
	{
		*pnOutMs = 0;
	}

	if (NULL == pnOutMs)
	{
		LOGERR("ProbeDurationMs: out pointer is NULL");
	}
	else if (sPath.empty())
	{
		LOGERR("ProbeDurationMs: empty path");
	}
#ifdef _WIN32
	else
	{
		const std::wstring sWide = CatalogPathToWide(sPath);
		IPropertyStore* pStore = NULL;
		PROPVARIANT     prop;
		PropVariantInit(&prop);

		const HRESULT hrInit = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
		const bool    bComOwned = (S_OK == hrInit);
		/* S_FALSE / RPC_E_CHANGED_MODE: COM already live on this thread. */

		if (sWide.empty())
		{
			LOGERR("ProbeDurationMs: path conversion failed");
		}
		else if (
			FAILED(SHGetPropertyStoreFromParsingName(
				sWide.c_str(),
				NULL,
				GPS_DEFAULT,
				IID_PPV_ARGS(&pStore))))
		{
			LOGINFO("ProbeDurationMs: property store unavailable for path");
		}
		else if (FAILED(pStore->GetValue(PKEY_Media_Duration, &prop)))
		{
			LOGINFO("ProbeDurationMs: System.Media.Duration missing");
		}
		else if (VT_UI8 != prop.vt)
		{
			LOGINFO("ProbeDurationMs: unexpected duration variant type %u",
				static_cast<unsigned>(prop.vt));
		}
		else
		{
			/* Shell stores duration in 100-nanosecond units. */
			*pnOutMs = static_cast<int64_t>(prop.uhVal.QuadPart / kHundredNsPerMs);
			bOk = (*pnOutMs >= 0);
		}

		PropVariantClear(&prop);
		if (NULL != pStore)
		{
			pStore->Release();
		}
		if (bComOwned)
		{
			CoUninitialize();
		}
	}
#else
	else
	{
		(void)sPath;
		LOGINFO("ProbeDurationMs: not implemented on this platform");
	}
#endif

	return bOk;
}

} /* namespace MediaDurationProbe */
