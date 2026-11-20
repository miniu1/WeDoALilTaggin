#include "Ai/ClipTagEmbeddingIndex.h"

#include "Ai/TagEmbeddingMath.h"
#include "Ai/TagSimilarityConstants.h"
#include "ClipInterrogator.h"
#include "DeepDanbooruConfig.h"
#include "TagManager.h"
#include "logging/Logging.h"

#include <wx/filename.h>
#include <wx/stdpaths.h>

#include <set>

namespace {

const char* const kTagEmbeddingDbFileName = "tag_embeddings.sqlite";

std::string DefaultEmbeddingDbPath()
{
	wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
	fn.SetFullName(wxString(kTagEmbeddingDbFileName, wxConvUTF8));
	return fn.GetFullPath().ToStdString();
}

} /* anonymous namespace */

CClipTagEmbeddingIndex& CClipTagEmbeddingIndex::instance()
{
	static CClipTagEmbeddingIndex sIndex;
	return sIndex;
}

CClipTagEmbeddingIndex::CClipTagEmbeddingIndex()
	: m_Store(DefaultEmbeddingDbPath())
	, m_bLoaded(false)
{
}

CClipTagEmbeddingIndex::CClipTagEmbeddingIndex(const std::string& sDatabasePath)
	: m_Store(sDatabasePath)
	, m_bLoaded(false)
{
}

CClipTagEmbeddingIndex::~CClipTagEmbeddingIndex()
{
}

std::string CClipTagEmbeddingIndex::BuildModelKey() const
{
	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	return cfg.ClipModelName() + "|" + cfg.ClipPretrainedName() + "|" + cfg.ClipLoraPath();
}

bool CClipTagEmbeddingIndex::EncodeMissing(
	const std::vector<std::string>& rTexts,
	std::string*                    psError)
{
	bool bRet = false;
	if (rTexts.empty())
	{
		bRet = true;
	}
	else
	{
		std::vector<std::pair<std::string, std::vector<float> > > encoded;
		if (!Clip::EncodeTextEmbeddings(
				DeepDanbooruConfig::instance(), rTexts, encoded, psError))
		{
			bRet = false;
		}
		else
		{
			for (size_t i = 0; i < encoded.size(); ++i)
			{
				m_Store.PutEmbedding(encoded[i].first, encoded[i].second);
			}
			bRet = true;
		}
	}
	return bRet;
}

bool CClipTagEmbeddingIndex::EnsureReady()
{
	bool bRet = false;
	const std::string sModelKey = BuildModelKey();
	if (m_bLoaded && m_sLoadedModelKey == sModelKey)
	{
		bRet = true;
	}
	else
	{
		m_Store.SetActiveModelKey(sModelKey);
		m_bLoaded = m_Store.LoadActiveModelIntoMemory();
		m_sLoadedModelKey = sModelKey;
		bRet = m_bLoaded;
	}
	return bRet;
}

std::vector<SimilarTagHit> CClipTagEmbeddingIndex::FindSimilarTags(
	const std::string& sQuery,
	size_t             unTopK,
	float              fAbsoluteFloor,
	float              fRelativeMargin)
{
	std::vector<SimilarTagHit> hits;
	if (sQuery.empty())
	{
		return hits;
	}

	if (!EnsureReady())
	{
		LOGWARN("ClipTagEmbeddingIndex: failed to load embedding cache");
		return hits;
	}

	const std::vector<PTag>& rTags = TagManager::instance().tags();
	std::vector<std::string> missing;
	std::set<std::string> seenMissing;
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL == rTags[i])
		{
			continue;
		}
		const std::string sName = rTags[i]->getName();
		if (sName.empty() || m_Store.HasEmbedding(sName))
		{
			continue;
		}
		if (seenMissing.insert(sName).second)
		{
			missing.push_back(sName);
		}
	}
	if (!m_Store.HasEmbedding(sQuery)
		&& seenMissing.insert(sQuery).second)
	{
		missing.push_back(sQuery);
	}

	if (!missing.empty())
	{
		std::string sError;
		if (!EncodeMissing(missing, &sError))
		{
			LOGWARN(
				"ClipTagEmbeddingIndex: encode failed: %s",
				sError.empty() ? "unknown" : sError.c_str());
			return hits;
		}
	}

	const std::vector<float>* pQuery = m_Store.GetEmbedding(sQuery);
	if (NULL == pQuery)
	{
		LOGWARN("ClipTagEmbeddingIndex: query embedding missing after encode");
		return hits;
	}

	std::vector<TagEmbeddingMath::EmbeddingEntry> catalog;
	catalog.reserve(rTags.size());
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL == rTags[i])
		{
			continue;
		}
		const std::string sName = rTags[i]->getName();
		const std::vector<float>* pVec = m_Store.GetEmbedding(sName);
		if (NULL == pVec)
		{
			continue;
		}
		TagEmbeddingMath::EmbeddingEntry entry;
		entry.sName = sName;
		entry.Vector = *pVec;
		catalog.push_back(entry);
	}

	const size_t unEffectiveTopK =
		(0 == unTopK) ? kTagSimilarityDefaultTopK : unTopK;
	const std::vector<TagEmbeddingMath::RankedHit> ranked = TagEmbeddingMath::RankSimilar(
		*pQuery,
		catalog,
		unEffectiveTopK,
		fAbsoluteFloor,
		fRelativeMargin);

	for (size_t i = 0; i < ranked.size(); ++i)
	{
		SimilarTagHit hit;
		hit.sTagName = ranked[i].sName;
		hit.fScore = ranked[i].fScore;
		hits.push_back(hit);
	}
	return hits;
}
