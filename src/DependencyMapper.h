#ifndef DEPENDENCY_MAPPER_H
#define DEPENDENCY_MAPPER_H

#include "File.h"
#include "Top.h"

#include <vector>

/* Stateless helpers that walk the reverse of the containment graph held in
   TagManager. Given a tag / attribute / entity, reports every catalog object
   that references it (directly or transitively) so callers can assess delete
   impact before removing an item. */
namespace DependencyMapper {

/* Describes how a dependent object references the target (or an ancestor in
   the transitive closure). */
enum class Relation {
	AttributeName,
	AttributeValue,
	EntityTag,
	EntityAttribute,
	EntitySubEntity,
	FileTag,
	FileAttribute,
	FileEntity
};

/* One object that references the target. Exactly one of the four pointers is
   set, selected by `kind`; all are non-owning (owned by TagManager). */
struct Dependency {
	ENTITY_TYPE_T kind;
	Relation      relation;
	bool          bDirect; /* true = references the original target directly;
	                          false = references it only through a chain. */
	PTag    pTag    = NULL;
	PAttr   pAttr   = NULL;
	PEntity pEntity = NULL;
	PFile   pFile   = NULL;
};

struct DependencyReport {
	std::vector<Dependency> dependents;

	bool   Empty() const;
	size_t CountOfType(ENTITY_TYPE_T kind) const;
};

DependencyReport MapTagDependents(PTag pTag);
DependencyReport MapAttributeDependents(PAttr pAttr);
DependencyReport MapEntityDependents(PEntity pEntity);
/* Files are top-level catalog objects; nothing in the model references a
   file, so this always returns an empty report. */
DependencyReport MapFileDependents(PFile pFile);
DependencyReport MapDependents(ENTITY_TYPE_T kind, PGenEntity pObj);

} /* namespace DependencyMapper */

#endif
