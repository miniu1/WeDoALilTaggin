#ifndef TEMPORAL_ANNOTATION_H
#define TEMPORAL_ANNOTATION_H

#include "Entity.h"
#include "File.h"
#include "Tag.h"

#include <cstdint>
#include <vector>

/* One closed interval on a media timeline (milliseconds from start).
   start_ms <= end_ms; both >= 0. Whole-file annotations use zero span rows. */
struct CTemporalSpan
{
	int64_t nId;      /* DB row id; TemporalAnnotation::kInvalidSpanId when new */
	int64_t nStartMs;
	int64_t nEndMs;
};

struct CFileTagSpan
{
	CTemporalSpan Span;
	PFile         pFile;
	PTag          pTag;
	int           nTagId; /* DB tag_id; used to resolve pTag after load */
};

struct CFileEntitySpan
{
	CTemporalSpan Span;
	PFile         pFile;
	PEntity       pEntity;
	int           nEntityId; /* DB entity_id; used to resolve pEntity after load */
};

namespace TemporalAnnotation
{

const int64_t kInvalidSpanId = -1;

inline bool IsValidRange(int64_t nStartMs, int64_t nEndMs)
{
	return (nStartMs >= 0) && (nEndMs >= nStartMs);
}

} /* TemporalAnnotation */

#endif
