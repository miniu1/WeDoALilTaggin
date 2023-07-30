#ifndef ENTITY_H
#define ENTITY_H

#include "Top.h"
#ifdef PURE_C
	#include "GeneralArray.h"
#endif
#include "UniqueGenericEntity.h"
#include "Tag.h"
#include "Attribute.h"

#ifdef CPP
	#include <vector>
	#include <string>
#endif


#ifdef PURE_C

typedef struct Entity {
	char*  name;
	GArray tags;
	GArray attributes;
	GArray subEntities;
} Entity, *PEntity;

PEntity EntityCreateDefault   (void);
PEntity EntityCreate          (size_t bufSizes); // bufSizes applies to all internal buffers
int     EntitySetName         (PEntity entity, char* name);
int     EntityAppendTag       (PEntity entity, PTag tag);
int     EntityAppendAttribute (PEntity entity, PAttr attr);
int     EntityAppendSubEntity (PEntity entity, PEntity subEntity);
int     EntityPrintDetails    (PEntity entity);
int     EntityFree            (PEntity entity);

#elif defined(CPP)

class Entity : public UniqueGenericEntity {
private:
	std::vector<PTag>    tags;
	std::vector<PAttr>   attributes;
	std::vector<Entity*> subEntities;

public:
	                            Entity();
	virtual                     ~Entity();

	int                         addSubEntity(Entity* subEntity);
	const std::vector<Entity*>& getSubEntities(void) const;
	int                         removeSubEntity(const Entity& subEntityToRemove);

	int                         addAttribute(const PAttr attribute);
	const std::vector<PAttr>&   getAttributes(void) const;
	PAttr                       getAttribute(const std::string attrName);
	int                         removeAttribute(const PAttr attributeToRemove);

	int                         addTag(const PTag tag);
	const std::vector<PTag>&    getTags(void) const;
	int                         removeTag(const PTag tagToRemove);

	std::ostream&               print(std::ostream& out) const;
};

typedef Entity* PEntity;
typedef Entity& REntity;

std::ostream& operator<<(std::ostream& out, REntity entity);
std::ostream& operator<<(std::ostream& out, PEntity entity);

bool operator==(const REntity entity, const REntity other);
bool operator!=(const REntity entity, const REntity other);
#endif

#endif