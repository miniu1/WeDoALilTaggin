#include "UniqueGenericEntity.h"

using namespace std;

UniqueGenericEntity::UniqueGenericEntity() : m_unId(INVALID_ID)
{

}

UniqueGenericEntity::UniqueGenericEntity(ENTITY_ID_T id) : m_unId(id)
{

}

UniqueGenericEntity::~UniqueGenericEntity()
{

}

ENTITY_ID_T UniqueGenericEntity::GetId() const 
{
	return m_unId;
}

void UniqueGenericEntity::SetId(ENTITY_ID_T unId)
{
	m_unId = unId;
}

ostream& UniqueGenericEntity::print(ostream& out) const {
	return out << "ID: [" << m_unId << "]";
}

ostream& operator<<(ostream& out, RGenEntity gen_entity)
{
	return gen_entity.print(out);
}

ostream& operator<<(ostream& out, PGenEntity gen_entity)
{
	return gen_entity->print(out);
}