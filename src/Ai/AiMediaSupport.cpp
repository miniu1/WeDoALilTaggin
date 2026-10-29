#include "Ai/AiMediaSupport.h"

namespace AiMediaSupport
{

bool BackendSupportsKind(const IAiModelBackend* pBackend, EMediaKind eKind)
{
	return (NULL != pBackend) && pBackend->SupportsMediaKind(eKind);
}

bool BackendSupportsPath(const IAiModelBackend* pBackend, const std::string& sPath)
{
	return BackendSupportsKind(pBackend, MediaFileType::ClassifyMediaPath(sPath));
}

bool AnyInterrogatorSupportsKind(
	const std::vector<IAiModelBackend*>& rBackends,
	EMediaKind                           eKind)
{
	bool bAny = false;
	for (size_t i = 0; (i < rBackends.size()) && !bAny; ++i)
	{
		const IAiModelBackend* const pBackend = rBackends[i];
		bAny = (NULL != pBackend)
			&& (NULL != pBackend->Interrogation())
			&& pBackend->SupportsMediaKind(eKind);
	}
	return bAny;
}

std::vector<std::string> FilterSupportedPaths(
	const IAiModelBackend*          pBackend,
	const std::vector<std::string>& rPaths)
{
	std::vector<std::string> supported;
	for (size_t i = 0; i < rPaths.size(); ++i)
	{
		if (BackendSupportsPath(pBackend, rPaths[i]))
		{
			supported.push_back(rPaths[i]);
		}
	}
	return supported;
}

} /* namespace AiMediaSupport */
