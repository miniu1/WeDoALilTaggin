#include "ViewFactory.h"

#include "BaseView.h"
#include "CatalogView.h"
#include "LibraryView.h"
#include "SearchResultsView.h"
#include "TagViewerView.h"
#include "AttributeViewerView.h"
#include "EntityViewerView.h"
#include "FileViewerView.h"

BaseView* ViewFactory::Create(AppView view, wxWindow* pParent)
{
	switch (view)
	{
	case AppView::Catalog:         return new CatalogView(pParent);
	case AppView::Library:         return new LibraryView(pParent);
	case AppView::SearchResults:   return new SearchResultsView(pParent);
	case AppView::TagViewer:       return new TagViewerView(pParent);
	case AppView::AttributeViewer: return new AttributeViewerView(pParent);
	case AppView::EntityViewer:    return new EntityViewerView(pParent);
	case AppView::FileViewer:      return new FileViewerView(pParent);
	}
	return NULL;
}
