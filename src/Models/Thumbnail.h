#ifndef THUMBNAIL_H
#define THUMBNAIL_H

#include "Media/MediaFileType.h"

#include <wx/image.h>

/* Display data for one catalog file: its media kind plus whatever still image
   a thumbnail provider produced (photo, embedded cover art, ...). An invalid
   Image means "no picture" and views fall back to a per-kind placeholder. */
struct CThumbnail
{
	EMediaKind eKind;
	wxImage    Image;

	CThumbnail()
		: eKind(EMediaKind::Unknown)
	{
	}
};

#endif
