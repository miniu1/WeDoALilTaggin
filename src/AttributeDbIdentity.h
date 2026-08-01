#ifndef ATTRIBUTE_DB_IDENTITY_H
#define ATTRIBUTE_DB_IDENTITY_H

#include "sqlite3.h"

#include <vector>

/* Shared attribute persistence identity helpers (name tag + value-tag set).
   Used by TagManager::DoesAttributeExistInDatabase / SaveAttributeToDatabase. */
namespace AttributeDbIdentity
{

/* True when both sorted (or unsorted — copies are sorted internally) id lists
   contain the same integers with the same multiplicity. */
bool SortedValueTagIdsEqual(
	const std::vector<int>& rLeft,
	const std::vector<int>& rRight);

/* Finds an `attributes` row whose name_tag_id matches and whose
   attribute_values set matches rValueTagIds (order-independent).
   On success writes *pnOutAttributeId and returns true.
   pDatabase must be open; pnOutAttributeId must be non-null. */
bool FindAttributeIdByNameAndValues(
	sqlite3*                pDatabase,
	int                     nNameTagId,
	const std::vector<int>& rValueTagIds,
	int*                    pnOutAttributeId);

} /* namespace AttributeDbIdentity */

#endif /* ATTRIBUTE_DB_IDENTITY_H */
