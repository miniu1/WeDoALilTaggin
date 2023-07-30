#include "UniqueGenericEntity.h"

using namespace std;

UniqueGenericEntity::UniqueGenericEntity() : id(0)
{

}

UniqueGenericEntity::UniqueGenericEntity(ENTITY_ID_T id) : id(id)
{

}

UniqueGenericEntity::~UniqueGenericEntity()
{

}

ENTITY_ID_T UniqueGenericEntity::getId() const {
	return id;
}

ostream& UniqueGenericEntity::print(ostream& out) const {
	return out << "ID: [" << id << "]";
}

ostream& operator<<(ostream& out, RGenEntity gen_entity)
{
	return gen_entity.print(out);
}

ostream& operator<<(ostream& out, PGenEntity gen_entity)
{
	return gen_entity->print(out);
}