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
	BaseView* pView = NULL;
	switch (view)
	{
	case AppView::Catalog:           pView = new CatalogView(pParent); break;
	case AppView::Library:           pView = new LibraryView(pParent); break;
	case AppView::SearchResults:     pView = new SearchResultsView(pParent); break;
	case AppView::TagDetails:        pView = new TagDetailsView(pParent); break;
	case AppView::AttributeDetails:  pView = new AttributeDetailsView(pParent); break;
	case AppView::EntityDetails:     pView = new EntityDetailsView(pParent); break;
	case AppView::FileDetails:       pView = new FileDetailsView(pParent); break;
	case AppView::Settings:          pView = new SettingsView(pParent); break;
	default: break;
	}
	if (NULL != pView)
	{
		pView->FinishInit(pModels);
	}
	return pView;
}
