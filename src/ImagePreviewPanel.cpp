#include "ImagePreviewPanel.h"

#include "ImagePreviewViewer.h"
#include "Theme.h"
#include "ThemeWidgets.h"

#include <wx/sizer.h>

ImagePreviewPanel::ImagePreviewPanel(wxWindow* pParent)
	: BaseView(pParent, AppView::None),
	  m_pImageViewer(NULL),
	  m_pFile(NULL)
{
}

void ImagePreviewPanel::BuildWidgets()
{
	m_pImageViewer = new ImagePreviewViewer(this);

	wxBoxSizer* const pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(m_pImageViewer, 1, wxEXPAND);
	SetSizer(pSizer);

	Bind(wxEVT_SHOW, &ImagePreviewPanel::OnShow, this);
}

void ImagePreviewPanel::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::WindowBg));
	SetForegroundColour(theme.Get(ColorRole::Text));
	ThemeWidgets::ApplyToDescendants(this, theme);
	Refresh(false);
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

void ImagePreviewPanel::SetThumbnail(PFile pFile, const CThumbnail& rThumbnail)
{
	m_pFile = pFile;
	if (NULL != m_pImageViewer)
	{
		m_pImageViewer->SetFile(pFile);
		if (NULL != pFile)
		{
			m_pImageViewer->SetThumbnail(rThumbnail);
		}
		SyncViewerLayout();
	}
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
