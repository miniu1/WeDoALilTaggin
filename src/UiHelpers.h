#ifndef UI_HELPERS_H
#define UI_HELPERS_H

#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "File.h"

#include <string>
#include <vector>

/* ========================================================================= */
/* ============================== Ui helpers =============================== */
/* ========================================================================= */
/* Legacy tag/entity helpers still implemented in Ui.cpp. New UI code should
   use IModelProvider::Tags() (ITagsModel) instead of CreateTag/GetTag.
   Declared here so legacy translation units can call them without including
   the full Ui.cpp monolith. */

void RecordNewTag(PTag pTag);

/* Deprecated for UI — use ITagsModel::ResolveOrCreateTag via Models()->Tags(). */
PTag GetTag(const PTag pTag);
Tag* CreateTag(std::string sTag);

PAttr CreateAttribute(PAttr pAttr);
/* Look up an existing attribute/entity by name in the global catalog
   (TagManager). Return NULL when nothing matches. Definitions live in Ui.cpp. */
PAttr   GetAttribute(const std::string& rAttrName);
PEntity GetEntity(const std::string rEntityName);

#endif
