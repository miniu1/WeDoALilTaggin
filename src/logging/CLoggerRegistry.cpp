#include "CLoggerRegistry.h"

#include "ILogger.h"

#include <cstddef>

CLoggerRegistry& CLoggerRegistry::Instance()
{
	static CLoggerRegistry sRegistry;
	return sRegistry;
}

CLoggerRegistry::CLoggerRegistry()
	: m_pLogger(NULL)
{
}

CLoggerRegistry::~CLoggerRegistry()
{
}

ILogger& CLoggerRegistry::GetLogger()
{
	return *m_pLogger;
}

void CLoggerRegistry::SetLogger(ILogger& rLogger)
{
	m_pLogger = &rLogger;
}
