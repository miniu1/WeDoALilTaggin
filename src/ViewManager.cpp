#define _CRT_SECURE_NO_WARNINGS
#include "ViewManager.h"

#include "ViewLayout.h"

#include "logging/Logging.h"

ViewManager& ViewManager::instance()
{
	static ViewManager s;
	return s;
}

ViewManager::ViewManager()
	: m_pLayout(NULL),
	  m_onViewChanged()
{
}

void ViewManager::Init(ViewLayout*     pLayout,
                       OnViewChangedCb onViewChanged)
{
	m_pLayout       = pLayout;
	m_onViewChanged = onViewChanged;
	m_stack.clear();
}

AppView ViewManager::CurrentView() const
{
	if (m_stack.empty())
	{
		return AppView::Catalog;
	}
	return m_stack.back();
}

void ViewManager::RequestView(AppView view, const ViewArgs* pArgs)
{
	LOGDBG("Requested view: %d, current view: %d", view, (m_stack.empty() ? -1 : static_cast<int>(m_stack.back())));
	if (NULL == m_pLayout)
	{
		return;
	}

	if (m_stack.empty())
	{
		m_stack.push_back(view);
		m_pLayout->ShowView(view, pArgs);
		if (m_onViewChanged)
		{
			m_onViewChanged(view);
		}
		return;
	}

	/* Re-activate the current top without pushing (e.g. a fresh search query
	   while already on the results view) - hiding then showing would flicker. */
	if (m_stack.back() == view)
	{
		m_pLayout->ShowView(view, pArgs);
		if (m_onViewChanged)
		{
			m_onViewChanged(view);
		}
		return;
	}

	// TODO: this needs further review, upon request to show a view that already exists underneath the current view, it pops the current view to show the target one underneath, but we lose the one that was underneath.
	/* If the requested view sits directly beneath the top, treat the request
	   as a back navigation and pop the top once rather than pushing a
	   duplicate. (Deeper matches are intentionally NOT collapsed - a "show
	   view" request is not a general "pop to anywhere" navigation.) */
	if (m_stack.size() >= 2u && m_stack[m_stack.size() - 2u] == view)
	{
		m_pLayout->HideView(m_stack.back());
		m_stack.pop_back();
		m_pLayout->ShowView(view, pArgs);
		if (m_onViewChanged)
		{
			m_onViewChanged(view);
		}
		return;
	}

	/* Drill in: hide whatever is on top, push a view not yet on the stack. */
	m_pLayout->HideView(m_stack.back());
	m_stack.push_back(view);
	m_pLayout->ShowView(view, pArgs);

	if (m_onViewChanged)
	{
		m_onViewChanged(view);
	}
}

void ViewManager::DismissCurrentView()
{
	if (NULL == m_pLayout || m_stack.size() <= 1u)
	{
		return;
	}

	m_pLayout->HideView(m_stack.back());
	m_stack.pop_back();

	const AppView newTop = m_stack.back();
	m_pLayout->ShowView(newTop, NULL);

	if (m_onViewChanged)
	{
		m_onViewChanged(newTop);
	}
}

void ViewManager::DeactivateView(AppView view)
{
	if (NULL == m_pLayout || m_stack.empty())
	{
		return;
	}

	/* Never pop the root view. */
	if (m_stack.size() <= 1u)
	{
		return;
	}

	if (m_stack.back() != view)
	{
		LOGDBG(
			"ViewManager::DeactivateView: caller is not the current top view"
		);
		return;
	}

	DismissCurrentView();
}
