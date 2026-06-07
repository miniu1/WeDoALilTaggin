#define _CRT_SECURE_NO_WARNINGS
#include "ViewManager.h"

#include "ViewLayout.h"

#include <wx/log.h>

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
	if (NULL == m_pLayout)
	{
		return;
	}

	/* Re-activate the current top without pushing (e.g. a fresh search query
	   while already on the results view) - hiding then showing would flicker. */
	if (!m_stack.empty() && m_stack.back() == view)
	{
		m_pLayout->ShowView(view, pArgs);
		if (m_onViewChanged)
		{
			m_onViewChanged(view);
		}
		return;
	}

	/* Drill in: hide whatever is on top, push the new view, show it. */
	if (!m_stack.empty())
	{
		m_pLayout->HideView(m_stack.back());
	}

	m_stack.push_back(view);
	m_pLayout->ShowView(view, pArgs);

	if (m_onViewChanged)
	{
		m_onViewChanged(view);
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
		wxLogDebug(
			"ViewManager::DeactivateView: caller is not the current top view"
		);
		return;
	}

	m_pLayout->HideView(view);
	m_stack.pop_back();

	const AppView newTop = m_stack.back();
	m_pLayout->ShowView(newTop, NULL);

	if (m_onViewChanged)
	{
		m_onViewChanged(newTop);
	}
}
