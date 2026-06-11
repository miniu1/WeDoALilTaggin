#ifndef LIBRARY_MODEL_H
#define LIBRARY_MODEL_H

#include "ILibraryModel.h"

#include "File.h" /* PFile + pulls in Tag / Attribute / Entity */

#include <wx/string.h>

#include <string>
#include <vector>

/* ========================================================================= */
/* ============================== LibraryModel ============================= */
/* ========================================================================= */
/* View-model for the Library browser. Aggregates every catalog object
   (tags, attributes, entities, files) into a single uniform list the user can
   browse without searching, then applies three orthogonal transforms:

     - a kind filter (show All, or only one of Tags/Attributes/Entities/Files),
     - a case-insensitive substring filter on the display name,
     - a sort (by name, or by "date added"), ascending or descending,

   and finally pages the result. The model owns no widgets; it delegates raw
   storage to TagManager (read live on every Recompute) and is queried by the
   LibraryViewController, which pushes the current page into the view.

   Note on "date added": the data layer stores no creation timestamp, so the
   auto-increment object id is used as a creation-order proxy (lower id = added
   earlier).

   The browsable data types (ItemKind / KindFilter / SortMode / Item) are
   inherited from ILibraryModel so callers can reference them without the
   concrete model. */
/* ========================================================================= */
class LibraryModel : public ILibraryModel
{
public:
	LibraryModel();

	/* ---- State (each setter clamps the current page; call Recompute to
	   rebuild the item list afterwards via the controller). ---- */
	void SetKindFilter(KindFilter k) override { m_kind = k; }
	void SetFilterText(const wxString& s) override { m_filterText = s; }
	void SetSortMode(SortMode m) override { m_sort = m; }
	void SetAscending(bool b) override { m_bAscending = b; }

	KindFilter GetKindFilter() const override { return m_kind; }
	SortMode   GetSortMode()   const override { return m_sort; }
	bool       IsAscending()   const override { return m_bAscending; }

	/* Rebuild the filtered + sorted item list from TagManager, then clamp the
	   current page into the new range. */
	void Recompute() override;

	/* ---- Paging (page indices are 0-based). ---- */
	size_t PageSize()    const override { return m_nPageSize; }
	size_t TotalCount()  const override { return m_items.size(); }
	size_t PageCount()   const override;
	size_t CurrentPage() const override { return m_nCurrentPage; }
	void   SetCurrentPage(size_t n) override;
	void   NextPage() override;
	void   PrevPage() override;
	bool   HasPrevPage() const override { return m_nCurrentPage > 0u; }
	bool   HasNextPage() const override { return (m_nCurrentPage + 1u) < PageCount(); }

	/* The slice of items belonging to the current page (a copy; the list is
	   small and the pointers inside are non-owning). */
	std::vector<Item> ItemsOnPage() const override;

private:
	void ClampPage();

	KindFilter        m_kind;
	SortMode          m_sort;
	bool              m_bAscending;
	wxString          m_filterText;
	size_t            m_nPageSize;
	size_t            m_nCurrentPage;
	std::vector<Item> m_items; /* filtered + sorted (all pages)             */
};

#endif
