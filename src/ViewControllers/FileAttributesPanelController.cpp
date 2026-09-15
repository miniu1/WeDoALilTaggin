#include "FileAttributesPanelController.h"

#include <wx/wx.h>

#include <set>
#include <string>
#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "AttributeQuickInput.h"
#include "FileAttributesPanel.h"
#include "File.h"
#include "QuickInputHelper.h"
#include "Tag.h"
#include "DomainObjectBuilders.h"
#include "logging/Logging.h"

namespace {

static PAttr FindAttributeOnFile(PFile pFile, const wxString& sDisplay)
{
	if (NULL == pFile)
	{
		return NULL;
	}
	const std::vector<PAttr>& rAttrs = pFile->getAttributes();
	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		if (NULL != rAttrs[i]
			&& FileAttributesPanelController::FormatAttrDisplay(rAttrs[i]) == sDisplay)
		{
			return rAttrs[i];
		}
	}
	return NULL;
}

} /* anonymous namespace */

FileAttributesPanelController::FileAttributesPanelController(
	FileAttributesPanel* pPanel,
	IModelProvider*      pModels)
	: Base(pPanel, pModels)
{
}

void FileAttributesPanelController::HandleAddAttrViaForm()
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel || pPanel->GetSelectedFiles().empty())
	{
		return;
	}
	AddAttributeViaForm(wxEmptyString);
}

void FileAttributesPanelController::HandleQuickInputSubmit(const wxString& sAttrInput)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}

	wxString sTrimmed = sAttrInput;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}
	if (pPanel->GetSelectedFiles().empty())
	{
		LOGERR("There is no selected file - cannot add an attribute.");
		return;
	}

	pPanel->ClearQuickInput();

	AttributeQuickInput parsed;
	const bool bParsed = AttributeQuickInputParse::Parse(
		sTrimmed.ToStdString(),
		parsed
	);

	if (bParsed)
	{
		Attr* const pAttr = QuickInputHelper::ResolveAttributeByQuickInput(
			Models(),
			parsed
		);
		if (NULL != pAttr)
		{
			AddExistingAttributeToFile(pAttr);
		}
		else if (AttributeQuickInputParse::IsComplete(parsed))
		{
			AddNewAttributeFromQuickInput(parsed);
		}
		else
		{
			/* Name-only ("hair_color") or colon with no value ("hair_color:"). Open the form so the user can enter values. */
			wxString sName = wxString(parsed.sName.c_str(), wxConvUTF8);
			AddAttributeViaForm(sName, wxEmptyString);
		}
	}
	else
	{
		/* Name-only ("hair_color") or colon with no value ("hair_color:",
		   "hair_color:   "): open the form so the user can enter values. */
		wxString sName = sTrimmed;
		AddAttributeViaForm(sName, wxEmptyString);
	}
}

void FileAttributesPanelController::AddExistingAttributeToFile(PAttr pAttr)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel || NULL == pAttr)
	{
		return;
	}
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	const wxString sDisplay = FormatAttrDisplay(pAttr);
	bool bAnyAdded = false;
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		if (NULL == rFiles[f])
		{
			continue;
		}
		if (NULL != FindAttributeOnFile(rFiles[f], sDisplay))
		{
			continue;
		}
		if (Models()->Tags().AddAttributeToFile(rFiles[f], pAttr))
		{
			bAnyAdded = true;
		}
	}

	if (!bAnyAdded && rFiles.size() == 1u)
	{
		LOGWARN("%s", Tr(STRING_ID::STR_ATTR_ALREADY_ON_FILE).ToStdString().c_str());
	}
	if (bAnyAdded)
	{
		pPanel->PopulateAttributes(rFiles);
	}
}

void FileAttributesPanelController::AddNewAttributeFromQuickInput(
	const AttributeQuickInput& rInput)
{
	PAttr const pExisting = QuickInputHelper::ResolveAttributeByQuickInput(
		Models(), rInput);
	if (NULL != pExisting)
	{
		AddExistingAttributeToFile(pExisting);
	}
	else
	{
		PAttr const pNewAttribute = MakeAttribute(rInput.sName, rInput.values);
		if (NULL != pNewAttribute)
		{
			AddExistingAttributeToFile(pNewAttribute);
		}
	}
}

void FileAttributesPanelController::AddAttributeViaForm(
	const wxString& sPrefillName,
	const wxString& sPrefillValue)
{
	FileAttributesPanel* const pPanel = GetView();
	if (NULL == pPanel)
	{
		return;
	}
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		return;
	}

	AttributeCreationForm* pAttrForm = new AttributeCreationForm(pPanel, Models());
	if (!sPrefillName.IsEmpty())
	{
		pAttrForm->SetInputAttrName(sPrefillName);
	}
	if (!sPrefillValue.IsEmpty())
	{
		pAttrForm->SetInputAttrValue(sPrefillValue);
	}

	if (pAttrForm->ShowModal() == wxID_OK)
	{
		PTag pAttrName = MakeTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			PTag const pVal = MakeTag(
				pAttrForm->GetInputAttrValueAtIndex(i).ToStdString());
			if (NULL != pVal)
			{
				attrValues.push_back(pVal);
			}
		}

		PAttr pNewAttribute = MakeAttribute(pAttrName, attrValues);
		for (size_t f = 0; f < rFiles.size(); ++f)
		{
			if (NULL != rFiles[f])
			{
				Models()->Tags().AddAttributeToFile(rFiles[f], pNewAttribute);
			}
		}
		pPanel->PopulateAttributes(rFiles);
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
	const std::vector<PFile>& rFiles = pPanel->GetSelectedFiles();
	if (rFiles.empty())
	{
		LOGERR("There is no selected file - cannot remove an attribute.");
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		LOGWARN("%s", Tr(STRING_ID::STR_SELECT_ATTR_TO_REMOVE).ToStdString().c_str());
		return;
	}

	const wxString sDisplay = pPanel->GetAttrsListString(nSelection);
	if (sDisplay.IsEmpty())
	{
		LOGERR("Attribute selection is out of range.");
		return;
	}

	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PAttr pAttr = FindAttributeOnFile(rFiles[f], sDisplay);
		if (NULL == pAttr)
		{
			continue;
		}
		if (!Models()->Tags().RemoveAttributeFromFile(rFiles[f], pAttr))
		{
			LOGERR(
				"Attribute was removed from the file in memory, but removing it from the database failed."
			);
		}
	}
	pPanel->PopulateAttributes(rFiles);
}

wxString FileAttributesPanelController::FormatAttrDisplay(PAttr pAttr)
{
	return wxString(QuickInputHelper::FormatAttrDisplay(pAttr).c_str(), wxConvUTF8);
}

wxArrayString FileAttributesPanelController::BuildAttrAutocompleteOptions() const
{
	wxArrayString options;
	std::set<wxString> seen;

	const std::vector<PAttr>& rAttrs = Models()->Tags().AllAttributes();
	for (size_t i = 0; i < rAttrs.size(); i++)
	{
		const wxString sDisplay = FormatAttrDisplay(rAttrs.at(i));
		if (!sDisplay.IsEmpty() && seen.insert(sDisplay).second)
		{
			options.Add(sDisplay);
		}
	}
	options.Sort();
	return options;
}
