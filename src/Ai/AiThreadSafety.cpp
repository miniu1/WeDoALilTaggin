#include "Ai/AiThreadSafety.h"

namespace AiThreadSafety
{

std::recursive_mutex& ManagersMutex()
{
	static std::recursive_mutex s_mutex;
	return s_mutex;
}

Lock::Lock()
	: m_lock(ManagersMutex())
{
}

Lock::~Lock()
{
}

} /* namespace AiThreadSafety */
