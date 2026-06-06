#include "ViewFactory.h"

#include "BaseView.h"
#include "CatalogView.h"
#include "SearchResultsView.h"

BaseView* ViewFactory::Create(AppView view, wxWindow* pParent)
{
	switch (view)
	{
	case AppView::Catalog:       return new CatalogView(pParent);
	case AppView::SearchResults: return new SearchResultsView(pParent);
	}
	return NULL;
}
