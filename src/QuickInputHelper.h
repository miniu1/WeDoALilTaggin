#ifndef QUICK_INPUT_HELPER_H
#define QUICK_INPUT_HELPER_H

#include "Attribute.h"
#include "AttributeQuickInput.h"

#include <string>
#include <vector>

class IModelProvider;

/* ========================================================================= */
/* =========================== QuickInputHelper ============================ */
/* ========================================================================= */
/* Shared helpers for matching a parsed attribute quick-input against catalog
   Attribute objects. Used by FileAttributesPanelController and
   EntityCreationForm so name+value lookup is not duplicated. */
/* ========================================================================= */
namespace QuickInputHelper
{

std::vector<std::string> AttrValueNames(PAttr pAttr);

bool AttrMatchesQuickInput(PAttr pAttr, const AttributeQuickInput& rInput);

/* Canonical "name : value, value" display string (empty if pAttr is null). */
std::string FormatAttrDisplay(PAttr pAttr);

/* Catalog lookup from raw quick-input text. Tries the display string first
   (autocomplete / list-box form), then a complete name+values parse.
   Incomplete input that is not an exact display match returns NULL. */
PAttr ResolveAttributeByQuickInput(
	IModelProvider*    pModels,
	const std::string& sInput);

/* Catalog lookup from an already-parsed complete input, or NULL. */
PAttr ResolveAttributeByQuickInput(
	IModelProvider*            pModels,
	const AttributeQuickInput& rInput);

} /* namespace QuickInputHelper */

#endif
