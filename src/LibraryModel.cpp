#include "LibraryModel.h"

#include "Attribute.h"
#include "Entity.h"
#include "Tag.h"
#include "TagManager.h"

#include <algorithm>
#include <cctype>

namespace {

/* ASCII-lowercase a copy of s for case-insensitive comparisons. */
std::string ToLower(const std::string& s)
{
	std::string out = s;
	std::transform(out.begin(), out.end(), out.begin(),
		[](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return out;
}

std::string AttributeDisplayName(PAttr pAttr)
{
	if (NULL == pAttr)
	{
		return std::string();
	}
	const PTag pName = pAttr->getName();
	return (NULL != pName) ? pName->getName() : std::string();
}

} /* anonymous namespace */

LibraryModel::LibraryModel()
	: m_kind(KindFilter::All),
	  m_sort(SortMode::Name),
	  m_bAscending(true),
	  m_nPageSize(100u),
	  m_nCurrentPage(0u)
{
}

void LibraryModel::Recompute()
{
	m_items.clear();

	const bool bWantTags =
		(m_kind == KindFilter::All) || (m_kind == KindFilter::Tags);
	const bool bWantAttrs =
		(m_kind == KindFilter::All) || (m_kind == KindFilter::Attributes);
	const bool bWantEntities =
		(m_kind == KindFilter::All) || (m_kind == KindFilter::Entities);
	const bool bWantFiles =
		(m_kind == KindFilter::All) || (m_kind == KindFilter::Files);

	const std::string sNeedle = ToLower(std::string(m_filterText.ToUTF8().data()));

	auto Accept = [&sNeedle](const std::string& sLabel) -> bool
	{
		if (sNeedle.empty())
		{
			return true;
		}
		return ToLower(sLabel).find(sNeedle) != std::string::npos;
	};

	TagManager& rMgr = TagManager::instance();

	if (bWantTags)
	{
		const std::vector<PTag>& rTags = rMgr.tags();
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			if (NULL == rTags[i])
			{
				continue;
			}
			const std::string sLabel = rTags[i]->getName();
			if (!Accept(sLabel))
			{
				continue;
			}
			Item it;
			it.kind   = ItemKind::Tag;
			it.sLabel = sLabel;
			it.pTag   = rTags[i];
			m_items.push_back(it);
		}
	}

	if (bWantAttrs)
	{
		const std::vector<PAttr>& rAttrs = rMgr.attributes();
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			if (NULL == rAttrs[i])
			{
				continue;
			}
			const std::string sLabel = AttributeDisplayName(rAttrs[i]);
			if (sLabel.empty() || !Accept(sLabel))
			{
				continue;
			}
			Item it;
			it.kind   = ItemKind::Attribute;
			it.sLabel = sLabel;
			it.pAttr  = rAttrs[i];
			m_items.push_back(it);
		}
	}

	if (bWantEntities)
	{
		const std::vector<PEntity>& rEntities = rMgr.entities();
		for (size_t i = 0; i < rEntities.size(); ++i)
		{
			if (NULL == rEntities[i])
			{
				continue;
			}
			/* Use the entity's shared display name, falling back to a
			   synthesized id-based label so an unnamed entity is still
			   selectable in the list. */
			const PTag pDisp = rEntities[i]->GetDisplayName();
			std::string sLabel = (NULL != pDisp) ? pDisp->getName()
			                                     : std::string();
			if (sLabel.empty())
			{
				sLabel = std::string("(entity #") +
					std::to_string(rEntities[i]->GetId()) + ")";
			}
			if (!Accept(sLabel))
			{
				continue;
			}
			Item it;
			it.kind    = ItemKind::Entity;
			it.sLabel  = sLabel;
			it.pEntity = rEntities[i];
			m_items.push_back(it);
		}
	}

	if (bWantFiles)
	{
		const std::vector<PFile>& rFiles = rMgr.files();
		for (size_t i = 0; i < rFiles.size(); ++i)
		{
			if (NULL == rFiles[i])
			{
				continue;
			}
			const std::string sLabel = rFiles[i]->GetBaseName();
			if (!Accept(sLabel))
			{
				continue;
			}
			Item it;
			it.kind   = ItemKind::File;
			it.sLabel = sLabel;
			it.pFile  = rFiles[i];
			m_items.push_back(it);
		}
	}

	/* Resolve an Item's underlying object id for the DateAdded sort. */
	auto ItemId = [](const Item& it) -> ENTITY_ID_T
	{
		switch (it.kind)
		{
		case ItemKind::Tag:       return (NULL != it.pTag)    ? it.pTag->GetId()    : 0;
		case ItemKind::Attribute: return (NULL != it.pAttr)   ? it.pAttr->GetId()   : 0;
		case ItemKind::Entity:    return (NULL != it.pEntity) ? it.pEntity->GetId() : 0;
		case ItemKind::File:      return (NULL != it.pFile)   ? it.pFile->GetId()   : 0;
		}
		return 0;
	};

	/* Ascending strict-weak-order compare. Tie-break on kind then id so items
	   with the same label (e.g. a Tag and an Attribute both named
	   "background_color") never compare equal in both directions. Descending
	   order reverses by swapping arguments - never negate the predicate
	   (!bLess), which breaks when bLess is false for ties. */
	auto CompareAscending = [&](const Item& a, const Item& b) -> bool
	{
		if (m_sort == SortMode::Name)
		{
			const std::string sLa = ToLower(a.sLabel);
			const std::string sLb = ToLower(b.sLabel);
			if (sLa != sLb)
			{
				return sLa < sLb;
			}
		}
		else
		{
			const ENTITY_ID_T nIdA = ItemId(a);
			const ENTITY_ID_T nIdB = ItemId(b);
			if (nIdA != nIdB)
			{
				return nIdA < nIdB;
			}
		}
		if (a.kind != b.kind)
		{
			return static_cast<int>(a.kind) < static_cast<int>(b.kind);
		}
		return ItemId(a) < ItemId(b);
	};

	std::stable_sort(m_items.begin(), m_items.end(),
		[&](const Item& a, const Item& b) -> bool
		{
			return m_bAscending ? CompareAscending(a, b)
			                    : CompareAscending(b, a);
		});

	ClampPage();
}

size_t LibraryModel::PageCount() const
{
	if (m_items.empty() || m_nPageSize == 0u)
	{
		return 1u;
	}
	return (m_items.size() + m_nPageSize - 1u) / m_nPageSize;
}

void LibraryModel::SetCurrentPage(size_t n)
{
	m_nCurrentPage = n;
	ClampPage();
}

void LibraryModel::NextPage()
{
	if (HasNextPage())
	{
		++m_nCurrentPage;
	}
}

void LibraryModel::PrevPage()
{
	if (HasPrevPage())
	{
		--m_nCurrentPage;
	}
}

std::vector<LibraryModel::Item> LibraryModel::ItemsOnPage() const
{
	std::vector<Item> out;
	if (m_items.empty())
	{
		return out;
	}

	const size_t nStart = m_nCurrentPage * m_nPageSize;
	if (nStart >= m_items.size())
	{
		return out;
	}
	const size_t nEnd = std::min(nStart + m_nPageSize, m_items.size());
	out.reserve(nEnd - nStart);
	for (size_t i = nStart; i < nEnd; ++i)
	{
		out.push_back(m_items[i]);
	}
	return out;
}

void LibraryModel::ClampPage()
{
	const size_t nPages = PageCount();
	if (m_nCurrentPage >= nPages)
	{
		m_nCurrentPage = (nPages > 0u) ? (nPages - 1u) : 0u;
	}
}
