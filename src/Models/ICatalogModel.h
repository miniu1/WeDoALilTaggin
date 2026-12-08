#ifndef I_CATALOG_MODEL_H
#define I_CATALOG_MODEL_H

#include "File.h"
#include "Thumbnail.h"

#include <wx/string.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/* ========================================================================= */
/* ============================== ICatalogModel =========================== */
/* ========================================================================= */
/* Abstract view-model contract for the catalog's file list. View controllers
   depend on this interface (handed out by IModelProvider) rather than the
   concrete CatalogModel, so a controller's translation unit never needs the
   concrete model header. */
/* ========================================================================= */
class ICatalogModel
{
public:
	using OnChangedCb = std::function<void()>;

	virtual ~ICatalogModel() {}

	/* Non-owning view of TagManager's file vector. */
	virtual const std::vector<PFile>& Files() const = 0;

	/* Register a path as a new catalog file. Returns the new file on success,
	   NULL on failure. Fires OnChanged when the catalog changes. */
	virtual PFile AddFromPath(const wxString& sPath) = 0;

	/* Remove a file from the catalog (database + in-memory). Returns true on
	   success. Fires OnChanged when the catalog changes. */
	virtual bool Remove(PFile pFile) = 0;

	/* Persist modifications to an existing file and notify listeners. */
	virtual bool Save(PFile pFile) = 0;

	/* Wipe all TagManager data (DB + memory) and notify listeners. Side effects
	   such as history / AI pending / feedback clear live inside TagManager. */
	virtual bool DeleteAll() = 0;

	/* Catalog SQLite path (Tags.db). SetDatabasePath persists to settings.ini. */
	virtual std::string DatabasePath() const = 0;
	virtual void SetDatabasePath(const std::string& sPath) = 0;

	/* Still image for a catalog file (decoded image, embedded cover art, ...)
	   plus its media kind. Image is invalid when no picture is available, in
	   which case views draw the kind's placeholder. */
	virtual CThumbnail LoadThumbnail(PFile pFile) const = 0;

	/* Probe + cache duration for Video files (file_media_meta). Returns true
	   when *pnOutMs is a known duration (>= 0). Soft-fails for non-video /
	   probe miss (writes 0 and returns false). */
	virtual bool EnsureDurationMs(PFile pFile, int64_t* pnOutMs) = 0;

	/* Notify listeners that the underlying catalog changed externally. */
	virtual void NotifyChanged() = 0;

	virtual void SetOnChanged(OnChangedCb fn) = 0;
};

#endif
