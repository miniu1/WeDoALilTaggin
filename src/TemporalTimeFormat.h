#ifndef TEMPORAL_TIME_FORMAT_H
#define TEMPORAL_TIME_FORMAT_H

#include <cstdint>
#include <string>

/* Clock labels for temporal spans (File Details timeline / chip badges). */
namespace TemporalTimeFormat
{

const int64_t kMsPerSecond = 1000;
const int64_t kSecondsPerMinute = 60;
const int64_t kMinutesPerHour = 60;

/* "m:ss" or "h:mm:ss" (no leading zero hours). Negative clamped to 0. */
std::string FormatClock(int64_t nMs);

/* "m:ss–m:ss" range (en dash). */
std::string FormatRange(int64_t nStartMs, int64_t nEndMs);

/* Parse "m:ss", "h:mm:ss", or plain integer milliseconds. */
bool ParseClockOrMs(const std::string& sText, int64_t* pnOutMs);

} /* namespace TemporalTimeFormat */

#endif
