#include "FileAttributesPanel.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "UiHelpers.h"
#include "UiIds.h"

BEGIN_EVENT_TABLE(FileAttributesPanel, wxPanel)
	EVT_SIZE(FileAttributesPanel::OnSize)
	EVT_BUTTON(GUI_ADD_ATTR_BUTTON_ID, FileAttributesPanel::OnAddAttrBtnClick)
END_EVENT_TABLE()

FileAttributesPanel::FileAttributesPanel(wxWindow* pParent) : BaseView(pParent)
{
	m_pAttrForm = NULL;

	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, "Attributes");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pAttrsList = new wxListBox(this, wxID_ANY);
	m_pAddAttrBtn = new wxButton(this, GUI_ADD_ATTR_BUTTON_ID, "Add Attribute");
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pAttrsList, 1, wxGROW);
	m_pSizer->Add(m_pAddAttrBtn);
	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
}

void FileAttributesPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileAttributesPanel::OnAddAttrBtnClick(wxCommandEvent& rEvent)
{
	if (NULL != m_pSelectedFile)
	{
		m_pAttrForm = new AttributeCreationForm(this);

		if (m_pAttrForm->ShowModal() == wxID_OK)
		{
			PTag pAttrName = CreateTag(m_pAttrForm->GetInputAttrName().ToStdString());
			std::vector<PTag> attrValues;

			for (int i = 0; i < m_pAttrForm->GetNumInputAttrValues(); i++)
			{
				attrValues.push_back(
					CreateTag(m_pAttrForm->GetInputAttrValueAtIndex(i).ToStdString())
				);
			}

			PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
			m_pSelectedFile->addAttribute(pNewAttribute);
			PopulateAttributes(m_pSelectedFile);
		}

		m_pAttrForm->Destroy();
		m_pAttrForm = NULL;
	}

	rEvent.Skip();
}

void FileAttributesPanel::PopulateAttributes(PFile pFile)
{
	m_pAttrsList->Clear();
	if (NULL == pFile)
	{
		return;
	}

	wxArrayString attrsArray;
	const std::vector<PAttr> attrs = pFile->getAttributes();
	wxString attrStr;
	PAttr attr;
	for (int i = 0; i < (int)attrs.size(); i++)
	{
		attr = attrs.at(i);
		attrStr = attr->getName()->getName() + " : ";
		for (int q = 0; q < (int)attr->getVals().size(); q++)
		{
			attrStr += attr->getVals().at(q)->getName();
			if (q != ((int)attr->getVals().size() - 1))
			{
				attrStr += ", ";
			}
		}
		attrsArray.Add(attrStr);
	}

	if (!attrsArray.IsEmpty())
	{
		m_pAttrsList->InsertItems(attrsArray, 0);
	}
}

void FileAttributesPanel::OnSize(wxSizeEvent& rEvent)
{
	Refresh();
	rEvent.Skip();
}
