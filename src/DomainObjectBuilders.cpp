#include "DomainObjectBuilders.h"

#include "Localization.h"

#include "logging/Logging.h"

PTag MakeTag(const std::string& sName)
{
	PTag pTag = NULL;
	if (!sName.empty())
	{
		pTag = new Tag(sName);
	}
	return pTag;
}

PAttr MakeAttribute(PTag pName, const std::vector<PTag>& rValues)
{
	PAttr pAttr = NULL;
	if (NULL != pName)
	{
		pAttr = new Attribute(pName, rValues);
	}
	return pAttr;
}

PAttr MakeAttribute(const std::string& sName, const std::string& sValue)
{
	PAttr pAttr = NULL;
	if (!sName.empty())
	{
		pAttr = new Attribute(sName, sValue);
	}
	return pAttr;
}

PAttr MakeAttribute(const std::string& sName, const std::vector<std::string>& rValues)
{
	PAttr pAttr = NULL;
	PTag const pName = MakeTag(sName);
	if (NULL == pName)
	{
	}
	else
	{
		std::vector<PTag> vals;
		for (size_t i = 0; i < rValues.size(); ++i)
		{
			PTag const pVal = MakeTag(rValues[i]);
			if (NULL != pVal)
			{
				vals.push_back(pVal);
			}
		}
		pAttr = MakeAttribute(pName, vals);
	}
	return pAttr;
}

void DestroyEntityTree(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return;
	}

	const std::vector<Entity*>& rSubs = pEntity->GetSubEntities();
	for (size_t i = 0; i < rSubs.size(); ++i)
	{
		DestroyEntityTree(rSubs[i]);
	}
	delete pEntity;
}

PEntity CreateEntity(
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	const std::vector<EntityCreationSubEntityInput>& rSubEntities)
{
	PEntity pNewEntity = NULL;

	wxString sName = sEntityName;
	sName.Trim(true);
	sName.Trim(false);

	if (sName.IsEmpty())
	{
		LOGWARN(
			"%s",
			Localization::instance().GetString(
				STRING_ID::STR_ENTITY_CREATION_EMPTY_NAME).ToStdString().c_str());
	}
	else
	{
		pNewEntity = new Entity();

		PAttr const pNameAttr = MakeAttribute("name", sName.ToStdString());
		if (NULL != pNameAttr)
		{
			pNewEntity->AddAttribute(pNameAttr);
		}

		const wxString sTagsPlaceholder = Localization::instance().GetString(
			STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER);
		for (size_t i = 0; i < rTagLines.size(); ++i)
		{
			// TODO: should this function have to concern itself with trimming?
			wxString sTag = rTagLines.at(i);
			sTag.Trim(true);
			sTag.Trim(false);
			if (sTag.IsEmpty() || sTag == sTagsPlaceholder)
			{
				continue;
			}

			PTag const pTag = MakeTag(sTag.ToStdString());
			if (NULL != pTag)
			{
				pNewEntity->AddTag(pTag);
			}
		}

		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			PAttr const pAttr = rAttrs.at(i);
			if (NULL != pAttr)
			{
				pNewEntity->AddAttribute(pAttr);
			}
		}

		bool bSubsOk = true;
		for (size_t i = 0; i < rSubEntities.size(); ++i)
		{
			const EntityCreationSubEntityInput& rSub = rSubEntities.at(i);
			PEntity pChild = CreateEntity(
				rSub.name,
				rSub.tags,
				rSub.attributes,
				rSub.subEntities);
			if (NULL == pChild)
			{
				bSubsOk = false;
				break;
			}
			pNewEntity->AddSubEntity(pChild);
		}

		if (!bSubsOk)
		{
			DestroyEntityTree(pNewEntity);
			pNewEntity = NULL;
		}
	}

	return pNewEntity;
}
