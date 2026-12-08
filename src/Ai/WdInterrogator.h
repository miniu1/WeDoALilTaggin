#ifndef WD_INTERROGATOR_H
#define WD_INTERROGATOR_H

#include "Ai/InterrogationTypes.h"
#include "Ai/WdSuggestionJson.h"
#include "File.h"

#include <string>
#include <vector>

/* WD-v3 ONNX sidecar (scripts/taggin_wd/interrogate.py). */
namespace Wd
{

std::string ResolveScriptsDirectory();
std::string ResolveModelDirectory();
std::string DefaultModelRepo();

std::vector<CTagSuggestion> InterrogateImage(PFile pFile);

/* Cached label list from selected_tags.csv (empty until first successful load). */
const std::vector<std::string>& VocabularyTags();
std::string VocabularyCacheKey();
void InvalidateVocabularyCache();
bool VocabularyContains(const std::string& sTag);

} /* namespace Wd */

#endif
