#ifndef AI_TAG_SIMILARITY_CONSTANTS_H
#define AI_TAG_SIMILARITY_CONSTANTS_H

#include <cstddef>

/* Defaults for approx / similar: query expansion via CLIP text embeddings. */
const size_t kTagSimilarityDefaultTopK = 12;
const float  kTagSimilarityAbsoluteFloor = 0.50f;
const float  kTagSimilarityRelativeMargin = 0.08f;

/* UTF-8 encoding of U+2248 APPROXIMATELY EQUAL TO. */
const char kTagSimilaritySigilUtf8[] = "\xE2\x89\x88";
const size_t kTagSimilaritySigilUtf8Len = 3;

const char kTagSimilarityPrefix[] = "similar:";

#endif
