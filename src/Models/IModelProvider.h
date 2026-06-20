#ifndef I_MODEL_PROVIDER_H
#define I_MODEL_PROVIDER_H

#include "ICatalogModel.h"
#include "IFileModel.h"
#include "ILibraryModel.h"
#include "ILocalizationModel.h"
#include "ISearchResultsModel.h"

/* ========================================================================= */
/* ============================= IModelProvider ============================ */
/* ========================================================================= */
/* Abstract mediator interface for view controllers. Controllers obtain
   model instances through this interface rather than owning or constructing
   concrete model classes directly. Each accessor hands out an abstract model
   interface (not the concrete class), so a controller only needs the model
   interface headers (pulled in here) and never the concrete model headers -
   which is what lets controllers call model methods through Models() without
   running into incomplete-type errors. */
/* ========================================================================= */
class IModelProvider
{
public:
	virtual ~IModelProvider() {}

	virtual ICatalogModel&        Catalog()       = 0;
	virtual ILibraryModel&        Library()       = 0;
	virtual ISearchResultsModel&  SearchResults() = 0;
	virtual IFileModel&           Files()         = 0;
	virtual ILocalizationModel&   Localization()  = 0;
};

#endif
