#include "Media/ThumbnailProviders.h"

#include "Media/AudioCoverArt.h"
#include "Media/VideoThumbnail.h"

#include <wx/log.h>
#include <wx/mstream.h>

#include <cstdlib>
#include <cstring>
#include <mutex>

namespace {

/* Catalog paths may be UTF-8 (DB / FromUTF8 callers) or locale-encoded
   (wxString::ToStdString callers); accept either. */
wxString CatalogPathToWx(const std::string& sPath)
{
	wxString sWx = wxString::FromUTF8(sPath.c_str());
	if (sWx.empty() && !sPath.empty())
	{
		sWx = wxString(sPath.c_str());
	}
	return sWx;
}

} /* anonymous namespace */

/* ---------------------------- CImageThumbnailProvider -------------------- */

bool CImageThumbnailProvider::Supports(EMediaKind eKind) const
{
	return (EMediaKind::Image == eKind) || (EMediaKind::Unknown == eKind);
}

bool CImageThumbnailProvider::Load(const std::string& sUtf8Path, wxImage& rOut) const
{
	bool bOk = false;
	if (!sUtf8Path.empty())
	{
		/* Undecodable files are expected (Unknown kind); keep wx quiet. */
		wxLogNull noLog;
		bOk = rOut.LoadFile(CatalogPathToWx(sUtf8Path), wxBITMAP_TYPE_ANY)
			&& rOut.IsOk();
	}
	return bOk;
}

/* ------------------------ CAudioCoverArtThumbnailProvider ---------------- */

bool CAudioCoverArtThumbnailProvider::Supports(EMediaKind eKind) const
{
	return EMediaKind::Audio == eKind;
}

bool CAudioCoverArtThumbnailProvider::Load(const std::string& sUtf8Path, wxImage& rOut) const
{
	bool bOk = false;
	std::vector<unsigned char> bytes;
	if (AudioCoverArt::ExtractAudioCoverArt(sUtf8Path, bytes) && !bytes.empty())
	{
		wxLogNull noLog;
		wxMemoryInputStream stream(&bytes[0], bytes.size());
		bOk = rOut.LoadFile(stream, wxBITMAP_TYPE_ANY) && rOut.IsOk();
	}
	return bOk;
}

/* ---------------------------- CVideoThumbnailProvider -------------------- */

bool CVideoThumbnailProvider::Supports(EMediaKind eKind) const
{
	return EMediaKind::Video == eKind;
}

bool CVideoThumbnailProvider::Load(const std::string& sUtf8Path, wxImage& rOut) const
{
	bool bOk = false;
	rOut = wxImage();

	/* Prefer an embedded poster (MP4 covr / attached pic) when TagLib finds one. */
	std::vector<unsigned char> posterBytes;
	if (AudioCoverArt::ExtractAudioCoverArt(sUtf8Path, posterBytes) && !posterBytes.empty())
	{
		wxLogNull noLog;
		wxMemoryInputStream stream(&posterBytes[0], posterBytes.size());
		if (rOut.LoadFile(stream, wxBITMAP_TYPE_ANY) && rOut.IsOk())
		{
			bOk = true;
		}
		else
		{
			rOut = wxImage();
		}
	}

	if (!bOk)
	{
		std::vector<unsigned char> rgb;
		int nWidth = 0;
		int nHeight = 0;
		if (!VideoThumbnail::ExtractShellThumbnailRgb(
				sUtf8Path,
				VideoThumbnail::kDefaultMaxEdgePx,
				rgb,
				&nWidth,
				&nHeight))
		{
		}
		else if ((nWidth < 1) || (nHeight < 1) || rgb.empty())
		{
		}
		else
		{
			/* wxImage takes ownership when static_data is false. */
			unsigned char* const pData = static_cast<unsigned char*>(
				malloc(rgb.size()));
			if (NULL == pData)
			{
			}
			else
			{
				memcpy(pData, &rgb[0], rgb.size());
				rOut = wxImage(nWidth, nHeight, pData, false);
				if (rOut.IsOk())
				{
					bOk = true;
				}
				else
				{
					free(pData);
					rOut = wxImage();
				}
			}
		}
	}

	return bOk;
}

/* --------------------------- CThumbnailProviderRegistry ------------------ */

CThumbnailProviderRegistry& CThumbnailProviderRegistry::instance()
{
	static CThumbnailProviderRegistry s_instance;
	return s_instance;
}

CThumbnailProviderRegistry::CThumbnailProviderRegistry()
	: m_bDefaultsRegistered(false)
{
}

void CThumbnailProviderRegistry::Register(const IThumbnailProvider* pProvider)
{
	if (NULL != pProvider)
	{
		m_providers.push_back(pProvider);
	}
}

void CThumbnailProviderRegistry::EnsureDefaultProviders()
{
	static std::mutex s_defaultsMutex;
	std::lock_guard<std::mutex> Lock(s_defaultsMutex);
	if (!m_bDefaultsRegistered)
	{
		static CImageThumbnailProvider         s_image;
		static CAudioCoverArtThumbnailProvider s_audioCoverArt;
		static CVideoThumbnailProvider         s_video;
		Register(&s_image);
		Register(&s_audioCoverArt);
		Register(&s_video);
		m_bDefaultsRegistered = true;
	}
}

const IThumbnailProvider* CThumbnailProviderRegistry::Find(EMediaKind eKind)
{
	EnsureDefaultProviders();

	const IThumbnailProvider* pFound = NULL;
	for (size_t i = 0; i < m_providers.size(); ++i)
	{
		if (m_providers[i]->Supports(eKind))
		{
			pFound = m_providers[i];
			break;
		}
	}
	return pFound;
}
