#include "EntityDetailsViewController.h"

#include "Detail/DetailWidgets.h"
#include "EntityDetailsView.h"

EntityDetailsViewController::EntityDetailsViewController(
	EntityDetailsView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void EntityDetailsViewController::Init()
{
	Base::Init();
	EntityDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetOnNavigate(DetailWidgets::StandardDetailNavigation());
	pView->SetEntity(pView->GetEntity());
}
