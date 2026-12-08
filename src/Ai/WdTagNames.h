#ifndef WD_TAG_NAMES_H
#define WD_TAG_NAMES_H

#include <string>

/* Shared WD label helpers (also unit-tested). */
namespace WdTagNames
{

/* Map WD / display labels to Taggin underscore form. */
inline std::string Normalize(const std::string& sName)
{
	size_t nBegin = 0;
	while (nBegin < sName.size()
		&& (' ' == sName[nBegin] || '\t' == sName[nBegin]
			|| '\r' == sName[nBegin] || '\n' == sName[nBegin]))
	{
		++nBegin;
	}
	size_t nEnd = sName.size();
	while (nEnd > nBegin
		&& (' ' == sName[nEnd - 1] || '\t' == sName[nEnd - 1]
			|| '\r' == sName[nEnd - 1] || '\n' == sName[nEnd - 1]))
	{
		--nEnd;
	}

	std::string sOut;
	sOut.reserve(nEnd - nBegin);
	for (size_t i = nBegin; i < nEnd; ++i)
	{
		const char c = sName[i];
		if (' ' == c || '\t' == c)
		{
			sOut += '_';
		}
		else if ('\r' != c && '\n' != c)
		{
			sOut += c;
		}
	}
	return sOut;
}

} /* namespace WdTagNames */

#endif
