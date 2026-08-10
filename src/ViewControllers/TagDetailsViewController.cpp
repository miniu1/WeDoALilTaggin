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
}

void TagDetailsViewController::HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	DetailWidgets::DetailNav fnNav = DetailWidgets::StandardDetailNavigation();
	if (fnNav)
	{
		fnNav(kind, pObj);
	}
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
