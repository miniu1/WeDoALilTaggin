#include "EntityJson.h"

#include <cstdio>
#include <sstream>

namespace
{

/* Two spaces per nesting level. */
std::string Indent(int nLevels)
{
	return std::string(static_cast<size_t>(nLevels) * 2u, ' ');
}

/* Escape a string for embedding inside a JSON double-quoted literal and wrap
   it in quotes. */
std::string Quote(const std::string& s)
{
	std::string out;
	out.reserve(s.size() + 2);
	out.push_back('"');
	for (std::string::const_iterator it = s.begin(); it != s.end(); ++it)
	{
		const char c = *it;
		switch (c)
		{
		case '"':  out += "\\\""; break;
		case '\\': out += "\\\\"; break;
		case '\b': out += "\\b";  break;
		case '\f': out += "\\f";  break;
		case '\n': out += "\\n";  break;
		case '\r': out += "\\r";  break;
		case '\t': out += "\\t";  break;
		default:
			if (static_cast<unsigned char>(c) < 0x20)
			{
				char buf[8];
				std::snprintf(buf, sizeof(buf), "\\u%04x",
					static_cast<unsigned int>(static_cast<unsigned char>(c)));
				out += buf;
			}
			else
			{
				out.push_back(c);
			}
			break;
		}
	}
	out.push_back('"');
	return out;
}

} /* anonymous namespace */

namespace EntityJson
{

std::string ToJson(const Tag* pTag, int /*nIndent*/)
{
	if (NULL == pTag)
	{
		return "null";
	}
	return Quote(pTag->getName());
}

std::string ToJson(const Attribute* pAttr, int nIndent)
{
	if (NULL == pAttr)
	{
		return "null";
	}

	const std::string pad         = Indent(nIndent);
	const std::string padIn       = Indent(nIndent + 1);
	const PTag        pName       = pAttr->getName();
	const std::vector<PTag>& vals = pAttr->getVals();

	std::ostringstream os;
	os << "{\n";
	os << padIn << "\"id\": " << pAttr->GetId() << ",\n";
	os << padIn << "\"name\": " << (NULL != pName ? Quote(pName->getName()) : "null") << ",\n";
	os << padIn << "\"values\": [";
	if (vals.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < vals.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(vals[i]);
			if (i + 1 < vals.size())
			{
				os << ",";
			}
			os << "\n";
		}
		os << padIn << "]";
	}
	os << "\n" << pad << "}";
	return os.str();
}

std::string ToJson(const Entity* pEntity, int nIndent)
{
	if (NULL == pEntity)
	{
		return "null";
	}

	const std::string pad   = Indent(nIndent);
	const std::string padIn = Indent(nIndent + 1);

	const std::vector<PTag>&    tags  = pEntity->getTags();
	const std::vector<PAttr>&   attrs = pEntity->getAttributes();
	const std::vector<Entity*>& subs  = pEntity->getSubEntities();

	std::ostringstream os;
	os << "{\n";
	os << padIn << "\"id\": " << pEntity->GetId() << ",\n";

	/* tags: flat array of names */
	os << padIn << "\"tags\": [";
	if (tags.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < tags.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(tags[i]);
			if (i + 1 < tags.size()) { os << ","; }
			os << "\n";
		}
		os << padIn << "]";
	}
	os << ",\n";

	/* attributes: array of attribute objects */
	os << padIn << "\"attributes\": [";
	if (attrs.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < attrs.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(attrs[i], nIndent + 2);
			if (i + 1 < attrs.size()) { os << ","; }
			os << "\n";
		}
		os << padIn << "]";
	}
	os << ",\n";

	/* subEntities: array of (possibly nested) entity objects */
	os << padIn << "\"subEntities\": [";
	if (subs.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < subs.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(subs[i], nIndent + 2);
			if (i + 1 < subs.size()) { os << ","; }
			os << "\n";
		}
		os << padIn << "]";
	}
	os << "\n" << pad << "}";
	return os.str();
}

std::string ToJson(const File* pFile, int nIndent)
{
	if (NULL == pFile)
	{
		return "null";
	}

	const std::string pad   = Indent(nIndent);
	const std::string padIn = Indent(nIndent + 1);

	const std::vector<PTag>&    tags  = pFile->getTags();
	const std::vector<PAttr>&   attrs = pFile->getAttributes();
	const std::vector<PEntity>& ents  = pFile->getEntities();

	std::ostringstream os;
	os << "{\n";
	os << padIn << "\"id\": "   << pFile->GetId() << ",\n";
	os << padIn << "\"name\": " << Quote(pFile->GetBaseName()) << ",\n";
	os << padIn << "\"path\": " << Quote(pFile->GetFilePath()) << ",\n";

	os << padIn << "\"tags\": [";
	if (tags.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < tags.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(tags[i]);
			if (i + 1 < tags.size()) { os << ","; }
			os << "\n";
		}
		os << padIn << "]";
	}
	os << ",\n";

	os << padIn << "\"attributes\": [";
	if (attrs.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < attrs.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(attrs[i], nIndent + 2);
			if (i + 1 < attrs.size()) { os << ","; }
			os << "\n";
		}
		os << padIn << "]";
	}
	os << ",\n";

	os << padIn << "\"entities\": [";
	if (ents.empty())
	{
		os << "]";
	}
	else
	{
		os << "\n";
		for (size_t i = 0; i < ents.size(); ++i)
		{
			os << Indent(nIndent + 2) << ToJson(ents[i], nIndent + 2);
			if (i + 1 < ents.size()) { os << ","; }
			os << "\n";
		}
		os << padIn << "]";
	}
	os << "\n" << pad << "}";
	return os.str();
}

} /* namespace EntityJson */
