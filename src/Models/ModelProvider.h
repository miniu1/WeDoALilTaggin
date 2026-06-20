#ifndef MODEL_PROVIDER_H
#define MODEL_PROVIDER_H

#include "IModelProvider.h"

#include "CatalogModel.h"
#include "FileModel.h"
#include "LibraryModel.h"
#include "LocalizationModel.h"
#include "SearchResultsModel.h"

/* ========================================================================= */
/* ============================== ModelProvider ============================ */
/* ========================================================================= */
/* Concrete mediator that owns one instance of each application model and
   hands out references through IModelProvider. Created once by TagginFrame
   and injected into the view/controller tree. */
/* ========================================================================= */
class ModelProvider : public IModelProvider
{
public:
	ICatalogModel&       Catalog()       override { return m_catalog; }
	ILibraryModel&       Library()       override { return m_library; }
	ISearchResultsModel& SearchResults() override { return m_searchResults; }
	IFileModel&          Files()         override { return m_files; }
	ILocalizationModel&  Localization()  override { return m_localization; }

private:
	CatalogModel       m_catalog;
	LibraryModel       m_library;
	SearchResultsModel m_searchResults;
	FileModel          m_files;
	LocalizationModel  m_localization;
};

#endif
