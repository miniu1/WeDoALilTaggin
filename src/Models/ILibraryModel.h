#ifndef I_LIBRARY_MODEL_H
#define I_LIBRARY_MODEL_H

#include "File.h" /* PFile + pulls in Tag / Attribute / Entity */

#include <wx/string.h>

#include <cstddef>
#include <string>
#include <vector>

/* ========================================================================= */
/* ============================== ILibraryModel =========================== */
/* ========================================================================= */
/* Abstract view-model contract for the Library browser. The shared data types
   (ItemKind / KindFilter / SortMode / Item) live on the interface so that
   controllers can reference them without depending on the concrete
   LibraryModel. The concrete model implements the paging/sorting behaviour. */
/* ========================================================================= */
class ILibraryModel
{
public:
	enum class ItemKind { Tag, Attribute, Entity, File };

	/* Which object kinds the browser currently lists. */
	enum class KindFilter { All, Tags, Attributes, Entities, Files };

	/* Name = alphabetical by display label; DateAdded = by id. */
	enum class SortMode { Name, DateAdded };

	/* One browsable row. Exactly one of the four pointers is non-NULL,
	   selected by `kind`; all are non-owning (owned by TagManager). */
	struct Item
	{
		ItemKind    kind;
		std::string sLabel;
		PTag        pTag    = NULL;
		PAttr       pAttr   = NULL;
		PEntity     pEntity = NULL;
		PFile       pFile   = NULL;
	};

	virtual ~ILibraryModel() {}

	/* ---- State ---- */
	virtual void SetKindFilter(KindFilter k)     = 0;
	virtual void SetFilterText(const wxString& s) = 0;
	virtual void SetSortMode(SortMode m)         = 0;
	virtual void SetAscending(bool b)            = 0;

	virtual KindFilter GetKindFilter() const = 0;
	virtual SortMode   GetSortMode()   const = 0;
	virtual bool       IsAscending()   const = 0;

	/* Rebuild the filtered + sorted item list, then clamp the current page. */
	virtual void Recompute() = 0;

	/* ---- Paging (page indices are 0-based). ---- */
	virtual size_t PageSize()    const = 0;
	virtual size_t TotalCount()  const = 0;
	virtual size_t PageCount()   const = 0;
	virtual size_t CurrentPage() const = 0;
	virtual void   SetCurrentPage(size_t n) = 0;
	virtual void   NextPage() = 0;
	virtual void   PrevPage() = 0;
	virtual bool   HasPrevPage() const = 0;
	virtual bool   HasNextPage() const = 0;

	/* The slice of items belonging to the current page. */
	virtual std::vector<Item> ItemsOnPage() const = 0;
};

#endif
