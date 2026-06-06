#ifndef UI_HELPERS_H
#define UI_HELPERS_H

#include "Tag.h"
#include "Attribute.h"
#include "File.h"

#include <wx/arrstr.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* ============================== Ui helpers =============================== */
/* ========================================================================= */
/* Legacy tag/entity helpers still implemented in Ui.cpp. Declared here so
   extracted panel translation units (e.g. FileTagsPanel.cpp) can call them
   without including the full Ui.cpp monolith. */

void RecordNewTag(PTag pTag);

PTag GetTag(const PTag pTag);
Tag* CreateTag(std::string sTag);

PAttr CreateAttribute(PAttr pAttr);

wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file);

#endif
