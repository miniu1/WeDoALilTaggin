#ifndef TOP_H
#define TOP_H

#define CPP
#undef  PURE_C

#ifdef PURE_C
#include <stdio.h>
#include <stdlib.h>
#elif defined(CPP)
#include <string>
#include <iostream>
#include <cstring>
#endif
#if defined(_WIN32) || defined(WIN32)
	#define PATH_DELIMITOR "\\"
	#define POPEN  _popen
	#define PCLOSE _pclose
#else
	#define PATH_DELIMITOR "/"
	#define POPEN  popen
	#define PCLOSE pclose
#endif

#define INVALID_ID (-1)

#define ARRAY_ELEMENT_COUNT(a) (sizeof(a) / sizeof(a[0]))
#define STRNCMP_MATCH_OK 0
#define REMOVE_NEWLINE_FROM_END_OF_STR(s) \
	if (s[strnlen(s, ARRAY_ELEMENT_COUNT(s)) - 1] == '\n') \
	{ \
		s[strnlen(s, ARRAY_ELEMENT_COUNT(s)) - 1] = '\0'; \
	}

enum RET_CODES {
	RET_INVALID_OBJ_STATE = -5,
	RET_INVLD_ARR_STATE   = -4,
	RET_ALLOC_FAIL        = -3,
	RET_BAD_PARAM         = -2,
	RET_FAIL              = -1,
	RET_OK                = 0
};

const std::string attributeNameFilepath { "Filepath" };

typedef unsigned long ENTITY_ID_T;

/* ENTITY_ID_T is unsigned, so "id > INVALID_ID" is always false; compare
   for equality against the converted sentinel instead. */
inline bool IsValidEntityId(ENTITY_ID_T unId)
{
	return static_cast<ENTITY_ID_T>(INVALID_ID) != unId;
}

typedef enum ENTITY_TYPES {
	ENTITY_TYPE_FILE,
	ENTITY_TYPE_ENTITY,
	ENTITY_TYPE_ATTRIBUTE,
	ENTITY_TYPE_TAG
} ENTITY_TYPE_T;

const std::string entityNames[] {
	"File",
	"Entity",
	"Attribute",
	"Tag"
};



#endif