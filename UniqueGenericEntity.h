#ifndef UNIQUE_GENERIC_ENTITY_H
#define UNIQUE_GENERIC_ENTITY_H

#include "Top.h"
#include <iostream>

class UniqueGenericEntity {
public:
	                      UniqueGenericEntity();
	                      UniqueGenericEntity(ENTITY_ID_T);
	virtual               ~UniqueGenericEntity();
						  
	ENTITY_ID_T           getId() const;
	virtual std::ostream& print(std::ostream& out) const;

protected:
	ENTITY_ID_T id;
};

typedef UniqueGenericEntity* PGenEntity;
typedef UniqueGenericEntity& RGenEntity;
typedef UniqueGenericEntity  GenEntity;

std::ostream& operator<<(std::ostream& out, RGenEntity gen_entity);
std::ostream& operator<<(std::ostream& out, PGenEntity gen_entity);


#endif