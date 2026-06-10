#include "BaseView.h"

#include "ViewController.h"

BaseView::~BaseView()
{
	delete m_pController;
	m_pController = NULL;
}

void BaseView::Activate(const ViewArgs* /*pArgs*/)
{
	Show(true);
}

void BaseView::Deactivate()
{
	Show(false);
}

void BaseView::SetController(ViewController* pController)
{
	if (m_pController == pController)
	{
		return;
	}
	delete m_pController;
	m_pController = pController;
}

void BaseView::Dismiss()
{
	if (m_fnOnDismiss)
	{
		m_fnOnDismiss();
	}
	else
	{
		/* No handler installed: just hide ourselves. */
		Deactivate();
	}
}
