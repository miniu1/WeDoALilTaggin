#define _CRT_SECURE_NO_WARNINGS
#include "ViewManager.h"

#include "ViewLayout.h"

ViewManager& ViewManager::instance()
{
	static ViewManager s;
	return s;
}

ViewManager::ViewManager()
	: m_pLayout(NULL),
	  m_onViewChanged(),
	  m_view(AppView::Catalog)
{
}

void ViewManager::Init(ViewLayout*     pLayout,
                       OnViewChangedCb onViewChanged)
{
	m_pLayout       = pLayout;
	m_onViewChanged = onViewChanged;
	m_view          = AppView::Catalog;
}

void ViewManager::RequestView(AppView view, const ViewArgs* pArgs)
{
	if (NULL == m_pLayout)
	{
		return;
	}

	/* Hide the currently visible view first, unless we are re-showing the
	   same view with new args (e.g. a fresh search query while already on
	   the results view) - hiding then showing the same panel would flicker. */
	if (m_view != view)
	{
		m_pLayout->HideView(m_view);
	}

	m_pLayout->ShowView(view, pArgs);
	m_view = view;

	/* The frame owns the surrounding chrome (global search bar visibility)
	   and the relayout; let it react now that the visible view changed. */
	if (m_onViewChanged)
	{
		m_onViewChanged(view);
	}
}
