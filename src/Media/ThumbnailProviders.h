#ifndef THUMBNAIL_PROVIDERS_H
#define THUMBNAIL_PROVIDERS_H

#include "Media/MediaFileType.h"

#include <wx/image.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* =========================== Thumbnail providers ========================= */
/* ========================================================================= */
/* Backend strategies that turn a catalog path into a still wxImage. The
   registry picks the first provider that supports a file's EMediaKind, so a
   new kind (video frame grab, document first page, ...) is one provider class
   plus one Register() call in EnsureDefaultProviders. */
/* ========================================================================= */
class IThumbnailProvider
{
public:
	virtual ~IThumbnailProvider() {}

	virtual bool Supports(EMediaKind eKind) const = 0;

	/* Fill rOut from sUtf8Path; false (rOut untouched or invalid) on failure. */
	virtual bool Load(const std::string& sUtf8Path, wxImage& rOut) const = 0;
};

/* Decodes the file itself with wxImage. Also handles Unknown so files with
   unrecognised extensions keep today's "try to decode it" behaviour. */
class CImageThumbnailProvider : public IThumbnailProvider
{
public:
	bool Supports(EMediaKind eKind) const override;
	bool Load(const std::string& sUtf8Path, wxImage& rOut) const override;
};

/* Decodes embedded cover art (TagLib) from audio files. */
class CAudioCoverArtThumbnailProvider : public IThumbnailProvider
{
public:
	bool Supports(EMediaKind eKind) const override;
	bool Load(const std::string& sUtf8Path, wxImage& rOut) const override;
};

/* Video still: embedded poster (TagLib PICTURE / covr) when present, else a
   Shell-extracted frame. Failure leaves the image invalid so views keep the
   film-strip placeholder. */
class CVideoThumbnailProvider : public IThumbnailProvider
{
public:
	bool Supports(EMediaKind eKind) const override;
	bool Load(const std::string& sUtf8Path, wxImage& rOut) const override;
};

class CThumbnailProviderRegistry
{
public:
	static CThumbnailProviderRegistry& instance();

	CThumbnailProviderRegistry(const CThumbnailProviderRegistry&)            = delete;
	CThumbnailProviderRegistry& operator=(const CThumbnailProviderRegistry&) = delete;

	/* Non-owning; providers must outlive the registry (statics). */
	void Register(const IThumbnailProvider* pProvider);

	/* First registered provider supporting eKind, or NULL. */
	const IThumbnailProvider* Find(EMediaKind eKind);

private:
	CThumbnailProviderRegistry();

	void EnsureDefaultProviders();

	std::vector<const IThumbnailProvider*> m_providers;
	bool                                   m_bDefaultsRegistered;
};

#endif
