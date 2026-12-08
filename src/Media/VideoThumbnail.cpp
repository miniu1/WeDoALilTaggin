#include "Media/VideoThumbnail.h"

#include "logging/Logging.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shobjidl.h>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

namespace {

#ifdef _WIN32
const int kBytesPerPixelBgra = 4;
const int kBytesPerPixelRgb  = 3;
const int kMinThumbEdgePx    = 16;
const int kBitsPerPixelBgra  = 32;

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

bool HbitmapToRgb(
	HBITMAP                     hBitmap,
	std::vector<unsigned char>& rOutRgb,
	int*                        pnOutWidth,
	int*                        pnOutHeight)
{
	bool bOk = false;
	rOutRgb.clear();

	BITMAP bm = {};
	HDC hDc = NULL;
	std::vector<unsigned char> bgra;

	if ((NULL == hBitmap) || (NULL == pnOutWidth) || (NULL == pnOutHeight))
	{
		LOGERR("HbitmapToRgb: null argument");
	}
	else if (0 == GetObject(hBitmap, sizeof(bm), &bm))
	{
		LOGINFO("HbitmapToRgb: GetObject failed");
	}
	else if ((bm.bmWidth < 1) || (bm.bmHeight < 1))
	{
		LOGINFO("HbitmapToRgb: empty bitmap");
	}
	else
	{
		hDc = CreateCompatibleDC(NULL);
		if (NULL == hDc)
		{
			LOGINFO("HbitmapToRgb: CreateCompatibleDC failed");
		}
		else
		{
			BITMAPINFO bmi = {};
			bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
			bmi.bmiHeader.biWidth = bm.bmWidth;
			bmi.bmiHeader.biHeight = -bm.bmHeight; /* top-down */
			bmi.bmiHeader.biPlanes = 1;
			bmi.bmiHeader.biBitCount = static_cast<WORD>(kBitsPerPixelBgra);
			bmi.bmiHeader.biCompression = BI_RGB;

			const size_t nPixelCount =
				static_cast<size_t>(bm.bmWidth) * static_cast<size_t>(bm.bmHeight);
			bgra.resize(nPixelCount * static_cast<size_t>(kBytesPerPixelBgra));

			const int nCopied = GetDIBits(
				hDc,
				hBitmap,
				0,
				static_cast<UINT>(bm.bmHeight),
				&bgra[0],
				&bmi,
				DIB_RGB_COLORS);
			if (nCopied != bm.bmHeight)
			{
				LOGINFO("HbitmapToRgb: GetDIBits failed");
			}
			else
			{
				rOutRgb.resize(nPixelCount * static_cast<size_t>(kBytesPerPixelRgb));
				for (size_t i = 0; i < nPixelCount; ++i)
				{
					const size_t nBgra = i * static_cast<size_t>(kBytesPerPixelBgra);
					const size_t nRgb = i * static_cast<size_t>(kBytesPerPixelRgb);
					rOutRgb[nRgb + 0] = bgra[nBgra + 2]; /* R */
					rOutRgb[nRgb + 1] = bgra[nBgra + 1]; /* G */
					rOutRgb[nRgb + 2] = bgra[nBgra + 0]; /* B */
				}
				*pnOutWidth = bm.bmWidth;
				*pnOutHeight = bm.bmHeight;
				bOk = true;
			}
		}
	}

	if (NULL != hDc)
	{
		DeleteDC(hDc);
	}
	return bOk;
}
#endif

} /* anonymous namespace */

namespace VideoThumbnail
{

bool ExtractShellThumbnailRgb(
	const std::string&          sUtf8Path,
	int                         nMaxEdgePx,
	std::vector<unsigned char>& rOutRgb,
	int*                        pnOutWidth,
	int*                        pnOutHeight)
{
	bool bOk = false;
	rOutRgb.clear();
	if (NULL != pnOutWidth)
	{
		*pnOutWidth = 0;
	}
	if (NULL != pnOutHeight)
	{
		*pnOutHeight = 0;
	}

	if ((NULL == pnOutWidth) || (NULL == pnOutHeight))
	{
		LOGERR("ExtractShellThumbnailRgb: out size pointer is NULL");
	}
	else if (sUtf8Path.empty())
	{
		LOGERR("ExtractShellThumbnailRgb: empty path");
	}
	else if (nMaxEdgePx < kMinThumbEdgePx)
	{
		LOGERR("ExtractShellThumbnailRgb: max edge too small (%d)", nMaxEdgePx);
	}
#ifdef _WIN32
	else
	{
		const std::wstring sWide = CatalogPathToWide(sUtf8Path);
		IShellItem* pItem = NULL;
		IShellItemImageFactory* pFactory = NULL;
		HBITMAP hBitmap = NULL;

		const HRESULT hrInit = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
		const bool bComOwned = (S_OK == hrInit);

		if (sWide.empty())
		{
			LOGERR("ExtractShellThumbnailRgb: path conversion failed");
		}
		else if (
			FAILED(SHCreateItemFromParsingName(
				sWide.c_str(),
				NULL,
				IID_PPV_ARGS(&pItem))))
		{
			LOGINFO("ExtractShellThumbnailRgb: SHCreateItemFromParsingName failed");
		}
		else if (FAILED(pItem->QueryInterface(IID_PPV_ARGS(&pFactory))))
		{
			LOGINFO("ExtractShellThumbnailRgb: IShellItemImageFactory unavailable");
		}
		else
		{
			SIZE sz = {};
			sz.cx = nMaxEdgePx;
			sz.cy = nMaxEdgePx;
			/* RESIZETOFIT: ask Shell for a still (poster / decoded frame) sized
			   into the box. Not INCACHEONLY / THUMBNAILONLY so extraction may run. */
			const HRESULT hrImage = pFactory->GetImage(
				sz,
				SIIGBF_RESIZETOFIT | SIIGBF_BIGGERSIZEOK,
				&hBitmap);
			if (FAILED(hrImage) || (NULL == hBitmap))
			{
				LOGINFO("ExtractShellThumbnailRgb: GetImage failed");
			}
			else if (!HbitmapToRgb(hBitmap, rOutRgb, pnOutWidth, pnOutHeight))
			{
				LOGINFO("ExtractShellThumbnailRgb: bitmap conversion failed");
			}
			else
			{
				bOk = true;
			}
		}

		if (NULL != hBitmap)
		{
			DeleteObject(hBitmap);
		}
		if (NULL != pFactory)
		{
			pFactory->Release();
		}
		if (NULL != pItem)
		{
			pItem->Release();
		}
		if (bComOwned)
		{
			CoUninitialize();
		}
	}
#else
	else
	{
		(void)nMaxEdgePx;
		LOGINFO("ExtractShellThumbnailRgb: not implemented on this platform");
	}
#endif

	return bOk;
}

} /* namespace VideoThumbnail */
