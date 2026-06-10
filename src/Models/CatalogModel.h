#ifndef CATALOG_MODEL_H
#define CATALOG_MODEL_H

#include "File.h"

#include <wx/string.h>

#include <functional>
#include <vector>

/* ========================================================================= */
/* ============================== CatalogModel ============================= */
/* ========================================================================= */
/* View-model for the catalog's file list. Delegates storage and persistence
   to TagManager while exposing a per-view data API (list, add, remove, save)
   and a change-notification callback so the controller can refresh the
   FilesPanel without the view touching TagManager directly. */
/* ========================================================================= */
class CatalogModel
{
public:
	using OnChangedCb = std::function<void()>;

	/* Non-owning view of TagManager's file vector. */
	const std::vector<PFile>& Files() const;

	/* Register a path as a new catalog file: creates the File, registers it
	   with TagManager, persists to the database, records history, and runs
	   add side-effects (new-files log, DeepDanbooru). Returns the new file
	   on success, NULL on failure. Fires OnChanged when the catalog changes. */
	PFile AddFromPath(const wxString& sPath);

	/* Remove a file from the catalog (database + in-memory). The caller is
	   responsible for any confirmation UI. Returns true on success. Fires
	   OnChanged when the catalog changes. */
	bool Remove(PFile pFile);

	/* Persist modifications to an existing file and notify listeners.
	   Growth point for future in-catalog edit operations. */
	bool Save(PFile pFile);

	/* Notify listeners that the underlying catalog changed externally (e.g.
	   Undo / Redo already mutated TagManager). Does not touch TagManager. */
	void NotifyChanged();

	void SetOnChanged(OnChangedCb fn) { m_fnOnChanged = std::move(fn); }

private:
	void FireChanged();

	OnChangedCb m_fnOnChanged;
};

#endif
