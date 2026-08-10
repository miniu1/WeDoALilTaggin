#include "SearchResultsViewController.h"

#include "IModelProvider.h"
#include "ISearchResultsModel.h"
#include "SearchResultsView.h"
#include "SearchWidgets.h"
#include "TagDetailsView.h"       /* TagDetailsArgs       */
#include "AttributeDetailsView.h" /* AttributeDetailsArgs */
#include "EntityDetailsView.h"    /* EntityDetailsArgs    */
#include "FileDetailsView.h"      /* FileDetailsArgs      */
#include "ViewManager.h"

SearchResultsViewController::SearchResultsViewController(
	SearchResultsView* pSearchResultsView,
	IModelProvider*    pModels)
	: Base(pSearchResultsView, pModels)
{
}

void SearchResultsViewController::Init()
{
	ViewController::Init();

	/* TODO(TAG-87 follow-up): default empty-query results should be owned by
	   the view's first paint / Activate path rather than controller Init. */
	RunQuery(wxString());
}

void SearchResultsViewController::HandleExitRequested()
{
	BaseView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	ViewManager::instance().DeactivateView(pView->GetAppViewId());
}

void SearchResultsViewController::HandleQueryChanged(const wxString& sQuery)
{
	RunQuery(sQuery);
}

void SearchResultsViewController::HandleResultActivated(const Result& r)
{
	/* Every row kind drills into its own read-only detail view, pushed
	   on top of these results. OK in the detail view pops back here.
	   Exactly one pointer on the Result is non-NULL for a given kind. */
	switch (r.kind)
	{
	case ISearchResultsModel::ResultKind::Tag:
		if (NULL != r.pTag)
		{
			TagDetailsArgs args;
			args.pTag = r.pTag;
			ViewManager::instance().RequestView(AppView::TagDetails, &args);
		}
		break;

	case ISearchResultsModel::ResultKind::Attribute:
		if (NULL != r.pAttr)
		{
			AttributeDetailsArgs args;
			args.pAttr = r.pAttr;
			ViewManager::instance().RequestView(AppView::AttributeDetails, &args);
		}
		break;

	case ISearchResultsModel::ResultKind::Entity:
		if (NULL != r.pEntity)
		{
			EntityDetailsArgs args;
			args.pEntity = r.pEntity;
			ViewManager::instance().RequestView(AppView::EntityDetails, &args);
		}
		break;

	case ISearchResultsModel::ResultKind::File:
		if (NULL != r.pFile)
		{
			FileDetailsArgs args;
			args.pFile = r.pFile;
			ViewManager::instance().RequestView(AppView::FileDetails, &args);
		}
		break;
	}
}

void SearchResultsViewController::OnLanguageChanged()
{
	ViewController::OnLanguageChanged();

	SearchResultsView* const pResultsView = GetView();
	if (NULL == pResultsView)
	{
		return;
	}

	SearchBarPanel* const pSearchBar = pResultsView->GetSearchBar();
	if (NULL == pSearchBar)
	{
		return;
	}

	RunQuery(pSearchBar->GetFullQuery());
}

void SearchResultsViewController::RunQuery(const wxString& sQuery)
{
	SearchResultsView* const pResultsView = GetView();
	if (NULL == pResultsView)
	{
		return;
	}

	Models()->SearchResults().SetQuery(sQuery);
	Models()->SearchResults().Run();
	pResultsView->ShowResults(Models()->SearchResults().Results());
}
