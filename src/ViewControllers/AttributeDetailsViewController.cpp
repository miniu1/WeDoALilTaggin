#include "AttributeDetailsViewController.h"

#include <wx/wx.h>

#include "Attribute.h"
#include "AttributeDetailsView.h"
#include "Detail/DetailWidgets.h"
#include "Localization.h"
#include "Tag.h"
#include "UiHelpers.h"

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
	pView->SetOnNavigate(DetailWidgets::StandardDetailNavigation());
	pView->SetOnAddTag([this]() { HandleAddTagValue(); });
	pView->SetAttribute(pView->GetAttribute());
}

void AttributeDetailsViewController::HandleAddTagValue()
{
	AttributeDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PAttr pAttr = pView->GetAttribute();
	if (NULL == pAttr)
	{
		return;
	}

	const wxString sTagValue = wxGetTextFromUser(
		Localization::instance().GetString(STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT),
		Localization::instance().GetString(STRING_ID::STR_TAG_ADD_TOOLTIP),
		wxEmptyString,
		pView);
	if (sTagValue.IsEmpty())
	{
		return;
	}

	Tag* pTag = CreateTag(sTagValue.ToStdString());
	if (NULL == pTag)
	{
		wxLogError(
			Localization::instance().GetString(STRING_ID::STR_TAG_CREATE_FAILED_FMT),
			sTagValue);
		return;
	}

	if (NULL == GetTag(pTag))
	{
		RecordNewTag(pTag);
	}

	pAttr->addVal(pTag);
	pView->Rebuild();
}
