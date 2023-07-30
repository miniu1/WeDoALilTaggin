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
#endif
#if defined(_WIN32) || defined(WIN32)
	#define PATH_DELIMITOR "\\"
#else
	#define PATH_DELIMITOR "/"
#endif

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