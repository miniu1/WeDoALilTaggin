#ifndef FILE_INTERROGATION_HELPER_H
#define FILE_INTERROGATION_HELPER_H

#include "DeepDanbooru.h"
#include "File.h"

#include <functional>

class IModelProvider;
class wxWindow;

/* Shared interrogation flow used by the catalog tag panel, file details view,
   and context menus. fnRefresh is invoked after tags are applied so the caller
   can repopulate its view. */
using FileInterrogationRefreshCb = std::function<void()>;

void InterrogateFileAsync(
	wxWindow*                  pParent,
	IModelProvider*            pModels,
	PFile                      pFile,
	FileInterrogationRefreshCb fnRefresh);

#endif
