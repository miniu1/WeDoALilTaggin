#include "ViewLayout.h"

#include <wx/sizer.h>

#include "BaseView.h"
#include "CatalogView.h"
#include "SearchResultsView.h"
#include "TagViewerView.h"
#include "ViewFactory.h"

ViewLayout::ViewLayout(wxWindow* pParent)
	: m_pParent(pParent),
	  m_pContentSizer(NULL),
	  m_pCatalogView(NULL),
	  m_pResultsView(NULL),
	  m_pTagViewerView(NULL)
{
}

void ViewLayout::Init()
{
	if (NULL == m_pParent)
	{
		return;
	}

	/* Eager construction: build every view up front through the factory so
	   switching later is a pure Show/Hide. The id -> concrete-type mapping
	   is the factory's; the downcasts here mirror that mapping so the frame
	   can still reach view-specific behaviour via the typed getters. */
	m_pCatalogView =
		static_cast<CatalogView*>(ViewFactory::Create(AppView::Catalog, m_pParent));
	m_pResultsView =
		static_cast<SearchResultsView*>(ViewFactory::Create(AppView::SearchResults, m_pParent));
	m_pTagViewerView =
		static_cast<TagViewerView*>(ViewFactory::Create(AppView::TagViewer, m_pParent));

	/* All views share a single sizer slot; only one is shown at a time. */
	m_pContentSizer = new wxBoxSizer(wxVERTICAL);
	if (NULL != m_pCatalogView)
	{
		m_pContentSizer->Add(m_pCatalogView, 1, wxEXPAND);
	}
	if (NULL != m_pResultsView)
	{
		m_pContentSizer->Add(m_pResultsView, 1, wxEXPAND);
	}
	if (NULL != m_pTagViewerView)
	{
		m_pContentSizer->Add(m_pTagViewerView, 1, wxEXPAND);
	}

	/* Start everything hidden; the ViewManager shows the default view
	   explicitly so visibility has exactly one owner. */
	if (NULL != m_pCatalogView)
	{
		m_pCatalogView->Hide();
	}
	if (NULL != m_pResultsView)
	{
		m_pResultsView->Hide();
	}
	if (NULL != m_pTagViewerView)
	{
		m_pTagViewerView->Hide();
	}
}

BaseView* ViewLayout::GetView(AppView view) const
{
	switch (view)
	{
	case AppView::Catalog:       return m_pCatalogView;
	case AppView::SearchResults: return m_pResultsView;
	case AppView::TagViewer:     return m_pTagViewerView;
	}
	return NULL;
}

void ViewLayout::ShowView(AppView view, const ViewArgs* pArgs)
{
	BaseView* const pView = GetView(view);
	if (NULL != pView)
	{
		pView->Activate(pArgs);
	}
}

void ViewLayout::HideView(AppView view)
{
	BaseView* const pView = GetView(view);
	if (NULL != pView)
	{
		pView->Deactivate();
	}
}
