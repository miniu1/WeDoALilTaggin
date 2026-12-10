#include "MediaPreviewDialog.h"

#include "MediaPlayerPanel.h"
#include "UiLayout.h"

#include <wx/sizer.h>

namespace {

const int MEDIA_PREVIEW_DEFAULT_WIDTH_PX  = 720;
const int MEDIA_PREVIEW_DEFAULT_HEIGHT_PX = 480;

wxSize DialogSizeForParent(wxWindow* pParent)
{
	if (NULL == pParent)
	{
		return wxSize(MEDIA_PREVIEW_DEFAULT_WIDTH_PX, MEDIA_PREVIEW_DEFAULT_HEIGHT_PX);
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

MediaPreviewDialog::MediaPreviewDialog(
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
	  m_pPlayer(NULL)
{
	m_pPlayer = new MediaPlayerPanel(this);
	m_pPlayer->FinishInit(NULL);
	m_pPlayer->SetMedia(pFile, rThumbnail);
	BuildLayout();
}

void MediaPreviewDialog::BuildLayout()
{
	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	pRoot->Add(m_pPlayer, 1, wxEXPAND | wxALL, UI_IMAGE_PADDING_PX);
	SetSizer(pRoot);

	Bind(wxEVT_CHAR_HOOK, &MediaPreviewDialog::OnCharHook, this);
	CentreOnParent();
}

void MediaPreviewDialog::OnCharHook(wxKeyEvent& rEvent)
{
	if (WXK_ESCAPE == rEvent.GetKeyCode())
	{
		EndModal(wxID_CANCEL);
		return;
	}
	rEvent.Skip();
}
