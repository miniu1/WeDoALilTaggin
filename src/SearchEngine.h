#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

#include "File.h"
#include "SearchFilter.h"

#include <wx/string.h>

#include <string>
#include <vector>

class ITagSimilarityProvider;

/* Stateless helpers that operate on a SearchFilter. */
namespace SearchEngine {

/* Optional backend for ≈ / similar: tag expansion. Non-owning; NULL disables
   similarity expansion (exact search still works). */
void SetTagSimilarityProvider(ITagSimilarityProvider* pProvider);
ITagSimilarityProvider* GetTagSimilarityProvider();

/* Suggestion produced for the autocomplete popup. The pointer is non-owning
   and is valid as long as the underlying object lives in TagManager. */
enum class SuggestionKind { Tag, Attribute, Entity, FileName };

struct Suggestion {
	SuggestionKind kind;
	std::string    sLabel;  /* what to show in the popup row (UI display) */
	/* Canonical token committed when this suggestion is picked. May differ
	   from sLabel: e.g. file rows display the basename ("cat.png") but
	   commit the stem ("cat") so the resulting chip parses into a FileTerm
	   that matches MatchesFile's stem-based comparison. When left empty
	   the popup falls back to sLabel. */
	std::string    sToken;
	PTag           pTag;    /* set when kind == Tag */
	PAttr          pAttr;   /* set when kind == Attribute */
	PEntity        pEntity; /* set when kind == Entity */
	PFile          pFile;   /* set when kind == FileName */
};

/* Parse a raw search bar string into a SearchFilter. Syntax:
     foo         AND-required tag/attr/entity/filename (resolved against TagManager)
     -foo        NOT-excluded
     ~foo        OR-alternative
     <U+2248>foo similarity: expand via ITagSimilarityProvider into OR-related tags
     similar:foo same as U+2248 (ASCII-friendly)
   Items are split on whitespace. Quoted "two words" stays together as one term.
   Unknown identifiers fall back to a filename term so the user can still search
   by partial filename even if no matching catalog item exists.

   Strings that begin with `tag:`, `attr:`, `entity:`, or `file:` force the
   namespace lookup (so a literal that happens to be a filename can be tagged
   as a filename and vice versa). Similarity prefixes are peeled before
   namespace prefixes (U+2248 tag:foo / similar:tag:foo). */
SearchFilter ParseQuery(const wxString& sRaw);

/* Returns true if pFile satisfies every term in the filter. The matching
   semantics within each category:
     AND  -- every AND term must be present
     NOT  -- no NOT term may be present
     OR   -- if at least one OR term exists for this category, the file must
             contain at least one of them
   The categories are then ANDed together. An empty filter matches everything. */
bool MatchesFile(PFile pFile, const SearchFilter& rFilter);

/* Build a grouped suggestion list for the autocomplete popup. The prefix is
   matched case-insensitively against names. nMaxPerGroup caps each group so
   the popup stays readable. */
std::vector<Suggestion> Suggest(const wxString& sPrefix, size_t nMaxPerGroup = 8);

/* Aggregate "find everything related to this query" result set, used by the
   results view rather than the suggestion popup.

   Unlike ParseQuery (which resolves an auto-namespaced token against ONE
   namespace and stops as soon as it finds a hit), FindAll treats every
   token as a case-insensitive substring needle and reports EVERY catalog
   item whose name contains it - across tags, attributes, entities, AND
   files. Files are included when their filename matches a needle OR when
   they are associated with any matched tag / attribute / entity, so a
   query like "girl" surfaces both files literally named *girl* and files
   tagged with a tag whose name contains "girl".

   Operator and namespace prefixes (`-`, `~`, `tag:`, `attr:`, ...) are
   stripped from each token: FindAll is a discovery semantic, not a
   precise filter. Callers that want AND/NOT/OR semantics should use
   ParseQuery + MatchesFile instead. */
enum class FileMatchVia { FileName, Tag, Attribute, Entity };

struct FileHit {
	PFile        pFile;
	FileMatchVia via;       /* why it matched (first/primary reason) */
	std::string  sViaName;  /* tag/attr/entity name; empty when via == FileName */
};

struct FindAllResult {
	std::vector<PTag>      tags;
	std::vector<PAttr>     attrs;
	std::vector<PEntity>   entities;
	std::vector<FileHit>   files;
};

FindAllResult FindAll(const wxString& sRaw);

} /* namespace SearchEngine */

#endif
