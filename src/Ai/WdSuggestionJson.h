#ifndef WD_SUGGESTION_JSON_H
#define WD_SUGGESTION_JSON_H

#include "Ai/InterrogationTypes.h"

#include <string>
#include <vector>

namespace Wd
{

/* Parse interrogate.py stdout JSON into Primary CTagSuggestion rows. */
bool ParseSuggestionsJson(
	const std::string&            sJson,
	std::vector<CTagSuggestion>* pOut,
	std::string*                  psError);

} /* namespace Wd */

#endif
