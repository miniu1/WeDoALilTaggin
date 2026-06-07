#include "FileViewerView.h"

#include "FileViewerViewController.h"
#include "EntityJson.h"
#include "ImageViewer.h"

#include <wx/button.h>
#include <wx/font.h>
#include <wx/sizer.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

FileViewerView::FileViewerView(wxWindow* pParent, PFile pFile)
	: Base(pParent, wxID_ANY),
	  m_pFile(pFile),
	  m_pImage(NULL),
	  m_pJsonText(NULL),
	  m_pOkBtn(NULL)
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	/* ---------------- Content row: image | JSON ---------------- */
	wxBoxSizer* const pContentSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pImage = new ImageViewer(this);
	pContentSizer->Add(m_pImage, 1, wxEXPAND | wxALL, 5);

	m_pJsonText = new wxTextCtrl(
		this, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pJsonText->SetFont(
		wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	pContentSizer->Add(m_pJsonText, 1, wxEXPAND | wxALL, 5);

	pRootSizer->Add(pContentSizer, 1, wxEXPAND);

	/* ---------------- OK (bottom-right) ---------------- */
	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();
	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT | wxALL, 5);

	SetSizer(pRootSizer);
	Layout();

	m_pOkBtn->Bind(wxEVT_BUTTON, &FileViewerView::OnOkClicked, this);

	UpdateContent();

	FileViewerViewController* const pController =
		new FileViewerViewController(this);
	SetController(pController);
	pController->Init();
}

void FileViewerView::Activate(const ViewArgs* pArgs)
{
	const FileViewerArgs* const pFileArgs =
		dynamic_cast<const FileViewerArgs*>(pArgs);
	if (NULL != pFileArgs)
	{
		SetFile(pFileArgs->pFile);
	}
	BaseView::Activate(pArgs);
}

void FileViewerView::SetFile(PFile pFile)
{
	m_pFile = pFile;
	UpdateContent();
}

void FileViewerView::UpdateContent()
{
	/* JSON column. */
	if (NULL != m_pJsonText)
	{
		const std::string sJson = EntityJson::ToJson(m_pFile);
		m_pJsonText->SetValue(wxString::FromUTF8(sJson.c_str()));
	}

	/* Image column. */
	if (NULL != m_pImage)
	{
		m_pImage->SetFile(m_pFile);
		if (NULL != m_pFile)
		{
			/* wxBITMAP_TYPE_ANY lets wxWidgets sniff the format from the
			   file contents (same as the catalog thumbnails do). */
			m_pImage->SetImage(
				wxString::FromUTF8(m_pFile->GetFilePath().c_str()),
				wxBITMAP_TYPE_ANY);
		}
		m_pImage->Refresh();
	}
}

void FileViewerView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnDismiss)
	{
		m_fnOnDismiss();
	}
	else
	{
		Deactivate();
	}
}
