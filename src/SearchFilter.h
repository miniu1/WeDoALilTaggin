#ifndef SEARCH_FILTER_H
#define SEARCH_FILTER_H

#include "File.h" /* PTag, PAttr, PEntity, PFile */

#include <string>
#include <vector>

/* How a single term contributes to the filter: */
enum class FilterOp {
	And, /* required: every matching file must contain this term */
	Or,  /* optional alternative: at least one OR term per type must match (when any are present) */
	Not  /* excluded: any file containing this term is rejected */
};

/* Returns the leading sigil that the parser uses for `op` (so a UI
   reconstructing the typed-out token can mirror what the user wrote):
     And -> ""     (no prefix)
     Or  -> "~"
     Not -> "-"
   The returned pointer is to a string literal and stays valid forever. */
inline const char* FilterOpPrefix(FilterOp op)
{
	switch (op)
	{
	case FilterOp::Not: return "-";
	case FilterOp::Or:  return "~";
	case FilterOp::And: /* fallthrough */
	default:            return "";
	}
}

/* Plain-data class describing a search query: separate lists of pointers
   (and filename strings) into objects owned by `TagManager` (or compatible).
   This class does NOT own the pointed-to objects and does NOT perform any
   matching itself; the SearchEngine helper applies it to a File. */
class SearchFilter {
public:
	struct TagTerm    { PTag    pTag;    FilterOp op; };
	struct AttrTerm   { PAttr   pAttr;   FilterOp op; };
	struct EntityTerm { PEntity pEntity; FilterOp op; };
	struct FileTerm   { std::string sName; FilterOp op; }; /* matched against `File::GetFileName()` (case-insensitive substring) */

	SearchFilter()                               = default;
	SearchFilter(const SearchFilter&)            = default;
	SearchFilter(SearchFilter&&)                 = default;
	SearchFilter& operator=(const SearchFilter&) = default;
	SearchFilter& operator=(SearchFilter&&)      = default;
	~SearchFilter()                              = default;

	/* Append a single term. NULL pointers / empty strings are silently ignored. */
	void AddTag(PTag pTag, FilterOp op = FilterOp::And)
	{
		if (NULL != pTag)
		{
			TagTerm t = { pTag, op };
			m_tagTerms.push_back(t);
		}
	}
	void AddAttribute(PAttr pAttribute, FilterOp op = FilterOp::And)
	{
		if (NULL != pAttribute)
		{
			AttrTerm t = { pAttribute, op };
			m_attrTerms.push_back(t);
		}
	}
	void AddEntity(PEntity pEntity, FilterOp op = FilterOp::And)
	{
		if (NULL != pEntity)
		{
			EntityTerm t = { pEntity, op };
			m_entityTerms.push_back(t);
		}
	}
	void AddFileName(const std::string& sName, FilterOp op = FilterOp::And)
	{
		if (!sName.empty())
		{
			FileTerm t = { sName, op };
			m_fileTerms.push_back(t);
		}
	}

	/* Drop every term in every category. */
	void Clear()
	{
		m_tagTerms.clear();
		m_attrTerms.clear();
		m_entityTerms.clear();
		m_fileTerms.clear();
	}

	/* Read-only accessors. */
	const std::vector<TagTerm>&    GetTagTerms()    const { return m_tagTerms; }
	const std::vector<AttrTerm>&   GetAttrTerms()   const { return m_attrTerms; }
	const std::vector<EntityTerm>& GetEntityTerms() const { return m_entityTerms; }
	const std::vector<FileTerm>&   GetFileTerms()   const { return m_fileTerms; }

	bool IsEmpty() const
	{
		return m_tagTerms.empty() && m_attrTerms.empty()
			&& m_entityTerms.empty() && m_fileTerms.empty();
	}

private:
	std::vector<TagTerm>    m_tagTerms;
	std::vector<AttrTerm>   m_attrTerms;
	std::vector<EntityTerm> m_entityTerms;
	std::vector<FileTerm>   m_fileTerms;
};

#endif
