#include "DependencyMapper.h"

#include "TagManager.h"

#include <deque>
#include <unordered_map>

namespace DependencyMapper {

namespace {

bool SameObject(const UniqueGenericEntity* pA, const UniqueGenericEntity* pB)
{
	if ((NULL == pA) || (NULL == pB))
	{
		return false;
	}
	if (pA == pB)
	{
		return true;
	}
	const ENTITY_ID_T idA = pA->GetId();
	const ENTITY_ID_T idB = pB->GetId();
	if (((ENTITY_ID_T)INVALID_ID != idA) &&
		((ENTITY_ID_T)INVALID_ID != idB) &&
		(idA == idB))
	{
		return true;
	}
	return false;
}

void* DependentKey(const Dependency& dep)
{
	switch (dep.kind)
	{
	case ENTITY_TYPE_TAG:
		return dep.pTag;
	case ENTITY_TYPE_ATTRIBUTE:
		return dep.pAttr;
	case ENTITY_TYPE_ENTITY:
		return dep.pEntity;
	case ENTITY_TYPE_FILE:
		return dep.pFile;
	default:
		return NULL;
	}
}

Dependency MakeTagDep(PTag pTag, Relation relation, bool bDirect)
{
	Dependency dep;
	dep.kind     = ENTITY_TYPE_TAG;
	dep.relation = relation;
	dep.bDirect  = bDirect;
	dep.pTag     = pTag;
	return dep;
}

Dependency MakeAttrDep(PAttr pAttr, Relation relation, bool bDirect)
{
	Dependency dep;
	dep.kind     = ENTITY_TYPE_ATTRIBUTE;
	dep.relation = relation;
	dep.bDirect  = bDirect;
	dep.pAttr    = pAttr;
	return dep;
}

Dependency MakeEntityDep(PEntity pEntity, Relation relation, bool bDirect)
{
	Dependency dep;
	dep.kind     = ENTITY_TYPE_ENTITY;
	dep.relation = relation;
	dep.bDirect  = bDirect;
	dep.pEntity  = pEntity;
	return dep;
}

Dependency MakeFileDep(PFile pFile, Relation relation, bool bDirect)
{
	Dependency dep;
	dep.kind     = ENTITY_TYPE_FILE;
	dep.relation = relation;
	dep.bDirect  = bDirect;
	dep.pFile    = pFile;
	return dep;
}

std::vector<Dependency> FindDirectTagDependents(PTag pTag)
{
	std::vector<Dependency> out;
	if (NULL == pTag)
	{
		return out;
	}

	const TagManager& tm = TagManager::instance();

	for (PAttr pAttr : tm.attributes())
	{
		if (NULL == pAttr)
		{
			continue;
		}
		if (SameObject(pAttr->getName(), pTag))
		{
			out.push_back(MakeAttrDep(pAttr, Relation::AttributeName, true));
		}
		for (PTag pVal : pAttr->getVals())
		{
			if (SameObject(pVal, pTag))
			{
				out.push_back(MakeAttrDep(pAttr, Relation::AttributeValue, true));
				break;
			}
		}
	}

	for (PEntity pEntity : tm.entities())
	{
		if (NULL == pEntity)
		{
			continue;
		}
		for (PTag pContained : pEntity->GetTags())
		{
			if (SameObject(pContained, pTag))
			{
				out.push_back(MakeEntityDep(pEntity, Relation::EntityTag, true));
				break;
			}
		}
	}

	for (PFile pFile : tm.files())
	{
		if (NULL == pFile)
		{
			continue;
		}
		for (PTag pContained : pFile->getTags())
		{
			if (SameObject(pContained, pTag))
			{
				out.push_back(MakeFileDep(pFile, Relation::FileTag, true));
				break;
			}
		}
	}

	return out;
}

std::vector<Dependency> FindDirectAttributeDependents(PAttr pAttr)
{
	std::vector<Dependency> out;
	if (NULL == pAttr)
	{
		return out;
	}

	const TagManager& tm = TagManager::instance();

	for (PEntity pEntity : tm.entities())
	{
		if (NULL == pEntity)
		{
			continue;
		}
		for (PAttr pContained : pEntity->GetAttributes())
		{
			if (SameObject(pContained, pAttr))
			{
				out.push_back(MakeEntityDep(pEntity, Relation::EntityAttribute, true));
				break;
			}
		}
	}

	for (PFile pFile : tm.files())
	{
		if (NULL == pFile)
		{
			continue;
		}
		for (PAttr pContained : pFile->getAttributes())
		{
			if (SameObject(pContained, pAttr))
			{
				out.push_back(MakeFileDep(pFile, Relation::FileAttribute, true));
				break;
			}
		}
	}

	return out;
}

std::vector<Dependency> FindDirectEntityDependents(PEntity pEntity)
{
	std::vector<Dependency> out;
	if (NULL == pEntity)
	{
		return out;
	}

	const TagManager& tm = TagManager::instance();

	for (PEntity pParent : tm.entities())
	{
		if (NULL == pParent)
		{
			continue;
		}
		for (PEntity pSub : pParent->GetSubEntities())
		{
			if (SameObject(pSub, pEntity))
			{
				out.push_back(MakeEntityDep(pParent, Relation::EntitySubEntity, true));
				break;
			}
		}
	}

	for (PFile pFile : tm.files())
	{
		if (NULL == pFile)
		{
			continue;
		}
		for (PEntity pContained : pFile->getEntities())
		{
			if (SameObject(pContained, pEntity))
			{
				out.push_back(MakeFileDep(pFile, Relation::FileEntity, true));
				break;
			}
		}
	}

	return out;
}

std::vector<Dependency> FindDirectDependents(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	switch (kind)
	{
	case ENTITY_TYPE_TAG:
		return FindDirectTagDependents(static_cast<PTag>(pObj));
	case ENTITY_TYPE_ATTRIBUTE:
		return FindDirectAttributeDependents(static_cast<PAttr>(pObj));
	case ENTITY_TYPE_ENTITY:
		return FindDirectEntityDependents(static_cast<PEntity>(pObj));
	default:
		return std::vector<Dependency>();
	}
}

bool ShouldExpand(const Dependency& dep)
{
	return (ENTITY_TYPE_ATTRIBUTE == dep.kind) ||
		(ENTITY_TYPE_ENTITY == dep.kind);
}

DependencyReport BuildTransitiveReport(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	DependencyReport report;
	if (NULL == pObj)
	{
		return report;
	}

	std::unordered_map<void*, size_t> visited;
	std::deque<Dependency>            worklist;

	auto TryAdd = [&](Dependency dep) -> bool
	{
		void* const pKey = DependentKey(dep);
		if (NULL == pKey)
		{
			return false;
		}

		const auto it = visited.find(pKey);
		if (it == visited.end())
		{
			visited[pKey] = report.dependents.size();
			report.dependents.push_back(dep);
			return true;
		}

		if (dep.bDirect && !report.dependents[it->second].bDirect)
		{
			report.dependents[it->second].bDirect = true;
		}
		return false;
	};

	for (Dependency dep : FindDirectDependents(kind, pObj))
	{
		if (TryAdd(dep) && ShouldExpand(dep))
		{
			worklist.push_back(dep);
		}
	}

	while (!worklist.empty())
	{
		const Dependency current = worklist.front();
		worklist.pop_front();

		PGenEntity pCurrent = NULL;
		switch (current.kind)
		{
		case ENTITY_TYPE_ATTRIBUTE:
			pCurrent = current.pAttr;
			break;
		case ENTITY_TYPE_ENTITY:
			pCurrent = current.pEntity;
			break;
		default:
			break;
		}

		const std::vector<Dependency> nextDeps =
			FindDirectDependents(current.kind, pCurrent);

		for (Dependency dep : nextDeps)
		{
			dep.bDirect = false;
			if (TryAdd(dep) && ShouldExpand(dep))
			{
				worklist.push_back(dep);
			}
		}
	}

	return report;
}

} /* anonymous namespace */

bool DependencyReport::Empty() const
{
	return dependents.empty();
}

size_t DependencyReport::CountOfType(ENTITY_TYPE_T kind) const
{
	size_t nCount = 0u;
	for (size_t i = 0; i < dependents.size(); ++i)
	{
		if (dependents[i].kind == kind)
		{
			++nCount;
		}
	}
	return nCount;
}

DependencyReport MapTagDependents(PTag pTag)
{
	return BuildTransitiveReport(ENTITY_TYPE_TAG, pTag);
}

DependencyReport MapAttributeDependents(PAttr pAttr)
{
	return BuildTransitiveReport(ENTITY_TYPE_ATTRIBUTE, pAttr);
}

DependencyReport MapEntityDependents(PEntity pEntity)
{
	return BuildTransitiveReport(ENTITY_TYPE_ENTITY, pEntity);
}

DependencyReport MapFileDependents(PFile /*pFile*/)
{
	return DependencyReport();
}

DependencyReport MapDependents(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	switch (kind)
	{
	case ENTITY_TYPE_TAG:
		return MapTagDependents(static_cast<PTag>(pObj));
	case ENTITY_TYPE_ATTRIBUTE:
		return MapAttributeDependents(static_cast<PAttr>(pObj));
	case ENTITY_TYPE_ENTITY:
		return MapEntityDependents(static_cast<PEntity>(pObj));
	case ENTITY_TYPE_FILE:
		return MapFileDependents(static_cast<PFile>(pObj));
	default:
		return DependencyReport();
	}
}

} /* namespace DependencyMapper */
