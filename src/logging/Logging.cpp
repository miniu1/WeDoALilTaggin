#include "Logging.h"

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <string>

std::string FormatPrintf(const char* pszFmt, ...)
{
	std::string sFormat;
	char        czBuffer[LOG_BUF_SIZE] = { '\0' };

	if (NULL == pszFmt)
	{
		sFormat = std::string();
	}
	else
	{
		va_list args;
		va_start(args, pszFmt);
		const int nLen = vsnprintf(czBuffer, sizeof(czBuffer), pszFmt, args);
		va_end(args);

		if (nLen < 0)
		{
			sFormat = std::string();
		}
		else if (nLen > (LOG_BUF_SIZE - 1))
		{
			sFormat = std::string(czBuffer, static_cast<size_t>(LOG_BUF_SIZE - 1));
		}
		else
		{
			sFormat = std::string(czBuffer, static_cast<size_t>(nLen));
		}
	}

	return sFormat;
}
