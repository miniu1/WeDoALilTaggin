#ifndef MEDIA_DURATION_PROBE_H
#define MEDIA_DURATION_PROBE_H

#include <cstdint>
#include <string>

/* Lightweight duration probe (no decoder / player). On Windows uses the Shell
   property store (System.Media.Duration). Fail soft: returns false when the
   property is missing or the probe fails. */
namespace MediaDurationProbe
{

/* True when duration_ms was obtained (>= 0). */
bool ProbeDurationMs(const std::string& sPath, int64_t* pnOutMs);

} /* namespace MediaDurationProbe */

#endif
