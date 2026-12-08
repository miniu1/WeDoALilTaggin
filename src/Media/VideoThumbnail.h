#ifndef VIDEO_THUMBNAIL_H
#define VIDEO_THUMBNAIL_H

#include <string>
#include <vector>

/* ========================================================================= */
/* ============================= VideoThumbnail ============================ */
/* ========================================================================= */
/* Still-frame extraction for catalog / preview tiles. On Windows uses the
   Shell item image factory (Explorer-style video poster / frame). Fail soft:
   returns false when the path is empty, the item cannot be opened, or no
   usable bitmap is produced. No wxWidgets dependency. */
/* ========================================================================= */
namespace VideoThumbnail
{

/* Max edge for Shell GetImage requests (square fit box). */
const int kDefaultMaxEdgePx = 512;

/* True when rOutRgb is filled with tightly packed top-down RGB8 pixels and
   *pnOutWidth / *pnOutHeight are set (> 0). False clears rOutRgb. */
bool ExtractShellThumbnailRgb(
	const std::string&          sUtf8Path,
	int                         nMaxEdgePx,
	std::vector<unsigned char>& rOutRgb,
	int*                        pnOutWidth,
	int*                        pnOutHeight);

} /* namespace VideoThumbnail */

#endif
