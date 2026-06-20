#include "TagDetailsViewController.h"

#include "Detail/DetailWidgets.h"
#include "TagDetailsView.h"

TagDetailsViewController::TagDetailsViewController(
	TagDetailsView* pTagDetailsView, IModelProvider* pModels)
	: Base(pTagDetailsView, pModels)
{
}

void TagDetailsViewController::Init()
{
	ViewController::Init();
	TagDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetOnNavigate(DetailWidgets::StandardDetailNavigation());
}

void TagDetailsViewController::OnLanguageChanged()
{
	ViewController::OnLanguageChanged();
	TagDetailsView* const pView = GetView();
	if (NULL != pView)
	{
		pView->RefreshUsage();
	}
}
