#ifndef AI_THREAD_SAFETY_H
#define AI_THREAD_SAFETY_H

#include <mutex>

/* ========================================================================= */
/* Process-wide lock for backend managers shared by the UI thread and
   background workers (interrogation, AI model status, future async train).
   See docs/threading.md.
   ========================================================================= */
namespace AiThreadSafety
{

std::recursive_mutex& ManagersMutex();

/* RAII lock for ManagersMutex(). Recursive: nested manager calls are safe. */
class Lock
{
public:
	Lock();
	~Lock();

	Lock(const Lock&)            = delete;
	Lock& operator=(const Lock&) = delete;

private:
	std::lock_guard<std::recursive_mutex> m_lock;
};

} /* namespace AiThreadSafety */

#endif
