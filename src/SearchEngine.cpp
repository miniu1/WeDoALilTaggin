#include "SearchEngine.h"

#include "Ai/ITagSimilarityProvider.h"
#include "Ai/TagSimilarityConstants.h"
#include "Ai/TagSimilarityToken.h"
#include "TagManager.h"

#include <wx/string.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <set>
#include <string>
#include <vector>

namespace {

ITagSimilarityProvider* g_pTagSimilarityProvider = NULL;

/* ASCII lower-case used for case-insensitive comparisons. */
std::string ToLower(const std::string& sIn)
{
	std::string s = sIn;
	for (size_t i = 0; i < s.size(); ++i)
	{
		s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
	}
	return s;
}

bool ContainsCI(const std::string& sHay, const std::string& sNeedle)
{
	if (sNeedle.empty())
	{
		return true;
	}
	return ToLower(sHay).find(ToLower(sNeedle)) != std::string::npos;
}

/* Split a query string into tokens, honoring double quotes. Each token keeps
   its leading operator character (`-` or `~`) and any `tag:` / `attr:` / `entity:`
   / `file:` / similarity prefix. Uses UTF-8 so ≈ survives tokenization. */
std::vector<std::string> Tokenize(const wxString& sRaw)
{
	std::vector<std::string> out;
	const wxScopedCharBuffer utf8 = sRaw.ToUTF8();
	const std::string s =
		(NULL != utf8.data()) ? std::string(utf8.data(), utf8.length()) : std::string();
	std::string cur;
	bool bInQuotes = false;
	for (size_t i = 0; i < s.size(); ++i)
	{
		const char c = s[i];
		if (c == '"')
		{
			bInQuotes = !bInQuotes;
			continue;
		}
		if (!bInQuotes && std::isspace(static_cast<unsigned char>(c)))
		{
			if (!cur.empty())
			{
				out.push_back(cur);
				cur.clear();
			}
			continue;
		}
		cur.push_back(c);
	}
	if (!cur.empty())
	{
		out.push_back(cur);
	}
	return out;
}

/* Peel off a leading `-` (NOT) or `~` (OR), then similarity (≈ / similar:),
   then any `tag:` / `attr:` / `entity:` / `file:` namespace prefix. */
struct ParsedTok {
	FilterOp op;
	enum class Ns { Auto, Tag, Attr, Entity, File } ns;
	bool bSimilar;
	std::string sIdent;
};

ParsedTok ParseToken(const std::string& sTok)
{
	ParsedTok r;
	r.op       = FilterOp::And;
	r.ns       = ParsedTok::Ns::Auto;
	r.bSimilar = false;
	r.sIdent   = sTok;

	if (!r.sIdent.empty() && r.sIdent[0] == '-')
	{
		r.op     = FilterOp::Not;
		r.sIdent = r.sIdent.substr(1);
	}
	else if (!r.sIdent.empty() && r.sIdent[0] == '~')
	{
		r.op     = FilterOp::Or;
		r.sIdent = r.sIdent.substr(1);
	}

	r.bSimilar = StripTagSimilarityPrefix(r.sIdent);

	struct NsPrefix { const char* sz; ParsedTok::Ns ns; };
	const NsPrefix kPrefixes[] = {
		{ "tag:",    ParsedTok::Ns::Tag    },
		{ "attr:",   ParsedTok::Ns::Attr   },
		{ "entity:", ParsedTok::Ns::Entity },
		{ "file:",   ParsedTok::Ns::File   }
	};
	for (size_t i = 0; i < sizeof(kPrefixes) / sizeof(kPrefixes[0]); ++i)
	{
		const std::string sP = kPrefixes[i].sz;
		if (r.sIdent.size() >= sP.size()
			&& 0 == std::strncmp(r.sIdent.c_str(), sP.c_str(), sP.size()))
		{
			r.ns     = kPrefixes[i].ns;
			r.sIdent = r.sIdent.substr(sP.size());
			break;
		}
	}
	return r;
}

// TODO: ideally most of these functions should be moved to TagManager.cpp
PTag FindTagByName(const std::string& sName)
{
	const std::vector<PTag>& rTags = TagManager::instance().tags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags[i] && rTags[i]->getName() == sName)
		{
			return rTags[i];
		}
	}
	return NULL;
}

void AddSimilarTagTerms(SearchFilter& rFilter, const ParsedTok& rTok)
{
	ITagSimilarityProvider* pProvider = g_pTagSimilarityProvider;
	if (NULL == pProvider)
	{
		PTag pExact = FindTagByName(rTok.sIdent);
		if (NULL != pExact)
		{
			const FilterOp expandOp =
				(rTok.op == FilterOp::Not) ? FilterOp::Not : FilterOp::Or;
			rFilter.AddTag(pExact, expandOp);
		}
		else
		{
			rFilter.AddFileName(rTok.sIdent, rTok.op);
		}
	}
	else
	{
		const std::vector<SimilarTagHit> hits = pProvider->FindSimilarTags(
			rTok.sIdent,
			kTagSimilarityDefaultTopK,
			kTagSimilarityAbsoluteFloor,
			kTagSimilarityRelativeMargin);

		const FilterOp expandOp =
			(rTok.op == FilterOp::Not) ? FilterOp::Not : FilterOp::Or;
		std::set<std::string> added;
		bool bAnyTag = false;
		for (size_t i = 0; i < hits.size(); ++i)
		{
			if (hits[i].sTagName.empty() || !added.insert(hits[i].sTagName).second)
			{
				continue;
			}
			PTag pTag = FindTagByName(hits[i].sTagName);
			if (NULL != pTag)
			{
				rFilter.AddTag(pTag, expandOp);
				bAnyTag = true;
			}
		}

		/* Always include an exact catalog match for the query text when present. */
		PTag pExact = FindTagByName(rTok.sIdent);
		if (NULL != pExact && added.insert(rTok.sIdent).second)
		{
			rFilter.AddTag(pExact, expandOp);
			bAnyTag = true;
		}

		if (!bAnyTag)
		{
			rFilter.AddFileName(rTok.sIdent, rTok.op);
		}
	}
}

PAttr FindAttrByName(const std::string& sName)
{
	const std::vector<PAttr>& rAttrs = TagManager::instance().attributes();
	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		if (NULL == rAttrs[i])
		{
			continue;
		}
		PTag pN = rAttrs[i]->getName();
		if (NULL != pN && pN->getName() == sName)
		{
			return rAttrs[i];
		}
	}
	return NULL;
}

PEntity FindEntityByName(const std::string& sName)
{
	/* Match against the entity's display name (its "name" attribute, falling
	   back to the first contained tag) so a `entity:foo` term resolves the
	   same name the UI shows. */
	const std::vector<PEntity>& rEnts = TagManager::instance().entities();
	for (size_t i = 0; i < rEnts.size(); ++i)
	{
		if (NULL == rEnts[i])
		{
			continue;
		}
		const PTag pDisp = rEnts[i]->GetDisplayName();
		if (NULL != pDisp && pDisp->getName() == sName)
		{
			return rEnts[i];
		}
	}
	return NULL;
}

bool FileHasTag(PFile pFile, PTag pTag)
{
	if (NULL == pFile || NULL == pTag)
	{
		return false;
	}
	const std::vector<PTag>& rT = pFile->getTags();
	for (size_t i = 0; i < rT.size(); ++i)
	{
		if (rT[i] == pTag)
		{
			return true;
		}
	}
	return false;
}

bool FileHasAttr(PFile pFile, PAttr pAttr)
{
	if (NULL == pFile || NULL == pAttr)
	{
		return false;
	}
	const std::vector<PAttr>& rA = pFile->getAttributes();
	for (size_t i = 0; i < rA.size(); ++i)
	{
		if (rA[i] == pAttr)
		{
			return true;
		}
	}
	return false;
}

bool FileHasEntity(PFile pFile, PEntity pEntity)
{
	if (NULL == pFile || NULL == pEntity)
	{
		return false;
	}
	const std::vector<PEntity>& rE = pFile->getEntities();
	for (size_t i = 0; i < rE.size(); ++i)
	{
		if (rE[i] == pEntity)
		{
			return true;
		}
	}
	return false;
}

} /* anonymous namespace */

namespace SearchEngine {

void SetTagSimilarityProvider(ITagSimilarityProvider* pProvider)
{
	g_pTagSimilarityProvider = pProvider;
}

ITagSimilarityProvider* GetTagSimilarityProvider()
{
	return g_pTagSimilarityProvider;
}

SearchFilter ParseQuery(const wxString& sRaw)
{
	SearchFilter f;
	const std::vector<std::string> rToks = Tokenize(sRaw);
	for (size_t i = 0; i < rToks.size(); ++i)
	{
		const ParsedTok p = ParseToken(rToks[i]);
		if (p.sIdent.empty())
		{
			continue;
		}

		if (p.bSimilar)
		{
			/* Similarity terms expand into related catalog tags (OR / NOT). */
			AddSimilarTagTerms(f, p);
			continue;
		}

		bool bResolved = false;

		if (p.ns == ParsedTok::Ns::Tag || p.ns == ParsedTok::Ns::Auto)
		{
			PTag pT = FindTagByName(p.sIdent);
			if (NULL != pT)
			{
				f.AddTag(pT, p.op);
				bResolved = true;
			}
		}
		if (!bResolved && (p.ns == ParsedTok::Ns::Attr || p.ns == ParsedTok::Ns::Auto))
		{
			PAttr pA = FindAttrByName(p.sIdent);
			if (NULL != pA)
			{
				f.AddAttribute(pA, p.op);
				bResolved = true;
			}
		}
		if (!bResolved && (p.ns == ParsedTok::Ns::Entity || p.ns == ParsedTok::Ns::Auto))
		{
			PEntity pE = FindEntityByName(p.sIdent);
			if (NULL != pE)
			{
				f.AddEntity(pE, p.op);
				bResolved = true;
			}
		}
		if (!bResolved)
		{
			/* Forced `file:` namespace, or auto fallback. */
			f.AddFileName(p.sIdent, p.op);
		}
	}
	return f;
}

bool MatchesFile(PFile pFile, const SearchFilter& rFilter)
{
	if (NULL == pFile)
	{
		return false;
	}
	if (rFilter.IsEmpty())
	{
		return true;
	}

	/* Tags: AND required, NOT excluded, OR (if any) at least one present. */
	{
		const std::vector<SearchFilter::TagTerm>& rT = rFilter.GetTagTerms();
		bool bAnyOr      = false;
		bool bOrSatisfied = false;
		for (size_t i = 0; i < rT.size(); ++i)
		{
			const bool bHas = FileHasTag(pFile, rT[i].pTag);
			if (rT[i].op == FilterOp::And && !bHas)  return false;
			if (rT[i].op == FilterOp::Not &&  bHas)  return false;
			if (rT[i].op == FilterOp::Or)
			{
				bAnyOr = true;
				if (bHas) bOrSatisfied = true;
			}
		}
		if (bAnyOr && !bOrSatisfied) return false;
	}

	{
		const std::vector<SearchFilter::AttrTerm>& rA = rFilter.GetAttrTerms();
		bool bAnyOr      = false;
		bool bOrSatisfied = false;
		for (size_t i = 0; i < rA.size(); ++i)
		{
			const bool bHas = FileHasAttr(pFile, rA[i].pAttr);
			if (rA[i].op == FilterOp::And && !bHas)  return false;
			if (rA[i].op == FilterOp::Not &&  bHas)  return false;
			if (rA[i].op == FilterOp::Or)
			{
				bAnyOr = true;
				if (bHas) bOrSatisfied = true;
			}
		}
		if (bAnyOr && !bOrSatisfied) return false;
	}

	{
		const std::vector<SearchFilter::EntityTerm>& rE = rFilter.GetEntityTerms();
		bool bAnyOr      = false;
		bool bOrSatisfied = false;
		for (size_t i = 0; i < rE.size(); ++i)
		{
			const bool bHas = FileHasEntity(pFile, rE[i].pEntity);
			if (rE[i].op == FilterOp::And && !bHas)  return false;
			if (rE[i].op == FilterOp::Not &&  bHas)  return false;
			if (rE[i].op == FilterOp::Or)
			{
				bAnyOr = true;
				if (bHas) bOrSatisfied = true;
			}
		}
		if (bAnyOr && !bOrSatisfied) return false;
	}

	{
		const std::vector<SearchFilter::FileTerm>& rN = rFilter.GetFileTerms();
		const std::string sName = pFile->GetFileName();
		bool bAnyOr      = false;
		bool bOrSatisfied = false;
		for (size_t i = 0; i < rN.size(); ++i)
		{
			const bool bHas = ContainsCI(sName, rN[i].sName);
			if (rN[i].op == FilterOp::And && !bHas)  return false;
			if (rN[i].op == FilterOp::Not &&  bHas)  return false;
			if (rN[i].op == FilterOp::Or)
			{
				bAnyOr = true;
				if (bHas) bOrSatisfied = true;
			}
		}
		if (bAnyOr && !bOrSatisfied) return false;
	}

	return true;
}

std::vector<Suggestion> Suggest(const wxString& sPrefix, size_t nMaxPerGroup)
{
	std::vector<Suggestion> out;
	const wxScopedCharBuffer utf8Needle = sPrefix.ToUTF8();
	std::string sNeedle = (NULL != utf8Needle.data())
		? std::string(utf8Needle.data(), utf8Needle.length())
		: std::string();

	/* If a leading operator is present (`-foo`, `~foo`), match against the
	   identifier after it so the dropdown still surfaces results. */
	if (!sNeedle.empty() && (sNeedle[0] == '-' || sNeedle[0] == '~'))
	{
		sNeedle = sNeedle.substr(1);
	}
	StripTagSimilarityPrefix(sNeedle);

	/* Strip namespace prefix so `tag:gi` matches tag names starting with "gi". */
	struct NsPrefix { const char* sz; SuggestionKind only; bool bRestrict; };
	const NsPrefix kPrefixes[] = {
		{ "tag:",    SuggestionKind::Tag,       true  },
		{ "attr:",   SuggestionKind::Attribute, true  },
		{ "entity:", SuggestionKind::Entity,    true  },
		{ "file:",   SuggestionKind::FileName,  true  }
	};
	bool bRestrict = false;
	SuggestionKind onlyKind = SuggestionKind::Tag;
	for (size_t i = 0; i < sizeof(kPrefixes) / sizeof(kPrefixes[0]); ++i)
	{
		const std::string sP = kPrefixes[i].sz;
		if (sNeedle.size() >= sP.size()
			&& 0 == std::strncmp(sNeedle.c_str(), sP.c_str(), sP.size()))
		{
			bRestrict = kPrefixes[i].bRestrict;
			onlyKind  = kPrefixes[i].only;
			sNeedle   = sNeedle.substr(sP.size());
			break;
		}
	}

	if (sNeedle.empty())
	{
		return out;
	}

	if (!bRestrict || onlyKind == SuggestionKind::Tag)
	{
		const std::vector<PTag>& rTags = TagManager::instance().tags();
		size_t nAdded = 0;
		for (size_t i = 0; i < rTags.size() && nAdded < nMaxPerGroup; ++i)
		{
			if (NULL == rTags[i]) continue;
			if (ContainsCI(rTags[i]->getName(), sNeedle))
			{
				Suggestion s;
				s.kind    = SuggestionKind::Tag;
				s.sLabel  = rTags[i]->getName();
				s.pTag    = rTags[i];
				s.pAttr   = NULL;
				s.pEntity = NULL;
				s.pFile   = NULL;
				out.push_back(s);
				++nAdded;
			}
		}
	}

	if (!bRestrict || onlyKind == SuggestionKind::Attribute)
	{
		const std::vector<PAttr>& rAttrs = TagManager::instance().attributes();
		size_t nAdded = 0;
		for (size_t i = 0; i < rAttrs.size() && nAdded < nMaxPerGroup; ++i)
		{
			if (NULL == rAttrs[i]) continue;
			PTag pN = rAttrs[i]->getName();
			if (NULL == pN) continue;
			if (ContainsCI(pN->getName(), sNeedle))
			{
				Suggestion s;
				s.kind   = SuggestionKind::Attribute;
				s.sLabel = pN->getName();
				s.pTag   = NULL;
				s.pAttr  = rAttrs[i];
				s.pEntity= NULL;
				s.pFile  = NULL;
				out.push_back(s);
				++nAdded;
			}
		}
	}

	if (!bRestrict || onlyKind == SuggestionKind::Entity)
	{
		const std::vector<PEntity>& rEnts = TagManager::instance().entities();
		size_t nAdded = 0;
		for (size_t i = 0; i < rEnts.size() && nAdded < nMaxPerGroup; ++i)
		{
			if (NULL == rEnts[i]) continue;
			const PTag pDisp = rEnts[i]->GetDisplayName();
			if (NULL == pDisp) continue;
			const std::string sDisp = pDisp->getName();
			if (sDisp.empty()) continue;
			if (ContainsCI(sDisp, sNeedle))
			{
				Suggestion s;
				s.kind   = SuggestionKind::Entity;
				s.sLabel = sDisp;
				s.pTag   = NULL;
				s.pAttr  = NULL;
				s.pEntity= rEnts[i];
				s.pFile  = NULL;
				out.push_back(s);
				++nAdded;
			}
		}
	}

	if (!bRestrict || onlyKind == SuggestionKind::FileName)
	{
		const std::vector<PFile>& rFiles = TagManager::instance().files();
		size_t nAdded = 0;
		for (size_t i = 0; i < rFiles.size() && nAdded < nMaxPerGroup; ++i)
		{
			if (NULL == rFiles[i]) continue;
			/* Match against the stem (internal comparison) but display the
			   basename (what the user actually sees in their file system).
			   The chip we eventually commit must use the stem so it parses
			   into a FileTerm that satisfies MatchesFile's stem-based
			   ContainsCI - hence the separate sToken. */
			const std::string sStem = rFiles[i]->GetFileName();
			if (ContainsCI(sStem, sNeedle))
			{
				Suggestion s;
				s.kind   = SuggestionKind::FileName;
				s.sLabel = rFiles[i]->GetBaseName();
				s.sToken = sStem;
				s.pTag   = NULL;
				s.pAttr  = NULL;
				s.pEntity= NULL;
				s.pFile  = rFiles[i];
				out.push_back(s);
				++nAdded;
			}
		}
	}

	return out;
}

// TODO: this feels very similar to Suggest, maybe we can merge them?
FindAllResult FindAll(const wxString& sRaw)
{
	FindAllResult out;

	const std::vector<std::string> rToks = Tokenize(sRaw);
	if (rToks.empty())
	{
		return out;
	}

	/* Strip operator / namespace decoration: find-all is namespace-agnostic
	   and treats every token as a positive substring needle. */
	std::vector<std::string> needles;
	needles.reserve(rToks.size());
	for (size_t i = 0; i < rToks.size(); ++i)
	{
		const ParsedTok p = ParseToken(rToks[i]);
		if (!p.sIdent.empty())
		{
			needles.push_back(p.sIdent);
		}
	}
	if (needles.empty())
	{
		return out;
	}

	auto MatchesAnyNeedle = [&](const std::string& sHay) -> bool {
		for (size_t i = 0; i < needles.size(); ++i)
		{
			if (ContainsCI(sHay, needles[i]))
			{
				return true;
			}
		}
		return false;
	};

	{
		const std::vector<PTag>& rTags = TagManager::instance().tags();
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			if (NULL == rTags[i]) continue;
			if (MatchesAnyNeedle(rTags[i]->getName()))
			{
				out.tags.push_back(rTags[i]);
			}
		}
	}

	{
		const std::vector<PAttr>& rAttrs = TagManager::instance().attributes();
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			if (NULL == rAttrs[i]) continue;
			PTag pN = rAttrs[i]->getName();
			if (NULL == pN) continue;
			if (MatchesAnyNeedle(pN->getName()))
			{
				out.attrs.push_back(rAttrs[i]);
			}
		}
	}

	{
		const std::vector<PEntity>& rEnts = TagManager::instance().entities();
		for (size_t i = 0; i < rEnts.size(); ++i)
		{
			if (NULL == rEnts[i]) continue;
			const PTag pDisp = rEnts[i]->GetDisplayName();
			if (NULL == pDisp) continue;
			const std::string sDisp = pDisp->getName();
			if (!sDisp.empty() && MatchesAnyNeedle(sDisp))
			{
				out.entities.push_back(rEnts[i]);
			}
		}
	}

	/* Files: include when the filename itself matches a needle, OR when
	   the file is associated with any tag/attr/entity we just matched.
	   The catalog file vector is unique, so a file appears at most once
	   in the output - no separate dedup pass required. */
	{
		const std::vector<PFile>& rFiles = TagManager::instance().files();
		for (size_t i = 0; i < rFiles.size(); ++i)
		{
			if (NULL == rFiles[i]) continue;

			FileMatchVia via = FileMatchVia::FileName;
			std::string  sViaName;
			bool         bMatch = false;

			if (MatchesAnyNeedle(rFiles[i]->GetFileName()))
			{
				bMatch = true;
				via    = FileMatchVia::FileName;
			}
			for (size_t j = 0; !bMatch && j < out.tags.size(); ++j)
			{
				if (FileHasTag(rFiles[i], out.tags[j]))
				{
					bMatch    = true;
					via       = FileMatchVia::Tag;
					sViaName  = out.tags[j]->getName();
				}
			}
			for (size_t j = 0; !bMatch && j < out.attrs.size(); ++j)
			{
				if (FileHasAttr(rFiles[i], out.attrs[j]))
				{
					PTag pName = out.attrs[j]->getName();
					bMatch   = true;
					via      = FileMatchVia::Attribute;
					sViaName = (NULL != pName) ? pName->getName() : std::string();
				}
			}
			for (size_t j = 0; !bMatch && j < out.entities.size(); ++j)
			{
				if (FileHasEntity(rFiles[i], out.entities[j]))
				{
					const PTag pDisp = out.entities[j]->GetDisplayName();
					bMatch   = true;
					via      = FileMatchVia::Entity;
					sViaName = (NULL != pDisp) ? pDisp->getName() : std::string();
				}
			}

			if (bMatch)
			{
				FileHit hit;
				hit.pFile     = rFiles[i];
				hit.via       = via;
				hit.sViaName  = sViaName;
				out.files.push_back(hit);
			}
		}
	}

	return out;
}

} /* namespace SearchEngine */
