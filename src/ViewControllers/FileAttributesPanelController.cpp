#include "FileAttributesPanelController.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "FileAttributesPanel.h"
#include "File.h"
#include "HistoryManager.h"
#include "Localization.h"
#include "Tag.h"
#include "TagManager.h"
#include "UiHelpers.h"

FileAttributesPanelController::FileAttributesPanelController(FileAttributesPanel* pPanel)
	: Base(pPanel)
{
}

void FileAttributesPanelController::HandleAddAttrViaForm()
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel || NULL == pPanel->GetSelectedFile())
	{
		return;
	}
	AddAttributeViaForm(wxEmptyString);
}

void FileAttributesPanelController::HandleQuickInputSubmit(const wxString& sAttrName)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}

	wxString sTrimmed = sAttrName;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}
	if (NULL == pPanel->GetSelectedFile())
	{
		wxLogError("There is no selected file - cannot add an attribute.");
		return;
	}

	pPanel->ClearQuickInput();

	/* Existing attribute -> attach directly; otherwise pop the creation form
	   prefilled so the user can define its values. */
	PAttr pExisting = GetAttribute(sTrimmed.ToStdString());
	if (NULL != pExisting)
	{
		AddExistingAttributeToFile(pExisting);
	}
	else
	{
		AddAttributeViaForm(sTrimmed);
	}
}

void FileAttributesPanelController::AddExistingAttributeToFile(PAttr pAttr)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pAttr || NULL == pFile)
	{
		return;
	}
	pFile->addAttribute(pAttr);
	TagManager::instance().SaveFileAttributesToDatabase(pFile);
	HistoryManager::instance().RecordAttributeAddedToFile(pFile, pAttr);
	pPanel->PopulateAttributes(pFile);
}

void FileAttributesPanelController::AddAttributeViaForm(const wxString& sPrefillName)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		return;
	}

	AttributeCreationForm* pAttrForm = new AttributeCreationForm(pPanel);
	if (!sPrefillName.IsEmpty())
	{
		pAttrForm->SetInputAttrName(sPrefillName);
	}

	if (pAttrForm->ShowModal() == wxID_OK)
	{
		PTag pAttrName = CreateTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			attrValues.push_back(
				CreateTag(pAttrForm->GetInputAttrValueAtIndex(i).ToStdString())
			);
		}

		PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
		pFile->addAttribute(pNewAttribute);
		TagManager::instance().SaveFileAttributesToDatabase(pFile);
		// TODO: would be nice to bundle this with tagmanager calls so that places like this doesn't have to remember to do it.
		HistoryManager::instance().RecordAttributeAddedToFile(pFile, pNewAttribute);
		pPanel->PopulateAttributes(pFile);
	}

	pAttrForm->Destroy();
}

void FileAttributesPanelController::HandleDeleteAttribute(int nSelection)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	// TODO: should create a model to hold the file.
	PFile pFile = pPanel->GetSelectedFile();
	if (NULL == pFile)
	{
		wxLogError("There is no selected file - cannot remove an attribute.");
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		wxLogWarning("%s", Localization::instance().GetString(STRING_ID::STR_SELECT_ATTR_TO_REMOVE));
		return;
	}

	const std::vector<PAttr>& attrs = pFile->getAttributes();
	if (nSelection < 0 || nSelection >= (int)attrs.size())
	{
		wxLogError("Attribute selection is out of range.");
		return;
	}

	PAttr pAttr = attrs.at(nSelection);
	if (NULL == pAttr)
	{
		wxLogError("Attribute is NULL at selected index.");
		return;
	}

	pFile->removeAttribute(pAttr);
	if (!TagManager::instance().RemoveFileAttributeFromDatabase(pFile, pAttr))
	{
		wxLogError(
			"Attribute was removed from the file in memory, but removing it from the database failed."
		);
	}
	HistoryManager::instance().RecordAttributeRemovedFromFile(pFile, pAttr);
	pPanel->PopulateAttributes(pFile);
}

wxArrayString FileAttributesPanelController::BuildAttrAutocompleteOptions() const
{
	wxArrayString options;
	const std::vector<PAttr>& rAttrs = TagManager::instance().attributes();
	for (size_t i = 0; i < rAttrs.size(); i++)
	{
		const PAttr pAttr = rAttrs.at(i);
		if (NULL != pAttr && NULL != pAttr->getName())
		{
			options.Add(pAttr->getName()->getName());
		}
	}
	return options;
}
