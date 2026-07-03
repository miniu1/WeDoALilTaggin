#include "FileDetailsViewController.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "Detail/DetailWidgets.h"
#include "Entity.h"
#include "FileInterrogationHelper.h"
#include "FileDetailsView.h"
#include "FileEntitiesPanelController.h"
#include "File.h"
#include "ImagePreviewDialog.h"
#include "TagCreationForm.h"
#include "UiHelpers.h"

FileDetailsViewController::FileDetailsViewController(
	FileDetailsView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void FileDetailsViewController::Init()
{
	Base::Init();
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetOnNavigate(DetailWidgets::StandardDetailNavigation());
	pView->SetOnAddTag([this]() { HandleAddTag(); });
	pView->SetOnInterrogate([this]() { HandleInterrogate(); });
	pView->SetOnAddAttribute([this]() { HandleAddAttribute(); });
	pView->SetOnAddEntity([this]() { HandleAddEntity(); });
	pView->SetOnImageClick([this]() { HandleShowImagePreview(); });
	pView->SetFile(pView->GetFile());
}

void FileDetailsViewController::HandleShowImagePreview()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile const pFile = pView->GetFile();
	if (NULL == pFile)
	{
		return;
	}

	ImagePreviewDialog dlg(pView, pFile);
	dlg.ShowModal();
}

void FileDetailsViewController::HandleAddTag()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		wxLogError("%s", Tr(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD));
		return;
	}

	TagCreationForm* pTagCreateDiag = new TagCreationForm(pView, pFile, Models());
	if (wxID_OK == pTagCreateDiag->ShowModal())
	{
		bool bAnyAdded = false;
		for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
		{
			const wxString sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
			if (sTagValue == wxEmptyString)
			{
				continue;
			}

			if (Models()->Tags().AddTagByNameToFile(pFile, sTagValue.ToStdString()))
			{
				bAnyAdded = true;
			}
		}
		if (bAnyAdded)
		{
			pView->Rebuild();
		}
	}

	pTagCreateDiag->Destroy();
}

void FileDetailsViewController::HandleInterrogate()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		wxLogError("%s", Tr(STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE));
		return;
	}

	InterrogateFileAsync(
		pView,
		Models(),
		pFile,
		[pView]() {
			if (NULL != pView)
			{
				pView->Rebuild();
			}
		});
}

void FileDetailsViewController::HandleAddAttribute()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		return;
	}

	AttributeCreationForm* pAttrForm = new AttributeCreationForm(pView, Models());
	if (pAttrForm->ShowModal() == wxID_OK)
	{
		PTag pAttrName = Models()->Tags().ResolveOrCreateTag(
			pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			attrValues.push_back(
				Models()->Tags().ResolveOrCreateTag(
					pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
		}

		PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
		Models()->Tags().AddAttributeToFile(pFile, pNewAttribute);
		pView->Rebuild();
	}

	pAttrForm->Destroy();
}

void FileDetailsViewController::HandleAddEntity()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		return;
	}

	if (FileEntitiesPanelController::ShowEntityCreationFormAndPersist(
		pView, Models(), pFile, wxEmptyString))
	{
		pView->Rebuild();
	}
}
