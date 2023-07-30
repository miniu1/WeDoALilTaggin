#ifndef ATTRIBUTE_H
#define ATTRIBUTE_H

#include "Top.h"
#include "Tag.h"
#include "UniqueGenericEntity.h"
#ifdef PURE_C
#include "GeneralArray.h"


#define ATTR_MIN_BUF_SIZE 0

typedef struct Attribute {
	char*  name;    /* Could there be many names as well ?? */
	GArray values;
} Attr, *PAttr;

PAttr AttrCreateDefault (void);
PAttr AttrCreate        (size_t bufSize);
int   AttrSetName       (PAttr attr, char* name);
int   AttrAppendVal     (PAttr attr, void* val);
int   AttrPrintDetails  (PAttr attr);
void  AttrFree          (PAttr attr);

#elif defined(CPP)

#include <string>
#include <vector>
#include <iostream>


class Attribute : public UniqueGenericEntity {
private:
	PTag              name;
	std::vector<PTag> values;

public:
	                         Attribute();
	                         Attribute(
		                         PTag              name, 
		                         std::vector<PTag> values
	                         );
							 Attribute(const std::string name, const std::string value);
							 Attribute(const PTag pName, const PTag pValue);
	                         Attribute(const Attribute& attribute);
	virtual                  ~Attribute();

	int                      setName(const PTag name);
	PTag                     getName(void) const;
	int                      addVal(const PTag val);
	const std::vector<PTag>& getVals(void) const;
	int                      removeVal(const PTag valToRemove);
	std::ostream&            print(std::ostream& out) const;
};

typedef Attribute  Attr;
typedef Attribute* PAttr, PAttribute;
typedef Attribute& RAttr, RAttribute;

std::ostream& operator<<(std::ostream& out, RAttr tag);

bool operator==(const RAttr attribute, const RAttr other);
bool operator!=(const RAttr attribute, const RAttr other);

#endif
#endif