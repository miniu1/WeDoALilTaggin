#ifndef CATALOG_MODEL_H
#define CATALOG_MODEL_H

#include "ICatalogModel.h"

#include "File.h"

#include <wx/string.h>

#include <functional>
#include <vector>

class IAiFeedbackStore;
class IAiTrainingEngine;

/* ========================================================================= */
/* ============================== CatalogModel ============================= */
/* ========================================================================= */
/* View-model for the catalog's file list. Delegates storage and persistence
   to TagManager while exposing a per-view data API (list, add, remove, save)
   and a change-notification callback so the controller can refresh the
   FilesPanel without the view touching TagManager directly. Implements
   ICatalogModel so controllers depend only on the interface. AI pending-queue
   / feedback side effects go through injected engine/store refs. */
/* ========================================================================= */
class CatalogModel : public ICatalogModel
{
public:
	CatalogModel(IAiTrainingEngine& rTraining, IAiFeedbackStore& rFeedback);

	const std::vector<PFile>& Files() const override;

	PFile AddFromPath(const wxString& sPath) override;
	bool Remove(PFile pFile) override;
	bool Save(PFile pFile) override;
	bool DeleteAll() override;

	std::string DatabasePath() const override;
	void SetDatabasePath(const std::string& sPath) override;

	CThumbnail LoadThumbnail(PFile pFile) const override;

	bool EnsureDurationMs(PFile pFile, int64_t* pnOutMs) override;

	void NotifyChanged() override;

	void SetOnChanged(OnChangedCb fn) override { m_fnOnChanged = std::move(fn); }

private:
	void FireChanged();

	IAiTrainingEngine& m_rTraining;
	IAiFeedbackStore&  m_rFeedback;
	OnChangedCb        m_fnOnChanged;
};

#endif
