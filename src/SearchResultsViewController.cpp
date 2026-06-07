#include "SearchResultsViewController.h"

#include "SearchResultsView.h"
#include "TagViewerView.h" /* TagViewerArgs */
#include "ViewManager.h"

SearchResultsViewController::SearchResultsViewController(
	SearchResultsView* pSearchResultsView)
	: ViewController(pSearchResultsView)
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

	pResultsView->SetOnResultActivated(
		[this](const SearchResultsView::Result& r) {
			/* Tag rows drill into the single-tag detail view (pushed on the
			   stack); OK there pops back to these results. */
			if (r.kind == SearchResultsView::ResultKind::Tag)
			{
				if (NULL != r.pTag)
				{
					TagViewerArgs args;
					args.pTag = r.pTag;
					ViewManager::instance().RequestView(AppView::TagViewer, &args);
				}
				return;
			}

			/* Only File rows do anything else: pop this view, then let the
			   embedder select the file in the catalog. The catalog jump is
			   cross-view orchestration, so it stays with the embedder. */
			if (r.kind != SearchResultsView::ResultKind::File || NULL == r.pFile)
			{
				return;
			}
			ViewManager::instance().DeactivateView(GetView()->GetAppViewId());
			if (m_fnOnFileActivated)
			{
				m_fnOnFileActivated(r.pFile);
			}
		}
	);
}
