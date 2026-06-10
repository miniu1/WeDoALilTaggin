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

	int                         AddSubEntity(Entity* subEntity);
	const std::vector<Entity*>& GetSubEntities(void) const;
	int                         RemoveSubEntity(const Entity& subEntityToRemove);

	int                         AddAttribute(const PAttr attribute);
	const std::vector<PAttr>&   GetAttributes(void) const;
	PAttr                       GetAttribute(const std::string attrName);
	int                         RemoveAttribute(const PAttr attributeToRemove);

	int                         AddTag(const PTag tag);
	const std::vector<PTag>&    GetTags(void) const;
	int                         RemoveTag(const PTag tagToRemove);


	const PAttr                 GetNameAttribute(void) const;
	/* The entity's human-readable name, taken from a special attribute named
	   "name" (i.e. an attribute of the form { "name": <name> }): returns the
	   first value of that attribute, or an empty string when the entity has no
	   such attribute. Centralizes entity naming so search / display code does
	   not have to guess (it previously fell back to the first contained tag). */
	std::string                 GetName(void) const;

	/* The tag to show for this entity in lists / search results: the first
	   value of its "name" attribute (see GetName) when present, otherwise its
	   first contained tag (for entities created before the name attribute
	   existed), otherwise NULL. Returns a PTag (rather than its text) to stay
	   consistent with the other name accessors (e.g. Attribute::getName).
	   Centralizes the display-name fallback that was previously duplicated
	   across the search / library code. */
	PTag                        GetDisplayName(void) const;

	std::ostream&               Print(std::ostream& out) const;
};

typedef Entity* PEntity;
typedef Entity& REntity;

std::ostream& operator<<(std::ostream& out, REntity entity);
std::ostream& operator<<(std::ostream& out, PEntity entity);

bool operator==(const REntity entity, const REntity other);
bool operator!=(const REntity entity, const REntity other);
#endif

#endif