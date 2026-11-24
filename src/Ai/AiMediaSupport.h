#ifndef AI_MEDIA_SUPPORT_H
#define AI_MEDIA_SUPPORT_H

#include "Ai/IAiModelBackend.h"
#include "File.h"
#include "Media/MediaFileType.h"

#include <string>
#include <vector>

/* ========================================================================= */
/* ============================= AiMediaSupport ============================ */
/* ========================================================================= */
/* Single filtering point that matches files against each model backend's
   declared media capability (IAiModelBackend::SupportsMediaKind). Used only
   inside CAiManager and its private services. No wxWidgets dependency. */
/* ========================================================================= */
namespace AiMediaSupport
{
	bool BackendSupportsKind(const IAiModelBackend* pBackend, EMediaKind eKind);
	bool BackendSupportsPath(const IAiModelBackend* pBackend, const std::string& sPath);

	inline bool BackendSupportsFile(const IAiModelBackend* pBackend, PFile pFile)
	{
		return (NULL != pFile) && BackendSupportsKind(pBackend, pFile->GetMediaKind());
	}

	/* True when at least one backend with an interrogation capability
	   supports eKind. */
	bool AnyInterrogatorSupportsKind(
		const std::vector<IAiModelBackend*>& rBackends,
		EMediaKind                           eKind);

	inline bool AnyInterrogatorSupportsFile(
		const std::vector<IAiModelBackend*>& rBackends,
		PFile                                pFile)
	{
		return (NULL != pFile) && AnyInterrogatorSupportsKind(rBackends, pFile->GetMediaKind());
	}

	/* Paths from rPaths that pBackend supports, order preserved. */
	std::vector<std::string> FilterSupportedPaths(
		const IAiModelBackend*          pBackend,
		const std::vector<std::string>& rPaths);
}

#endif
