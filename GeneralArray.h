#ifndef GENERAL_ARRAY_H
#define GENERAL_ARRAY_H

#include "Top.h"

#define DEFAULT_ARR_SIZE       1
#define DEFAULT_ARR_INC        10
#define GEN_ARRAY_MIN_BUF_SIZE 0

#ifdef PURE_C
typedef struct GeneralArray {
	void** data;
	size_t dataSize; // Num data elements
	size_t bufSize;  // Max size of array
} GArray, *PGArray;

PGArray GArrayCreate        (int size);
int     GArrayInit          (PGArray arr, int size);
int     GArrayAppendElement (PGArray arr, void* element);
int     GArrayFree          (PGArray arr);
#endif

#endif /* GENERAL_ARRAY */

