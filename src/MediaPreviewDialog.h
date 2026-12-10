#ifndef MEDIA_PREVIEW_DIALOG_H
#define MEDIA_PREVIEW_DIALOG_H

#include "File.h"
#include "Models/Thumbnail.h"
#include "ThemedDialog.h"

class MediaPlayerPanel;

/* ========================================================================= */
/* ========================== MediaPreviewDialog =========================== */
/* ========================================================================= */
/* Modal expanded view of the embedded video/audio player. */
class MediaPreviewDialog : public ThemedDialog
{
public:
	MediaPreviewDialog(
		wxWindow*         pParent,
		PFile             pFile,
		const CThumbnail& rThumbnail);

private:
	void BuildLayout();
	void OnCharHook(wxKeyEvent& rEvent);

	MediaPlayerPanel* m_pPlayer;
};

#endif
