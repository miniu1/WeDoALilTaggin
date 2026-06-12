#include "AttributeDetailsViewController.h"

#include "AttributeDetailsView.h"
#include "Detail/DetailWidgets.h"

AttributeDetailsViewController::AttributeDetailsViewController(
	AttributeDetailsView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void AttributeDetailsViewController::Init()
{
	Base::Init();
	AttributeDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetOnNavigate(StandardDetailNavigation());
	pView->SetAttribute(pView->GetAttribute());
}
