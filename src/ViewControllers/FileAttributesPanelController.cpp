#include "FileAttributesPanelController.h"

#include <wx/wx.h>

#include <set>
#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "FileAttributesPanel.h"
#include "File.h"
#include "Tag.h"
#include "TagManager.h"
#include "UiHelpers.h"

namespace {

/* Split "name:value" on the first colon; trims whitespace around both parts. */
static void ParseAttrNameValue(
	const wxString& sInput,
	wxString&       rName,
	wxString&       rValue)
{
	rName = sInput;
	rValue.Clear();

	const int nColon = sInput.Find(':');
	if (wxNOT_FOUND == nColon)
	{
		rName.Trim(true);
		rName.Trim(false);
		return;
	}

	rName = sInput.Left(nColon);
	rValue = sInput.Mid(nColon + 1);
	rName.Trim(true);
	rName.Trim(false);
	rValue.Trim(true);
	rValue.Trim(false);
}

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
		wxLogError("There is no selected file - cannot add an attribute.");
		return;
	}

	pPanel->ClearQuickInput();

	/* Exact full "name : value" match -> attach that specific attribute;
	   otherwise open the creation form prefilled from a "name:value" parse. */
	PAttr pExisting = ResolveAttributeByDisplay(sTrimmed);
	if (NULL != pExisting)
	{
		AddExistingAttributeToFile(pExisting);
	}
	else
	{
		wxString sName;
		wxString sValue;
		ParseAttrNameValue(sTrimmed, sName, sValue);
		AddAttributeViaForm(sName, sValue);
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
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		if (NULL != rFiles[f])
		{
			Models()->Tags().AddAttributeToFile(rFiles[f], pAttr);
		}
	}
	pPanel->PopulateAttributes(rFiles);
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
		PTag pAttrName = Models()->Tags().ResolveOrCreateTag(
			pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			attrValues.push_back(
				Models()->Tags().ResolveOrCreateTag(
					pAttrForm->GetInputAttrValueAtIndex(i).ToStdString())
			);
		}

		PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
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
		wxLogError("There is no selected file - cannot remove an attribute.");
		return;
	}
	if (wxNOT_FOUND == nSelection)
	{
		wxLogWarning("%s", Tr(STRING_ID::STR_SELECT_ATTR_TO_REMOVE));
		return;
	}

	const wxString sDisplay = pPanel->GetAttrsListString(nSelection);
	if (sDisplay.IsEmpty())
	{
		wxLogError("Attribute selection is out of range.");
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
			wxLogError(
				"Attribute was removed from the file in memory, but removing it from the database failed."
			);
		}
	}
	pPanel->PopulateAttributes(rFiles);
}

wxString FileAttributesPanelController::FormatAttrDisplay(PAttr pAttr)
{
	if (NULL == pAttr || NULL == pAttr->getName())
	{
		return wxEmptyString;
	}

	wxString sDisplay = pAttr->getName()->getName() + " : ";
	const std::vector<PTag>& vals = pAttr->getVals();
	for (size_t i = 0; i < vals.size(); i++)
	{
		if (NULL != vals.at(i))
		{
			sDisplay += vals.at(i)->getName();
		}
		if (i + 1 < vals.size())
		{
			sDisplay += ", ";
		}
	}
	return sDisplay;
}

PAttr FileAttributesPanelController::ResolveAttributeByDisplay(
	const wxString& sDisplay) const
{
	const std::vector<PAttr>& rAttrs = Models()->Tags().AllAttributes();
	for (size_t i = 0; i < rAttrs.size(); i++)
	{
		const PAttr pAttr = rAttrs.at(i);
		if (NULL != pAttr && FormatAttrDisplay(pAttr) == sDisplay)
		{
			return pAttr;
		}
	}
	return NULL;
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
