#ifndef ATTRIBUTE_QUICK_INPUT_H
#define ATTRIBUTE_QUICK_INPUT_H

#include <string>
#include <vector>

/* Parsed compact attribute input, e.g. "hair_color: blue" or
   "eyes: green, blue". Name-only input leaves values empty. */
struct AttributeQuickInput
{
	std::string              sName;
	std::vector<std::string> values;
};

/* ========================================================================= */
/* ====================== AttributeQuickInputParse ========================= */
/* ========================================================================= */
/* wx-free parser for compact "name: value" attribute quick input. Shared by
   the file-attributes panel, AttributeCreationForm, and EntityCreationForm. */
/* ========================================================================= */
namespace AttributeQuickInputParse
{

static const char kNameValueSeparator = ':';
static const char kValueListSeparator = ',';

std::string Trim(const std::string& sIn);

/* Split on the first colon; trim whitespace around the name and each value.
   Values after the colon are split on commas. Returns false when the trimmed
   name is empty. Whitespace-only text after the colon is not a value. */
bool Parse(const std::string& sInput, AttributeQuickInput& rOut);

/* True when the parse has a name and at least one non-empty value. Immediate
   create is only for this case (e.g. "hair_color: blue"). */
bool IsComplete(const AttributeQuickInput& rInput);

/* True when a name is present but every value is missing, so the caller should
   open AttributeCreationForm for value entry. Includes:
   - "hair_color" (no colon)
   - "hair_color:" / "hair_color:   " (colon with only whitespace after it) */
bool HasNameWithoutValues(const AttributeQuickInput& rInput);

/* Exact name + ordered-values match (no display-string formatting). */
bool Matches(
	const AttributeQuickInput&       rInput,
	const std::string&               sName,
	const std::vector<std::string>&  rValues);

} /* namespace AttributeQuickInputParse */

#endif
