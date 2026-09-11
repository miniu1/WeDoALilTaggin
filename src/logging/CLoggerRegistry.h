#ifndef C_LOGGER_REGISTRY_H
#define C_LOGGER_REGISTRY_H

class ILogger;

/* ========================================================================= */
/* ============================ CLoggerRegistry ========================= */
/* ========================================================================= */
/* Holds the process-wide ILogger. SetLogger is called once at startup and
   is not thread-safe. */
/* ========================================================================= */
class CLoggerRegistry
{
public:
	static CLoggerRegistry& Instance();

	ILogger& GetLogger();
	void     SetLogger(ILogger& rLogger);

private:
	CLoggerRegistry();
	~CLoggerRegistry();

	CLoggerRegistry(const CLoggerRegistry&);
	CLoggerRegistry& operator=(const CLoggerRegistry&);

	ILogger* m_pLogger;
};

#endif
