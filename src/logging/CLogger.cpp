#include "CLogger.h"

#include "Top.h"

#include <chrono>
#include <ctime>
#include <string>

#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>

#define LOG_LEVEL_NAME_DEBUG   "Debug"
#define LOG_LEVEL_NAME_INFO    "Info"
#define LOG_LEVEL_NAME_WARNING "Warning"
#define LOG_LEVEL_NAME_ERROR   "Error"
#define LOG_FILE_SUFFIX         "_taggin.log"
#define LOG_MS_PER_SECOND      1000
#define LOG_TIMESTAMP_BUF_SIZE 32
#define LOG_FILENAME_BUF_SIZE   64
#define LOG_TM_YEAR_BASE      1900
#define LOG_TM_MONTH_BASE        1

namespace {

const char* LogLevelName(etLogLevel eLogLevel)
{
	const char* pszName = LOG_LEVEL_NAME_DEBUG;

	if (eLogLevelInfo == eLogLevel)
	{
		pszName = LOG_LEVEL_NAME_INFO;
	}
	else if (eLogLevelWarning == eLogLevel)
	{
		pszName = LOG_LEVEL_NAME_WARNING;
	}
	else if (eLogLevelError == eLogLevel)
	{
		pszName = LOG_LEVEL_NAME_ERROR;
	}

	return pszName;
}

bool LocalTimeFromNow(std::tm* pTm, int* pnMilliseconds)
{
	bool bOk = false;
	if ((NULL != pTm) && (NULL != pnMilliseconds))
	{
		const std::chrono::system_clock::time_point Now =
			std::chrono::system_clock::now();
		const std::time_t nTime = std::chrono::system_clock::to_time_t(Now);
		const int nMs = static_cast<int>(
			std::chrono::duration_cast<std::chrono::milliseconds>(
				Now.time_since_epoch())
				.count()
			% LOG_MS_PER_SECOND);

		if (0 == localtime_s(pTm, &nTime))
		{
			*pnMilliseconds = nMs;
			bOk             = true;
		}
	}
	return bOk;
}

std::string FormatLogTimestamp()
{
	std::string sStamp;
	std::tm     Tm     = {};
	int         nMs    = 0;
	char        czBuf[LOG_TIMESTAMP_BUF_SIZE];

	if (LocalTimeFromNow(&Tm, &nMs))
	{
		const int nWritten = snprintf(
			czBuf,
			sizeof(czBuf),
			"%02d/%02d/%04d-%02d:%02d:%02d.%03d",
			Tm.tm_mon + LOG_TM_MONTH_BASE,
			Tm.tm_mday,
			Tm.tm_year + LOG_TM_YEAR_BASE,
			Tm.tm_hour,
			Tm.tm_min,
			Tm.tm_sec,
			nMs);
		if (nWritten > 0)
		{
			sStamp = czBuf;
		}
	}

	return sStamp;
}

std::string FormatLogFileName()
{
	std::string sName;
	std::tm     Tm  = {};
	int         nMs = 0;
	char        czBuf[LOG_FILENAME_BUF_SIZE];

	if (LocalTimeFromNow(&Tm, &nMs))
	{
		const int nWritten = snprintf(
			czBuf,
			sizeof(czBuf),
			"%04d-%02d-%02d_%02d-%02d-%02d-%03d%s",
			Tm.tm_year + LOG_TM_YEAR_BASE,
			Tm.tm_mon + LOG_TM_MONTH_BASE,
			Tm.tm_mday,
			Tm.tm_hour,
			Tm.tm_min,
			Tm.tm_sec,
			nMs,
			LOG_FILE_SUFFIX);
		if (nWritten > 0)
		{
			sName = czBuf;
		}
	}

	return sName;
}

std::string BuildLogFilePath()
{
	std::string sPath = FormatLogFileName();
	const wxFileName fnExe(wxStandardPaths::Get().GetExecutablePath());
	const std::string sDir = fnExe.GetPath().ToStdString();

	if (!sDir.empty() && !sPath.empty())
	{
		std::string sFull = sDir;
		const char cLast  = sFull[sFull.size() - 1];
		if ((cLast != '\\') && (cLast != '/'))
		{
			sFull += PATH_DELIMITOR;
		}
		sFull += sPath;
		sPath = sFull;
	}

	return sPath;
}

} /* anonymous namespace */

CLogger& CLogger::Instance()
{
	static CLogger sLogger;
	return sLogger;
}

CLogger::CLogger()
{
}

CLogger::~CLogger()
{
	std::lock_guard<std::recursive_mutex> lock(m_mutex);
	if (m_File.is_open())
	{
		m_File.close();
	}
}

void CLogger::Init()
{
	std::lock_guard<std::recursive_mutex> lock(m_mutex);

	if (m_File.is_open())
	{
		m_File.close();
	}

	const std::string sPath = BuildLogFilePath();
	if (!sPath.empty())
	{
		m_File.open(sPath.c_str(), std::ios::out | std::ios::trunc);
	}
}

void CLogger::Debug(const std::string& sMess)
{
	std::lock_guard<std::recursive_mutex> lock(m_mutex);
	Log(eLogLevelDebug, sMess);
}

void CLogger::Info(const std::string& sMess)
{
	std::lock_guard<std::recursive_mutex> lock(m_mutex);
	Log(eLogLevelInfo, sMess);
}

void CLogger::Warn(const std::string& sMess)
{
	std::lock_guard<std::recursive_mutex> lock(m_mutex);
	Log(eLogLevelWarning, sMess);
}

void CLogger::Error(const std::string& sMess)
{
	std::lock_guard<std::recursive_mutex> lock(m_mutex);
	Log(eLogLevelError, sMess);
}

void CLogger::Log(etLogLevel eLogLevel, const std::string& sMess)
{
	const std::string sStamp = FormatLogTimestamp();
	const std::string sLine  =
		sStamp + " [" + LogLevelName(eLogLevel) + "]: " + sMess;

	if (m_File.is_open())
	{
		m_File << sLine << '\n';
		m_File.flush();
	}

	if (eLogLevelWarning == eLogLevel)
	{
		wxLogWarning("%s", sMess.c_str());
	}
	else if (eLogLevelError == eLogLevel)
	{
		wxLogError("%s", sMess.c_str());
	}
}
