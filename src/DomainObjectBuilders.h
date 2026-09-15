#ifndef DOMAIN_OBJECT_BUILDERS_H
#define DOMAIN_OBJECT_BUILDERS_H

#include "Attribute.h"
#include "Entity.h"
#include "EntityCreationForm.h"
#include "Tag.h"

#include <wx/string.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* ======================== DomainObjectBuilders =========================== */
/* ========================================================================= */
/* In-memory-only constructors for Tag / Attribute / Entity graphs. Do not
   touch TagManager or the database; callers persist via ITagsModel
   (AddTagToFile, AddAttributeToFile, AddEntityToFile, AddSubEntity, …). */
/* ========================================================================= */

PTag MakeTag(const std::string& sName);

PAttr MakeAttribute(PTag pName, const std::vector<PTag>& rValues);
PAttr MakeAttribute(const std::string& sName, const std::string& sValue);
PAttr MakeAttribute(const std::string& sName, const std::vector<std::string>& rValues);

/* Build a full entity tree (name attr, tags, attrs, nested sub-entities).
   Returns NULL on invalid input; caller owns the graph until a successful
   model persist hands ownership to TagManager. */
PEntity CreateEntity(
	const wxString&              sEntityName,
	const std::vector<wxString>& rTagLines,
	const std::vector<PAttr>&    rAttrs,
	const std::vector<EntityCreationSubEntityInput>& rSubEntities =
		std::vector<EntityCreationSubEntityInput>());

/* Free an in-memory entity graph that was never handed to TagManager. */
void DestroyEntityTree(PEntity pEntity);

#endif
