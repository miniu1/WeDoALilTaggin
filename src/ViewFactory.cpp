#include "ViewFactory.h"

#include "BaseView.h"
#include "CatalogView.h"
#include "LibraryView.h"
#include "SearchResultsView.h"
#include "TagDetailsView.h"
#include "AttributeDetailsView.h"
#include "EntityDetailsView.h"
#include "FileDetailsView.h"
#include "SettingsView.h"
#include "IModelProvider.h"

BaseView* ViewFactory::Create(AppView view, wxWindow* pParent, IModelProvider* pModels)
{
	switch (view)
	{
	case AppView::Catalog:           return new CatalogView(pParent, pModels);
	case AppView::Library:           return new LibraryView(pParent, pModels);
	case AppView::SearchResults:     return new SearchResultsView(pParent, pModels);
	case AppView::TagDetails:        return new TagDetailsView(pParent, pModels);
	case AppView::AttributeDetails:  return new AttributeDetailsView(pParent, pModels);
	case AppView::EntityDetails:     return new EntityDetailsView(pParent, pModels);
	case AppView::FileDetails:       return new FileDetailsView(pParent, pModels);
	case AppView::Settings:          return new SettingsView(pParent, pModels);
	}
	return NULL;
}
