#ifndef LOGGING_H
#define LOGGING_H

#include "CLoggerRegistry.h"
#include "ILogger.h"

#include <string>

#define LOG_BUF_SIZE 2048

std::string FormatPrintf(const char* pszFmt, ...);

#define GET_LOGGER CLoggerRegistry::Instance().GetLogger()
/* sFmt is a string literal. Extra args follow printf; %s needs const char* (.c_str()). */
#define LOG_PARAMS(sFmt, ...) FormatPrintf("%s: " sFmt, __FUNCTION__, ##__VA_ARGS__)
#define LOGDBG(sFmt, ...) GET_LOGGER.Debug(LOG_PARAMS(sFmt, ##__VA_ARGS__))
#define LOGWARN(sFmt, ...) GET_LOGGER.Warn(LOG_PARAMS(sFmt, ##__VA_ARGS__))
#define LOGINFO(sFmt, ...) GET_LOGGER.Info(LOG_PARAMS(sFmt, ##__VA_ARGS__))
#define LOGERR(sFmt, ...) GET_LOGGER.Error(LOG_PARAMS(sFmt, ##__VA_ARGS__))

#endif
