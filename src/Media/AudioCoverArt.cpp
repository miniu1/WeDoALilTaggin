#include "Media/AudioCoverArt.h"

#ifndef TAGLIB_STATIC
#define TAGLIB_STATIC
#endif

#include <taglib/fileref.h>
#include <taglib/tbytevector.h>
#include <taglib/tlist.h>
#include <taglib/tvariant.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

const char* const kPictureProperty   = "PICTURE";
const char* const kPictureDataKey    = "data";
const char* const kPictureTypeKey    = "pictureType";
const char* const kFrontCoverType    = "Front Cover";
const bool        kReadAudioProperties = false;

#ifdef _WIN32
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

/* Catalog paths may be UTF-8 or locale (ANSI) encoded; accept either. */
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

bool PictureHasData(const TagLib::VariantMap& rPicture)
{
	bool bHasData = false;
	const TagLib::VariantMap::ConstIterator it = rPicture.find(kPictureDataKey);
	if (it != rPicture.end())
	{
		bHasData = !it->second.toByteVector().isEmpty();
	}
	return bHasData;
}

bool IsFrontCover(const TagLib::VariantMap& rPicture)
{
	bool bFront = false;
	const TagLib::VariantMap::ConstIterator it = rPicture.find(kPictureTypeKey);
	if (it != rPicture.end())
	{
		bFront = (it->second.toString() == TagLib::String(kFrontCoverType));
	}
	return bFront;
}

} /* anonymous namespace */

namespace AudioCoverArt
{

bool ExtractAudioCoverArt(
	const std::string&          sUtf8Path,
	std::vector<unsigned char>& rOutBytes)
{
	bool bFound = false;
	rOutBytes.clear();

#ifdef _WIN32
	const std::wstring sPath = CatalogPathToWide(sUtf8Path);
#else
	const std::string& sPath = sUtf8Path;
#endif

	if (sPath.empty())
	{
		bFound = false;
	}
	else
	{
		const TagLib::FileRef fileRef(sPath.c_str(), kReadAudioProperties);
		if (!fileRef.isNull())
		{
			const TagLib::List<TagLib::VariantMap> pictures =
				fileRef.complexProperties(kPictureProperty);

			const TagLib::VariantMap* pChosen = NULL;
			for (TagLib::List<TagLib::VariantMap>::ConstIterator it = pictures.begin();
				it != pictures.end();
				++it)
			{
				if (PictureHasData(*it))
				{
					if (NULL == pChosen)
					{
						pChosen = &(*it);
					}
					if (IsFrontCover(*it))
					{
						pChosen = &(*it);
						break;
					}
				}
			}

			if (NULL != pChosen)
			{
				const TagLib::ByteVector data =
					pChosen->find(kPictureDataKey)->second.toByteVector();
				rOutBytes.assign(
					reinterpret_cast<const unsigned char*>(data.data()),
					reinterpret_cast<const unsigned char*>(data.data()) + data.size());
				bFound = true;
			}
		}
	}

	return bFound;
}

} /* namespace AudioCoverArt */
