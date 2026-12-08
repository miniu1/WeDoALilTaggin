#include "TemporalTimeFormat.h"

#include <cctype>
#include <cstdio>
#include <string>

namespace TemporalTimeFormat
{

std::string FormatClock(int64_t nMs)
{
	if (nMs < 0)
	{
		nMs = 0;
	}
	const int64_t nTotalSec = nMs / kMsPerSecond;
	const int64_t nSec = nTotalSec % kSecondsPerMinute;
	const int64_t nTotalMin = nTotalSec / kSecondsPerMinute;
	const int64_t nMin = nTotalMin % kMinutesPerHour;
	const int64_t nHour = nTotalMin / kMinutesPerHour;

	char szBuf[32];
	if (nHour > 0)
	{
		std::snprintf(
			szBuf,
			sizeof(szBuf),
			"%lld:%02lld:%02lld",
			static_cast<long long>(nHour),
			static_cast<long long>(nMin),
			static_cast<long long>(nSec));
	}
	else
	{
		std::snprintf(
			szBuf,
			sizeof(szBuf),
			"%lld:%02lld",
			static_cast<long long>(nTotalMin),
			static_cast<long long>(nSec));
	}
	return std::string(szBuf);
}

std::string FormatRange(int64_t nStartMs, int64_t nEndMs)
{
	return FormatClock(nStartMs) + "\xE2\x80\x93" + FormatClock(nEndMs);
}

bool ParseClockOrMs(const std::string& sText, int64_t* pnOutMs)
{
	bool bOk = false;

	if (NULL == pnOutMs)
	{
	}
	else
	{
		*pnOutMs = 0;
		size_t nBegin = 0;
		size_t nEnd = sText.size();
		while ((nBegin < nEnd) && std::isspace(static_cast<unsigned char>(sText[nBegin])))
		{
			++nBegin;
		}
		while ((nEnd > nBegin) && std::isspace(static_cast<unsigned char>(sText[nEnd - 1])))
		{
			--nEnd;
		}
		if (nBegin >= nEnd)
		{
		}
		else
		{
			const std::string sTrim = sText.substr(nBegin, nEnd - nBegin);
			long long nHour = 0;
			long long nMin = 0;
			long long nSec = 0;
			long long nPlain = 0;

			if (3 == std::sscanf(sTrim.c_str(), "%lld:%lld:%lld", &nHour, &nMin, &nSec))
			{
				if ((nMin >= 0) && (nMin < kSecondsPerMinute)
					&& (nSec >= 0) && (nSec < kSecondsPerMinute)
					&& (nHour >= 0))
				{
					*pnOutMs =
						(((nHour * kMinutesPerHour) + nMin) * kSecondsPerMinute + nSec)
						* kMsPerSecond;
					bOk = true;
				}
			}
			else if (2 == std::sscanf(sTrim.c_str(), "%lld:%lld", &nMin, &nSec))
			{
				if ((nMin >= 0) && (nSec >= 0) && (nSec < kSecondsPerMinute))
				{
					*pnOutMs = (nMin * kSecondsPerMinute + nSec) * kMsPerSecond;
					bOk = true;
				}
			}
			else if (1 == std::sscanf(sTrim.c_str(), "%lld", &nPlain))
			{
				if (nPlain >= 0)
				{
					*pnOutMs = static_cast<int64_t>(nPlain);
					bOk = true;
				}
			}
		}
	}

	return bOk;
}

} /* namespace TemporalTimeFormat */
