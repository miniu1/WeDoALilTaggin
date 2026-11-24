#ifndef MEDIA_PLACEHOLDER_PAINTER_H
#define MEDIA_PLACEHOLDER_PAINTER_H

#include "Media/MediaFileType.h"

#include <wx/colour.h>
#include <wx/dc.h>
#include <wx/gdicmn.h>
#include <wx/string.h>

/* ========================================================================= */
/* ======================== MediaPlaceholderPainter ======================== */
/* ========================================================================= */
/* Draws the stand-in for a file that has no thumbnail image: a vector glyph
   chosen per EMediaKind (table in the .cpp; kinds without their own glyph
   get the generic document glyph) with a caption underneath. */
/* ========================================================================= */
namespace MediaPlaceholderPainter
{
	void Paint(
		wxDC&           rDc,
		const wxRect&   rBounds,
		EMediaKind      eKind,
		const wxColour& rColour,
		const wxString& sCaption);
}

#endif
