#ifndef CATALOG_SCHEMA_H
#define CATALOG_SCHEMA_H

#include "sqlite3.h"

/* Catalog (Tags.db) schema ensure + migrations.

   CREATE IF NOT EXISTS alone cannot reshape an existing `attributes` table.
   Older databases used a composite primary key (name_tag_id, value_tag_id)
   with no `id` column and no `attribute_values` table. Current code expects:

     attributes(id, name_tag_id)
     attribute_values(attribute_id, value_tag_id)

   EnsureCatalogSchema upgrades that legacy shape in-place (preserving rows
   and remapping entity_attributes / file_attributes) and creates any missing
   modern tables. */
namespace CatalogSchema
{

/* Returns true when the open database uses the pre-id attributes layout. */
bool IsLegacyAttributesSchema(sqlite3* pDatabase);

/* Ensures modern catalog tables exist and migrates legacy attributes when
   needed. pDatabase must already be open. Returns false on hard failure. */
bool EnsureCatalogSchema(sqlite3* pDatabase);

} /* namespace CatalogSchema */

#endif /* CATALOG_SCHEMA_H */
