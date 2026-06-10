#include "SearchResultsViewController.h"

#include "SearchResultsView.h"
#include "TagDetailsView.h"       /* TagDetailsArgs       */
#include "AttributeDetailsView.h" /* AttributeDetailsArgs */
#include "EntityDetailsView.h"    /* EntityDetailsArgs    */
#include "FileDetailsView.h"      /* FileDetailsArgs      */
#include "ViewManager.h"

SearchResultsViewController::SearchResultsViewController(
	SearchResultsView* pSearchResultsView)
	: Base(pSearchResultsView)
{
}

void SearchResultsViewController::Init()
{
	SearchResultsView* const pResultsView = GetView();
	if (NULL == pResultsView)
	{
		return;
	}

	pResultsView->SetOnExitRequested(
		[this]() {
			ViewManager::instance().DeactivateView(GetView()->GetAppViewId());
		}
	);

	pResultsView->SetOnQueryChanged(
		[this](const wxString& sQuery) {
			RunQuery(sQuery);
		}
	);

	pResultsView->SetOnResultActivated(
		[this](const SearchResultsModel::Result& r) {
			/* Every row kind drills into its own read-only detail view, pushed
			   on top of these results. OK in the detail view pops back here.
			   Exactly one pointer on the Result is non-NULL for a given kind. */
			switch (r.kind)
			{
			case SearchResultsModel::ResultKind::Tag:
				if (NULL != r.pTag)
				{
					TagDetailsArgs args;
					args.pTag = r.pTag;
					ViewManager::instance().RequestView(AppView::TagDetails, &args);
				}
				break;

			case SearchResultsModel::ResultKind::Attribute:
				if (NULL != r.pAttr)
				{
					AttributeDetailsArgs args;
					args.pAttr = r.pAttr;
					ViewManager::instance().RequestView(AppView::AttributeDetails, &args);
				}
				break;

			case SearchResultsModel::ResultKind::Entity:
				if (NULL != r.pEntity)
				{
					EntityDetailsArgs args;
					args.pEntity = r.pEntity;
					ViewManager::instance().RequestView(AppView::EntityDetails, &args);
				}
				break;

			case SearchResultsModel::ResultKind::File:
				if (NULL != r.pFile)
				{
					FileDetailsArgs args;
					args.pFile = r.pFile;
					ViewManager::instance().RequestView(AppView::FileDetails, &args);
				}
				break;
			}
		}
	);

	RunQuery(wxString());
}

void SearchResultsViewController::RunQuery(const wxString& sQuery)
{
	SearchResultsView* const pResultsView = GetView();
	if (NULL == pResultsView)
	{
		return;
	}

	m_model.SetQuery(sQuery);
	m_model.Run();
	pResultsView->ShowResults(m_model.Results());
}
