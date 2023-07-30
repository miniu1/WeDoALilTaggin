#include "Attribute.h"


#ifdef PURE_C
PAttr AttrCreateDefault(void) {
	PAttr attrRet = NULL;

	attrRet = AttrCreate(ATTR_MIN_BUF_SIZE);

	return attrRet;
}

/* 
 * Create an Attribute object with an internal buffer size of bufSize 
 */
PAttr AttrCreate(size_t bufSize) {
	PAttr attrRet = NULL;

	attrRet = calloc(1, sizeof(Attr));
	if (NULL != attrRet) {
		attrRet->name = NULL;
		if (GArrayInit(&(attrRet->values), bufSize) < RET_OK) {
			AttrFree(attrRet);
			attrRet = NULL;
		}
	}

	return attrRet;
}

int AttrSetName(PAttr attr, char* name) {
	int ret = RET_OK;

	if (NULL == attr) {
		ret = RET_FAIL;
	}
	else {
		attr->name = name;
	}

	return ret;
}

int AttrAppendVal(PAttr attr, void* val) {
	int ret = RET_OK;

	if (NULL == attr) {
		ret = RET_FAIL;
	}
	else {
		ret = GArrayAppendElement(&(attr->values), val);
	}

	return ret;
}

void AttrFree(PAttr attr) {
	int ret = RET_OK;

	if (NULL == attr) {
		ret = RET_FAIL;
	}
	else {
		if (NULL != attr->name) {
			free(attr->name);
		}

		GArrayFree(&(attr->values));
		free(attr);
	}

}

#elif defined(CPP)

using namespace std;

Attribute::Attribute() : name(NULL) 
{

}

Attribute::Attribute(
	PTag              name, 
	std::vector<PTag> values
) : name { name }, values { values } {

}

Attribute::Attribute(const string name, const string value)
	: Attribute(new Tag(name), new Tag(value))
{

}

Attribute::Attribute(const PTag pName, const PTag pValue)
{
	name = pName;
	values.push_back(pValue);
}

Attribute::Attribute(const Attribute& attribute) 
{
	name = attribute.getName();
	values = attribute.getVals();
}

Attribute::~Attribute() 
{ 
}

int Attribute::setName(PTag name) 
{
	int ret = RET_OK;

	if (nullptr == name) 
	{
		ret = RET_BAD_PARAM;
	}
	else 
	{
		this->name = name;
	}

	return ret;
}

PTag Attribute::getName(void) const 
{
	return name;
}

int Attribute::addVal(const PTag val) 
{
	int ret = RET_OK;

	if (nullptr == val) 
	{
		ret = RET_BAD_PARAM;
	}
	else 
	{
		values.push_back(val);
	}

	return ret;
}

const std::vector<PTag>& Attribute::getVals(void) const 
{
	return values;
}

int Attribute::removeVal(const PTag valToRemove) 
{
	int ret = RET_OK;

	if (NULL == valToRemove) 
	{
		ret = RET_BAD_PARAM;
	}
	else 
	{
		for (auto it = values.begin(); it != values.end(); it++) 
		{
			if (valToRemove == *it) 
			{
				values.erase(it); // "it" is now invalidated, time to break
				break;
			}
		}
	}

	return ret;
}

std::ostream& Attribute::print(std::ostream& out) const 
{
	out << "{\n  " << name << " : ";
	if (values.size() > 1) 
	{
		out << "\n    [\n";
		for (auto it = values.cbegin(); it != values.cend(); ++it) 
		{
			out << "      " << *(*it) << ",\n";
		}
		out << "    ]\n";
	}
	else if (values.size() == 1) 
	{
		out << values.front() << " ";
	}
	
	out << "\n}\n";

	return out;
}

ostream& operator<<(ostream& out, RAttr attribute) 
{
	return attribute.print(out);
}

ostream& operator<<(ostream& out, PAttr attribute) 
{
	return attribute->print(out);
}

bool operator==(RAttr attribute, RAttr other) 
{
	bool is_equal = true;

	if (attribute.getName() != other.getName())
	{
		is_equal = false;
	} 
	else if (attribute.getVals().size() != other.getVals().size())
	{
		is_equal = false;
	}
	else
	{
		for (int i = 0; i < attribute.getVals().size(); i++)
		{
			if (attribute.getVals().at(i) != other.getVals().at(i))
			{
				is_equal = false;
			}
		}
	}

	return is_equal;
}

bool operator!=(RAttr attribute, RAttr other) 
{
	return !(attribute == other);
}

#endif