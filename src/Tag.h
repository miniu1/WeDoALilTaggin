#ifndef TAG_H
#define TAG_H

#include "Top.h"
#include "UniqueGenericEntity.h"

#ifdef PURE_C

typedef struct Tag {
	char* name;
} Tag, *PTag;


PTag TagCreate       (void);
int  TagSetName      (PTag tag, char* name);
int  TagPrintDetails (PTag tag);
int  TagFree         (PTag tag);

#elif defined(CPP)

#include <string>

class Tag : public UniqueGenericEntity {
private:
	std::string name;

public:
	              Tag();
				  Tag(ENTITY_ID_T id, std::string name = std::string{ "" });
				  Tag(ENTITY_ID_T id, const unsigned char* pszName);
				  Tag(const std::string name);
   				  Tag(const Tag& tag);
	virtual       ~Tag();

	int           setName(std::string name);
	std::string   getName(void) const;
	std::ostream& print(std::ostream& out) const;

	// Operators
	Tag& operator=(std::string val);
};

typedef Tag* PTag;
typedef Tag& RTag;

std::ostream& operator<<(std::ostream& out, RTag tag);
std::ostream& operator<<(std::ostream& out, PTag tag);
std::istream& operator>>(std::istream& in, RTag tag);

bool operator==(const RTag tag, const RTag other);
bool operator==(const RTag tag, const std::string str);
bool operator==(const RTag tag, const char* c_str);
bool operator!=(const RTag tag, const RTag other);

#endif
#endif