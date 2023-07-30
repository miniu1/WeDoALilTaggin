#include "GeneralArray.h"

#ifdef PURE_C
PGArray GArrayCreate(int size) {
	PGArray arrRet = NULL;
	int     arrInitRet = RET_OK;

	arrRet = calloc(1, sizeof(GArray));
	if (NULL != arrRet) {
		arrInitRet = GArrayInit(arrRet, size);
	}

	return arrRet;
}

int GArrayInit(PGArray arr, int size) {
	int    ret = RET_OK;
	void** dataRet = NULL;

	if (NULL == arr) {
		ret = RET_BAD_PARAM;
	}
	else {
		if (size > GEN_ARRAY_MIN_BUF_SIZE) {
			dataRet = calloc(size, sizeof(void*));
			if (NULL == dataRet) {
				ret = RET_ALLOC_FAIL;
			}
			else {
				arr->data     = dataRet;
				arr->dataSize = 0;
				arr->bufSize  = size;
			}
		}
		else {
			arr->data     = NULL;
			arr->dataSize = 0;
			arr->bufSize  = 0;
		}
		
	}

	return ret;
}

int GArrayAppendElement(PGArray arr, void* element) {
	int    ret            = RET_OK;
	size_t currentBufSize = 0;
	void** reallocRet     = NULL;

	if (NULL == arr || NULL == element) {
		ret = RET_BAD_PARAM;
	}
	else {
		// Check for invalid state, this should never happen
		if (arr->dataSize > arr->bufSize) {
			ret = RET_INVLD_ARR_STATE;
		}
		else {
			/* Check if there's even a buffer */
			if (NULL == arr->data) {
				GArrayInit(arr, DEFAULT_ARR_SIZE);
			}

			// Check if the buffer needs to be increased
			if (arr->dataSize == arr->bufSize) {
				currentBufSize = arr->bufSize;

				reallocRet = realloc(arr->data, (currentBufSize + DEFAULT_ARR_INC));
				if (NULL == reallocRet) {
					ret = RET_ALLOC_FAIL;
				}
				else {
					arr->data = reallocRet;
					arr->bufSize = currentBufSize + DEFAULT_ARR_INC;
				}
			}

			if (RET_OK == ret) {
				arr->data[arr->dataSize] = element;
				arr->dataSize++;
			}
		}
	}

	return ret;
}

int GArrayFree(PGArray arr) {

}
#endif