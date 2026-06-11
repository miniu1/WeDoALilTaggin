#ifndef I_MODEL_PROVIDER_H
#define I_MODEL_PROVIDER_H

class CatalogModel;
class LibraryModel;
class SearchResultsModel;
class FileModel;

/* ========================================================================= */
/* ============================= IModelProvider ============================ */
/* ========================================================================= */
/* Abstract mediator interface for view controllers. Controllers obtain
   model instances through this interface rather than owning or constructing
   concrete model classes directly. */
/* ========================================================================= */
class IModelProvider
{
public:
	virtual ~IModelProvider() {}

	virtual CatalogModel&        Catalog()       = 0;
	virtual LibraryModel&        Library()       = 0;
	virtual SearchResultsModel&  SearchResults() = 0;
	virtual FileModel&           Files()         = 0;
};

#endif
