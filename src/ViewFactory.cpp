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

BaseView* ViewFactory::Create(AppView view, wxWindow* pParent)
{
	switch (view)
	{
	case AppView::Catalog:           return new CatalogView(pParent);
	case AppView::Library:           return new LibraryView(pParent);
	case AppView::SearchResults:     return new SearchResultsView(pParent);
	case AppView::TagDetails:        return new TagDetailsView(pParent);
	case AppView::AttributeDetails:  return new AttributeDetailsView(pParent);
	case AppView::EntityDetails:     return new EntityDetailsView(pParent);
	case AppView::FileDetails:       return new FileDetailsView(pParent);
	case AppView::Settings:          return new SettingsView(pParent);
	}
	return NULL;
}
