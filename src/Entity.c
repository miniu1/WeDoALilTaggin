#include "Entity.h"

#ifdef PURE_C
PEntity EntityCreateDefault(void) {
	PEntity entityRet = NULL;

	entityRet = EntityCreate(GEN_ARRAY_MIN_BUF_SIZE);

	return entityRet;
}

// bufSizes applies to all internal buffers
PEntity EntityCreate(size_t bufSizes) {
	PEntity entityRet = NULL;

	entityRet = calloc(1, sizeof(Entity));
	if (NULL != entityRet) {
		entityRet->name = NULL;

		if (GArrayInit(&(entityRet->tags), bufSizes) < RET_OK) {
			EntityFree(entityRet);
			entityRet = NULL;
		}
		else if (GArrayInit(&(entityRet->attributes), bufSizes) < RET_OK) {
			EntityFree(entityRet);
			entityRet = NULL;
		}
		else if (GArrayInit(&(entityRet->subEntities), bufSizes) < RET_OK) {
			EntityFree(entityRet);
			entityRet = NULL;
		}
	}

	return entityRet;
}

int EntitySetName(PEntity entity, char* name) {
	int ret = RET_OK;

	if (NULL == entity) {
		ret = RET_FAIL;
	}
	else {
		entity->name = name;
	}

	return ret;
}

int EntityAppendTag(PEntity entity, PTag tag) {
	int ret = RET_OK;

	if (NULL == entity) {
		ret = RET_FAIL;
	}
	else {
		ret = GArrayAppendElement(&(entity->tags), tag);
	}

	return ret;
}

int EntityAppendAttribute(PEntity entity, PAttr attr) {
	int ret = RET_OK;

	if (NULL == entity) {
		ret = RET_FAIL;
	}
	else {
		ret = GArrayAppendElement(&(entity->attributes), attr);
	}

	return ret;
}

int EntityAppendSubEntity(PEntity entity, PEntity subEntity) {
	int ret = RET_OK;

	if (NULL == entity) {
		ret = RET_FAIL;
	}
	else {
		ret = GArrayAppendElement(&(entity->subEntities), subEntity);
	}

	return ret;
}

int EntityFree(PEntity entity) {
	int ret = RET_OK;

	if (NULL == entity) {
		ret = RET_FAIL;
	}
	else {
		if (NULL != entity->name) {
			free(entity->name);
		}
		GArrayFree(&(entity->tags));
		GArrayFree(&(entity->attributes));
		GArrayFree(&(entity->subEntities));
		free(entity);
	}

	return ret;
}

#elif defined(CPP)

using namespace std;

Entity::Entity() {

}

Entity::~Entity() {

}

int Entity::AddTag(PTag tag) {
	int ret { RET_OK };

	if (nullptr == tag) {
		ret = RET_BAD_PARAM;
	}
	else {
		tags.push_back(tag);
	}

	return ret;
}

const std::vector<PTag>& Entity::GetTags(void) const {
	return tags;
}

int Entity::RemoveTag(const PTag tagToRemove) {
	int ret = RET_OK;

	if (nullptr == tagToRemove)
	{
		ret = RET_BAD_PARAM;
	}
	else
	{
		for (auto it = tags.begin(); it != tags.end(); it++)
		{
			if (tagToRemove == *it)
			{
				tags.erase(it);
				break;
			}
		}
	}

	return ret;
}

const PAttr Entity::GetNameAttribute(void) const
{
	/* Look for the special "name" attribute ({ "name": <name> }) and return
	   its first value's text. Iterates getAttributes() directly (rather than
	   getAttribute(), which is non-const) so this accessor can stay const. */
	static const std::string sNameAttr{ "name" };

	const std::vector<PAttr>& rAttributes = GetAttributes();
	for (auto it = rAttributes.cbegin(); it != rAttributes.cend(); it++)
	{
		const PAttr pAttr = *it;
		if (NULL == pAttr || NULL == pAttr->getName())
		{
			continue;
		}
		if ((*(pAttr->getName())) == sNameAttr)
		{
			return pAttr;
		}
	}

	return NULL;
}

std::string Entity::GetName(void) const
{
	const PAttr pNameAttr = GetNameAttribute();
	if (NULL != pNameAttr)
	{
		const std::vector<PTag>& rVals = pNameAttr->getVals();
		if (!rVals.empty() && NULL != rVals.front())
		{
			return rVals.front()->getName();
		}
	}

	return std::string();
}

PTag Entity::GetDisplayName(void) const
{
	/* Prefer the first value of the special "name" attribute
	   ({ "name": <name> }); fall back to the first contained tag for entities
	   created before the name attribute existed. Returns NULL when neither is
	   available. Mirrors GetName's iteration but yields the PTag itself. */
	const PAttr pNameAttr = GetNameAttribute();
	if (NULL != pNameAttr)
	{
		const std::vector<PTag>& rVals = pNameAttr->getVals();
		if (!rVals.empty() && NULL != rVals.front())
		{
			return rVals.front();
		}
	}

	const std::vector<PTag>& rTags = GetTags();
	if (!rTags.empty() && NULL != rTags.front())
	{
		return rTags.front();
	}

	return NULL;
}

int Entity::AddAttribute(PAttr attribute) {
	int ret = RET_OK;

	if (NULL == attribute) {
		ret = RET_BAD_PARAM;
	}
	else {
		attributes.push_back(attribute);
	}

	return ret;
}

const vector<PAttr>& Entity::GetAttributes(void) const {
	return attributes;
}

PAttr Entity::GetAttribute(const std::string attrName)
{
	PAttr attrRet = NULL;

	const vector<PAttr>& fileAttributes = GetAttributes();
	for (auto it = fileAttributes.cbegin(); it != fileAttributes.cend(); it++)
	{
		if ((*(*it)->getName()) == attrName)
		{
			attrRet = (*it);
			break;
		}
	}

	return attrRet;
}

int Entity::RemoveAttribute(const PAttr attributeToRemove) {
	int ret = RET_OK;

	if (nullptr == attributeToRemove)
	{
		ret = RET_BAD_PARAM;
	}
	else
	{
		for (auto it = attributes.begin(); it != attributes.end(); it++)
		{
			if (attributeToRemove == *it)
			{
				attributes.erase(it);
				break;
			}
		}
	}

	return ret;
}

int Entity::AddSubEntity(Entity* subEntity) {
	int ret = RET_OK;

	subEntities.push_back(subEntity);

	return ret;
}

const vector<PEntity>& Entity::GetSubEntities(void) const {
	return subEntities;
}

int Entity::RemoveSubEntity(const Entity& subEntityToRemove) {
	int ret = RET_OK;

	return ret;
}

ostream& Entity::Print(ostream& out) const 
{
	out << "{\n";
	// Tags
	for (auto it = tags.cbegin(); it != tags.cend(); it++)
	{
		out << "  " << * it << "\n";
	}

	// Attributes
	for (auto it = attributes.cbegin(); it != attributes.cend(); it++)
	{
		out << "  " << *it << "\n";
	}

	// Sub-Entities
	for (auto it = subEntities.cbegin(); it != subEntities.cend(); it++)
	{
		out << "  " << *it << "\n";
	}

	out << "\n}";
	return out;
}

ostream& operator<<(ostream& out, REntity entity)
{
	return entity.Print(out);
}

ostream& operator<<(ostream& out, PEntity entity)
{
	return entity->Print(out);
}

bool operator==(const REntity entity, const REntity other)
{
	bool is_equal = true;

	if (entity.GetTags().size() != other.GetTags().size())
	{
		is_equal = false;
	}
	else if (entity.GetAttributes().size() != other.GetAttributes().size())
	{
		is_equal = false;
	}
	else if (entity.GetSubEntities().size() != other.GetSubEntities().size())
	{
		is_equal = false;
	}
	else
	{
		// Compare tags
		for (int i = 0; i < entity.GetTags().size(); i++)
		{
			if (entity.GetTags().at(i) != other.GetTags().at(i))
			{
				is_equal = false;
			}
		}

		// Compare attributes
		for (int i = 0; i < entity.GetAttributes().size(); i++)
		{
			if (entity.GetAttributes().at(i) != other.GetAttributes().at(i))
			{
				is_equal = false;
			}
		}

		// Compare sub entities
		for (int i = 0; i < entity.GetSubEntities().size(); i++)
		{
			if (entity.GetSubEntities().at(i) != other.GetSubEntities().at(i))
			{
				is_equal = false;
			}
		}
	}

	return is_equal;
}

bool operator!=(const REntity entity, const REntity other)
{
	return !(entity == other);
}


#endif