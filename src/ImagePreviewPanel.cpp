#include "ImagePreviewPanel.h"

#include "ImagePreviewViewer.h"
#include "Theme.h"

#include <wx/sizer.h>

BEGIN_EVENT_TABLE(ImagePreviewPanel, wxPanel)
	EVT_SHOW(ImagePreviewPanel::OnShow)
END_EVENT_TABLE()

ImagePreviewPanel::ImagePreviewPanel(wxWindow* pParent)
	: wxPanel(pParent, wxID_ANY),
	  m_pImageViewer(NULL),
	  m_pFile(NULL)
{
	const wxColour cBg = Theme::instance().Get(ColorRole::WindowBg);
	SetBackgroundColour(cBg);

	m_pImageViewer = new ImagePreviewViewer(this);
	m_pImageViewer->SetBackgroundColour(cBg);

	wxBoxSizer* const pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(m_pImageViewer, 1, wxEXPAND);
	SetSizer(pSizer);
}

ImageViewer* ImagePreviewPanel::GetImageViewer() const
{
	return m_pImageViewer;
}

void ImagePreviewPanel::SetOnMaximize(ActionCallback fn)
{
	m_fnOnMaximize = std::move(fn);
	if (NULL != m_pImageViewer)
	{
		m_pImageViewer->SetOnMaximize(m_fnOnMaximize);
	}
}

void ImagePreviewPanel::SetFile(PFile pFile)
{
	m_pFile = pFile;
	if (NULL == m_pImageViewer)
	{
		return;
	}

	m_pImageViewer->SetFile(pFile);
	if (NULL != pFile)
	{
		m_pImageViewer->SetImage(
			wxString::FromUTF8(pFile->GetFilePath().c_str()),
			wxBITMAP_TYPE_ANY);
	}
	SyncViewerLayout();
}

void ImagePreviewPanel::SyncViewerLayout()
{
	Layout();
	if (NULL != m_pImageViewer)
	{
		m_pImageViewer->Refresh();
	}
}

void ImagePreviewPanel::OnShow(wxShowEvent& rEvent)
{
	if (rEvent.IsShown())
	{
		SyncViewerLayout();
	}
	rEvent.Skip();
}
