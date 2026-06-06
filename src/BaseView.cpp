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
