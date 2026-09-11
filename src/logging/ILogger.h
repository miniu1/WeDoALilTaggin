#ifndef I_LOGGER_H
#define I_LOGGER_H

#include <string>

/* ========================================================================= */
/* ================================ ILogger ============================== */
/* ========================================================================= */
/* Contract for runtime log sinks. Implementations receive already-formatted
   messages (class/function stamping is done by the LOG* macros). */
/* ========================================================================= */
class ILogger
{
public:
	virtual ~ILogger() {}

	virtual void Init() = 0;

	virtual void Debug(const std::string& sMess) = 0;
	virtual void Info(const std::string& sMess)  = 0;
	virtual void Warn(const std::string& sMess)  = 0;
	virtual void Error(const std::string& sMess) = 0;
};

#endif
