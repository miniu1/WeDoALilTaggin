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

int Entity::addTag(PTag tag) {
	int ret { RET_OK };

	if (nullptr == tag) {
		ret = RET_BAD_PARAM;
	}
	else {
		tags.push_back(tag);
	}

	return ret;
}

const std::vector<PTag>& Entity::getTags(void) const {
	return tags;
}

int Entity::removeTag(const PTag tagToRemove) {
	int ret = RET_OK;

	return ret;
}

int Entity::addAttribute(PAttr attribute) {
	int ret = RET_OK;

	if (NULL == attribute) {
		ret = RET_BAD_PARAM;
	}
	else {
		attributes.push_back(attribute);
	}

	return ret;
}

const vector<PAttr>& Entity::getAttributes(void) const {
	return attributes;
}

PAttr Entity::getAttribute(const std::string attrName)
{
	PAttr attrRet = NULL;

	const vector<PAttr>& fileAttributes = getAttributes();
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

int Entity::removeAttribute(const PAttr attributeToRemove) {
	int ret = RET_OK;

	return ret;
}

int Entity::addSubEntity(Entity* subEntity) {
	int ret = RET_OK;

	subEntities.push_back(subEntity);

	return ret;
}

const vector<PEntity>& Entity::getSubEntities(void) const {
	return subEntities;
}

int Entity::removeSubEntity(const Entity& subEntityToRemove) {
	int ret = RET_OK;

	return ret;
}

ostream& Entity::print(ostream& out) const 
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
	return entity.print(out);
}

ostream& operator<<(ostream& out, PEntity entity)
{
	return entity->print(out);
}

bool operator==(const REntity entity, const REntity other)
{
	bool is_equal = true;

	if (entity.getTags().size() != other.getTags().size())
	{
		is_equal = false;
	}
	else if (entity.getAttributes().size() != other.getAttributes().size())
	{
		is_equal = false;
	}
	else if (entity.getSubEntities().size() != other.getSubEntities().size())
	{
		is_equal = false;
	}
	else
	{
		// Compare tags
		for (int i = 0; i < entity.getTags().size(); i++)
		{
			if (entity.getTags().at(i) != other.getTags().at(i))
			{
				is_equal = false;
			}
		}

		// Compare attributes
		for (int i = 0; i < entity.getAttributes().size(); i++)
		{
			if (entity.getAttributes().at(i) != other.getAttributes().at(i))
			{
				is_equal = false;
			}
		}

		// Compare sub entities
		for (int i = 0; i < entity.getSubEntities().size(); i++)
		{
			if (entity.getSubEntities().at(i) != other.getSubEntities().at(i))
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