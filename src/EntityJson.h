#ifndef ENTITY_JSON_H
#define ENTITY_JSON_H

#include <string>

#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "File.h"

/* ========================================================================= */
/* =============================== EntityJson ============================== */
/* ========================================================================= */
/* Pretty-printed JSON serialization for the core data records. Centralized
   here so the details views (AttributeDetailsView, EntityDetailsView,
   FileDetailsView) share one consistent representation instead of each
   hand-rolling its own. The output is human-readable (two-space indent) and
   intended for read-only display, not round-trip persistence.

   Every overload tolerates a NULL pointer and returns the JSON literal
   "null" in that case. */
/* ========================================================================= */
namespace EntityJson
{
	/* nIndent is the number of indentation levels the value is nested at; the
	   returned text has no leading indentation on its first line so the caller
	   can place it after a key. */
	std::string ToJson(const Tag* pTag, int nIndent = 0);
	std::string ToJson(const Attribute* pAttr, int nIndent = 0);
	std::string ToJson(const Entity* pEntity, int nIndent = 0);
	std::string ToJson(const File* pFile, int nIndent = 0);
}

#endif // ENTITY_JSON_H
