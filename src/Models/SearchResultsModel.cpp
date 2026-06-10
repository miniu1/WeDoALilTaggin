#include "SearchResultsModel.h"

#include "Attribute.h"
#include "Entity.h"
#include "SearchEngine.h"
#include "Tag.h"

void SearchResultsModel::Run()
{
	m_results.clear();

	if (m_sQuery.IsEmpty())
	{
		return;
	}

	const SearchEngine::FindAllResult all = SearchEngine::FindAll(m_sQuery);

	auto Push = [this](ResultKind kind, const std::string& sName,
		PTag pTag, PAttr pAttr, PEntity pEntity, PFile pFile)
	{
		if (sName.empty())
		{
			return;
		}

		Result r;
		r.kind    = kind;
		r.sLabel  = sName;
		r.pTag    = pTag;
		r.pAttr   = pAttr;
		r.pEntity = pEntity;
		r.pFile   = pFile;
		m_results.push_back(r);
	};

	for (size_t i = 0; i < all.tags.size(); ++i)
	{
		if (NULL == all.tags[i])
		{
			continue;
		}
		Push(ResultKind::Tag, all.tags[i]->getName(),
			all.tags[i], NULL, NULL, NULL);
	}

	for (size_t i = 0; i < all.attrs.size(); ++i)
	{
		if (NULL == all.attrs[i])
		{
			continue;
		}
		PTag pName = all.attrs[i]->getName();
		if (NULL == pName)
		{
			continue;
		}
		Push(ResultKind::Attribute, pName->getName(),
			NULL, all.attrs[i], NULL, NULL);
	}

	for (size_t i = 0; i < all.entities.size(); ++i)
	{
		const PTag pDisp = (NULL != all.entities[i])
			? all.entities[i]->GetDisplayName()
			: NULL;
		const std::string sDisp = (NULL != pDisp) ? pDisp->getName()
		                                          : std::string();
		Push(ResultKind::Entity, sDisp,
			NULL, NULL, all.entities[i], NULL);
	}

	for (size_t i = 0; i < all.files.size(); ++i)
	{
		if (NULL == all.files[i])
		{
			continue;
		}
		Push(ResultKind::File, all.files[i]->GetBaseName(),
			NULL, NULL, NULL, all.files[i]);
	}
}
