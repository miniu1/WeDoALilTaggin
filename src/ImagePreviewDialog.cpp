#include "ImagePreviewDialog.h"

#include "ImageViewer.h"
#include "UiLayout.h"

#include <wx/sizer.h>

namespace {

const int IMAGE_PREVIEW_DEFAULT_WIDTH_PX  = 640;
const int IMAGE_PREVIEW_DEFAULT_HEIGHT_PX = 480;

wxSize DialogSizeForParent(wxWindow* pParent)
{
	if (NULL == pParent)
	{
		return wxSize(IMAGE_PREVIEW_DEFAULT_WIDTH_PX, IMAGE_PREVIEW_DEFAULT_HEIGHT_PX);
	}

	const wxSize parentClient = pParent->GetClientSize();
	int nWidth = parentClient.x - 2 * UI_WRAP_CLIENT_INSET_PX;
	int nHeight = parentClient.y - 2 * UI_WRAP_CLIENT_INSET_PX;
	if (nWidth < UI_MIN_DIALOG_SIZE_PX)
	{
		nWidth = UI_MIN_DIALOG_SIZE_PX;
	}
	if (nHeight < UI_MIN_DIALOG_SIZE_PX)
	{
		nHeight = UI_MIN_DIALOG_SIZE_PX;
	}

	return wxSize(nWidth, nHeight);
}

} /* anonymous namespace */

ImagePreviewDialog::ImagePreviewDialog(wxWindow* pParent, PFile pFile)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		DialogSizeForParent(pParent),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_pImageViewer(NULL)
{
	m_pImageViewer = new ImageViewer(this);
	m_pImageViewer->ApplyTheme();
	m_pImageViewer->SetInteractiveView(true);
	if (NULL != pFile)
	{
		m_pImageViewer->SetFile(pFile);
		m_pImageViewer->SetImage(
			wxString::FromUTF8(pFile->GetFilePath().c_str()),
			wxBITMAP_TYPE_ANY);
	}
	BuildLayout();
}

ImagePreviewDialog::ImagePreviewDialog(
	wxWindow*         pParent,
	PFile             pFile,
	const CThumbnail& rThumbnail)
	: ThemedDialog(
		pParent,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		DialogSizeForParent(pParent),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_pImageViewer(NULL)
{
	m_pImageViewer = new ImageViewer(this);
	m_pImageViewer->ApplyTheme();
	m_pImageViewer->SetInteractiveView(true);
	if (NULL != pFile)
	{
		m_pImageViewer->SetFile(pFile);
		m_pImageViewer->SetThumbnail(rThumbnail);
	}
	BuildLayout();
}

void ImagePreviewDialog::BuildLayout()
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	pRoot->Add(m_pImageViewer, 1, wxEXPAND | wxALL, UI_IMAGE_PADDING_PX);
	SetSizer(pRoot);

	Bind(wxEVT_CHAR_HOOK, &ImagePreviewDialog::OnCharHook, this);
	/* Click-outside dismiss stays on the dialog chrome only. The image viewer
	   uses left-drag for pan when interactive, so do not bind dismiss there. */
	Bind(wxEVT_LEFT_UP, &ImagePreviewDialog::OnDismiss, this);

	CentreOnParent();
}

void ImagePreviewDialog::OnCharHook(wxKeyEvent& rEvent)
{
	if (WXK_ESCAPE == rEvent.GetKeyCode())
	{
		EndModal(wxID_CANCEL);
		return;
	}
	if ((NULL != m_pImageViewer) && m_pImageViewer->IsInteractiveView())
	{
		const int nKey = rEvent.GetKeyCode();
		if (('0' == nKey) || (WXK_HOME == nKey) || ('F' == nKey) || ('f' == nKey))
		{
			m_pImageViewer->ResetViewTransform();
			m_pImageViewer->Refresh(false);
			return;
		}
	}
	rEvent.Skip();
}

void ImagePreviewDialog::OnDismiss(wxMouseEvent& /*rEvent*/)
{
	if ((NULL != m_pImageViewer) && m_pImageViewer->DidPanDrag())
	{
		return;
	}
	EndModal(wxID_CANCEL);
}
