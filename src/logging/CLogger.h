#ifndef C_LOGGER_H
#define C_LOGGER_H

#include "ILogger.h"

#include <fstream>
#include <mutex>
#include <string>

enum etLogLevel
{
	eLogLevelDebug,
	eLogLevelInfo,
	eLogLevelWarning,
	eLogLevelError
};

/* ========================================================================= */
/* ================================ CLogger ============================== */
/* ========================================================================= */
/* File-backed ILogger singleton. Warn/Error also raise wx log popups until
   UI messaging (TAG-14) takes that over. */
/* ========================================================================= */
class CLogger : public ILogger
{
public:
	static CLogger& Instance();

	virtual void Init();

	virtual void Debug(const std::string& sMess);
	virtual void Info(const std::string& sMess);
	virtual void Warn(const std::string& sMess);
	virtual void Error(const std::string& sMess);

private:
	CLogger();
	virtual ~CLogger();

	CLogger(const CLogger&);
	CLogger& operator=(const CLogger&);

	void Log(etLogLevel eLogLevel, const std::string& sMess);

	std::recursive_mutex m_mutex;
	std::ofstream         m_File;
};

#endif
