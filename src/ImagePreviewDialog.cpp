#include "ImagePreviewDialog.h"

#include "ImageViewer.h"
#include "Theme.h"

#include <wx/sizer.h>

namespace {

const int kDialogInsetPx = 24;
const int kImagePaddingPx = 16;
const int kMinDialogSizePx = 200;

wxSize DialogSizeForParent(wxWindow* pParent)
{
	if (NULL == pParent)
	{
		return wxSize(640, 480);
	}

	const wxSize parentClient = pParent->GetClientSize();
	int nWidth = parentClient.x - 2 * kDialogInsetPx;
	int nHeight = parentClient.y - 2 * kDialogInsetPx;
	if (nWidth < kMinDialogSizePx)
	{
		nWidth = kMinDialogSizePx;
	}
	if (nHeight < kMinDialogSizePx)
	{
		nHeight = kMinDialogSizePx;
	}
	
	return wxSize(nWidth, nHeight);
}

} /* anonymous namespace */

ImagePreviewDialog::ImagePreviewDialog(wxWindow* pParent, PFile pFile)
	: wxDialog(
		pParent,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		DialogSizeForParent(pParent),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_pImageViewer(NULL)
{
	SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

	m_pImageViewer = new ImageViewer(this);
	if (NULL != pFile)
	{
		m_pImageViewer->SetFile(pFile);
		m_pImageViewer->SetImage(
			wxString::FromUTF8(pFile->GetFilePath().c_str()),
			wxBITMAP_TYPE_ANY);
	}

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	pRoot->Add(m_pImageViewer, 1, wxEXPAND | wxALL, kImagePaddingPx);
	SetSizer(pRoot);

	Bind(wxEVT_CHAR_HOOK, &ImagePreviewDialog::OnCharHook, this);
	Bind(wxEVT_LEFT_UP, &ImagePreviewDialog::OnDismiss, this);
	if (NULL != m_pImageViewer)
	{
		m_pImageViewer->Bind(wxEVT_LEFT_UP, &ImagePreviewDialog::OnDismiss, this);
	}

	CentreOnParent();
}

void ImagePreviewDialog::OnCharHook(wxKeyEvent& rEvent)
{
	if (WXK_ESCAPE == rEvent.GetKeyCode())
	{
		EndModal(wxID_CANCEL);
		return;
	}
	rEvent.Skip();
}

void ImagePreviewDialog::OnDismiss(wxMouseEvent& /*rEvent*/)
{
	EndModal(wxID_CANCEL);
}
