#include "Tag.h"

#ifdef PURE_C
PTag TagCreate(void) {
	PTag tagRet = NULL;

	tagRet = calloc(1, sizeof(Tag));
	if (NULL != tagRet) {
		tagRet->name = NULL;
	}

	return tagRet;
}

int TagSetName(PTag tag, char* name) {
	int ret = RET_OK;

	if (NULL == tag) {
		ret = RET_FAIL;
	}
	else {
		tag->name = name;
	}

	return ret;
}

int TagPrintDetails(PTag tag) {
	int ret = RET_OK;

	if (NULL == tag) {
		ret = RET_FAIL;
	}
	else {
		printf("%s", tag->name);
	}

	return ret;
}

int TagFree(PTag tag) {
	int ret = RET_OK;

	if (NULL == tag) {
		ret = RET_FAIL;
	}
	else {
		if (NULL != tag->name) {
			free(tag->name);
		}

		free(tag);
	}

	return ret;
}

#elif defined(CPP)
#include <string>

using namespace std;

Tag::Tag() : GenEntity(0), name{ "" } {

}

Tag::Tag(ENTITY_ID_T id, string val) : GenEntity(id), name { val } {

}

Tag::Tag(const std::string val) {
	name = val;
}

Tag::Tag(const Tag& tag) : Tag { tag.id, tag.name } {

}

Tag::~Tag() {
	
}

int Tag::setName(string val) {
	int ret = RET_OK;

	// Copy parameter val to this class's name attribute
	name = val;

	return ret;
}

string Tag::getName(void) const {
	return name;
}

ostream& Tag::print(ostream& out) const {
	return out << name;
}

ostream& operator<<(ostream& out, RTag tag) 
{
	return tag.print(out);
}

ostream& operator<<(ostream& out, PTag tag) 
{
	return tag->print(out);
}

istream& operator>>(istream& in, RTag tag) 
{
	string value;

	if (in >> value) 
	{
		tag.setName(value);
	}

	return in;
}

RTag Tag::operator=(std::string val) 
{
	name = val;

	return (*this);
}

bool operator==(const RTag tag, const RTag other) 
{
	return tag.getName() == other.getName();
}

bool operator==(const RTag tag, const string str) 
{
	return tag.getName() == str;
}

bool operator==(const RTag tag, const char* c_str) 
{
	bool ret = false;

	ret = !strcmp(tag.getName().c_str(), c_str);

	return ret;
}

bool operator!=(const RTag tag, const RTag other) 
{
	return !(tag == other);
}

#endif