#include "MediaPlaceholderPainter.h"

#include "UiLayout.h"

#include <wx/control.h>
#include <wx/dcgraph.h>
#include <wx/graphics.h>

#include <algorithm>
#include <memory>

namespace {

/* Glyph geometry is expressed in a unit square [0,1] x [0,1] (y down) and
   scaled into the glyph box at paint time. */

/* ---- Audio: two beamed eighth notes ---- */
const double kNoteHeadRadiusX   = 0.14;
const double kNoteHeadRadiusY   = 0.10;
const double kNoteLeftHeadX     = 0.28;
const double kNoteLeftHeadY     = 0.80;
const double kNoteRightHeadX    = 0.74;
const double kNoteRightHeadY    = 0.70;
const double kNoteStemWidth     = 0.06;
const double kNoteLeftStemTopY  = 0.20;
const double kNoteRightStemTopY = 0.10;
const double kNoteBeamThickness = 0.12;

/* ---- Video: film-strip frame with sprocket holes ---- */
const double kFilmLeft          = 0.12;
const double kFilmRight         = 0.88;
const double kFilmTop           = 0.18;
const double kFilmBottom        = 0.82;
const double kFilmHoleInsetX    = 0.04;
const double kFilmHoleW         = 0.08;
const double kFilmHoleH         = 0.10;
const double kFilmHoleGap       = 0.16;
const double kFilmHoleStartY    = 0.28;
const int    kFilmHoleCount     = 3;
const double kFilmWindowInset   = 0.14;

/* ---- Generic document: page with a folded corner and text lines ---- */
const double kDocLeft         = 0.18;
const double kDocRight        = 0.82;
const double kDocTop          = 0.04;
const double kDocBottom       = 0.96;
const double kDocFold         = 0.22;
const double kDocStrokeWidth  = 0.05;
const double kDocLineLeft     = 0.30;
const double kDocLineRight    = 0.70;
const double kDocFirstLineY   = 0.42;
const double kDocLineSpacing  = 0.14;
const int    kDocLineCount    = 4;

struct CGlyphBox
{
	double dX;
	double dY;
	double dSize;

	double X(double dUnit) const { return dX + dUnit * dSize; }
	double Y(double dUnit) const { return dY + dUnit * dSize; }
	double L(double dUnit) const { return dUnit * dSize; }
};

typedef void (*GlyphPainterFn)(wxGraphicsContext& rGc, const CGlyphBox& rBox, const wxColour& rColour);

void PaintAudioGlyph(wxGraphicsContext& rGc, const CGlyphBox& rBox, const wxColour& rColour)
{
	rGc.SetPen(*wxTRANSPARENT_PEN);
	rGc.SetBrush(wxBrush(rColour));

	rGc.DrawEllipse(
		rBox.X(kNoteLeftHeadX - kNoteHeadRadiusX),
		rBox.Y(kNoteLeftHeadY - kNoteHeadRadiusY),
		rBox.L(2.0 * kNoteHeadRadiusX),
		rBox.L(2.0 * kNoteHeadRadiusY));
	rGc.DrawEllipse(
		rBox.X(kNoteRightHeadX - kNoteHeadRadiusX),
		rBox.Y(kNoteRightHeadY - kNoteHeadRadiusY),
		rBox.L(2.0 * kNoteHeadRadiusX),
		rBox.L(2.0 * kNoteHeadRadiusY));

	const double dLeftStemX  = kNoteLeftHeadX + kNoteHeadRadiusX - kNoteStemWidth;
	const double dRightStemX = kNoteRightHeadX + kNoteHeadRadiusX - kNoteStemWidth;
	rGc.DrawRectangle(
		rBox.X(dLeftStemX),
		rBox.Y(kNoteLeftStemTopY),
		rBox.L(kNoteStemWidth),
		rBox.L(kNoteLeftHeadY - kNoteLeftStemTopY));
	rGc.DrawRectangle(
		rBox.X(dRightStemX),
		rBox.Y(kNoteRightStemTopY),
		rBox.L(kNoteStemWidth),
		rBox.L(kNoteRightHeadY - kNoteRightStemTopY));

	wxGraphicsPath beam = rGc.CreatePath();
	beam.MoveToPoint(rBox.X(dLeftStemX), rBox.Y(kNoteLeftStemTopY));
	beam.AddLineToPoint(rBox.X(dRightStemX + kNoteStemWidth), rBox.Y(kNoteRightStemTopY));
	beam.AddLineToPoint(rBox.X(dRightStemX + kNoteStemWidth), rBox.Y(kNoteRightStemTopY + kNoteBeamThickness));
	beam.AddLineToPoint(rBox.X(dLeftStemX), rBox.Y(kNoteLeftStemTopY + kNoteBeamThickness));
	beam.CloseSubpath();
	rGc.FillPath(beam);
}

void PaintVideoGlyph(wxGraphicsContext& rGc, const CGlyphBox& rBox, const wxColour& rColour)
{
	const double dStroke = std::max(1.0, rBox.L(0.05));
	rGc.SetPen(rGc.CreatePen(wxGraphicsPenInfo(rColour).Width(dStroke)));
	rGc.SetBrush(*wxTRANSPARENT_BRUSH);

	rGc.DrawRectangle(
		rBox.X(kFilmLeft),
		rBox.Y(kFilmTop),
		rBox.L(kFilmRight - kFilmLeft),
		rBox.L(kFilmBottom - kFilmTop));

	rGc.DrawRectangle(
		rBox.X(kFilmLeft + kFilmWindowInset),
		rBox.Y(kFilmTop + kFilmWindowInset),
		rBox.L(kFilmRight - kFilmLeft - 2.0 * kFilmWindowInset),
		rBox.L(kFilmBottom - kFilmTop - 2.0 * kFilmWindowInset));

	rGc.SetPen(*wxTRANSPARENT_PEN);
	rGc.SetBrush(wxBrush(rColour));
	for (int i = 0; i < kFilmHoleCount; ++i)
	{
		const double dY = kFilmHoleStartY + static_cast<double>(i) * kFilmHoleGap;
		rGc.DrawRectangle(
			rBox.X(kFilmLeft - kFilmHoleInsetX),
			rBox.Y(dY),
			rBox.L(kFilmHoleW),
			rBox.L(kFilmHoleH));
		rGc.DrawRectangle(
			rBox.X(kFilmRight - kFilmHoleW + kFilmHoleInsetX),
			rBox.Y(dY),
			rBox.L(kFilmHoleW),
			rBox.L(kFilmHoleH));
	}
}

void PaintDocumentGlyph(wxGraphicsContext& rGc, const CGlyphBox& rBox, const wxColour& rColour)
{
	const double dStroke = std::max(1.0, rBox.L(kDocStrokeWidth));
	rGc.SetPen(rGc.CreatePen(wxGraphicsPenInfo(rColour).Width(dStroke)));
	rGc.SetBrush(*wxTRANSPARENT_BRUSH);

	wxGraphicsPath page = rGc.CreatePath();
	page.MoveToPoint(rBox.X(kDocLeft), rBox.Y(kDocTop));
	page.AddLineToPoint(rBox.X(kDocRight - kDocFold), rBox.Y(kDocTop));
	page.AddLineToPoint(rBox.X(kDocRight), rBox.Y(kDocTop + kDocFold));
	page.AddLineToPoint(rBox.X(kDocRight), rBox.Y(kDocBottom));
	page.AddLineToPoint(rBox.X(kDocLeft), rBox.Y(kDocBottom));
	page.CloseSubpath();
	rGc.StrokePath(page);

	wxGraphicsPath fold = rGc.CreatePath();
	fold.MoveToPoint(rBox.X(kDocRight - kDocFold), rBox.Y(kDocTop));
	fold.AddLineToPoint(rBox.X(kDocRight - kDocFold), rBox.Y(kDocTop + kDocFold));
	fold.AddLineToPoint(rBox.X(kDocRight), rBox.Y(kDocTop + kDocFold));
	rGc.StrokePath(fold);

	for (int i = 0; i < kDocLineCount; ++i)
	{
		const double dLineY = kDocFirstLineY + static_cast<double>(i) * kDocLineSpacing;
		rGc.StrokeLine(
			rBox.X(kDocLineLeft), rBox.Y(dLineY),
			rBox.X(kDocLineRight), rBox.Y(dLineY));
	}
}

struct CGlyphEntry
{
	EMediaKind     eKind;
	GlyphPainterFn fnPaint;
};

const CGlyphEntry kGlyphs[] = {
	{ EMediaKind::Audio,    PaintAudioGlyph },
	{ EMediaKind::Video,    PaintVideoGlyph },
	{ EMediaKind::Document, PaintDocumentGlyph },
};

GlyphPainterFn GlyphFor(EMediaKind eKind)
{
	GlyphPainterFn fnPaint = PaintDocumentGlyph;
	for (size_t i = 0; i < sizeof(kGlyphs) / sizeof(kGlyphs[0]); ++i)
	{
		if (kGlyphs[i].eKind == eKind)
		{
			fnPaint = kGlyphs[i].fnPaint;
			break;
		}
	}
	return fnPaint;
}

} /* anonymous namespace */

namespace MediaPlaceholderPainter
{

void Paint(
	wxDC&           rDc,
	const wxRect&   rBounds,
	EMediaKind      eKind,
	const wxColour& rColour,
	const wxString& sCaption)
{
	wxRect Inner(rBounds);
	Inner.Deflate(UI_PLACEHOLDER_INSET_PX);
	if (Inner.width > 0 && Inner.height > 0)
	{
		const int nCaptionH = sCaption.empty()
			? 0
			: rDc.GetCharHeight() + UI_PLACEHOLDER_CAPTION_GAP_PX;
		const int nShorter = std::min(Inner.width, Inner.height - nCaptionH);
		const double dGlyph = static_cast<double>(nShorter) * UI_PLACEHOLDER_GLYPH_RATIO;
		const double dBlockH = dGlyph + static_cast<double>(nCaptionH);

		CGlyphBox box;
		box.dSize = dGlyph;
		box.dX = static_cast<double>(Inner.x) + (static_cast<double>(Inner.width) - dGlyph) / 2.0;
		box.dY = static_cast<double>(Inner.y) + (static_cast<double>(Inner.height) - dBlockH) / 2.0;

		if (dGlyph > 0.0)
		{
			std::unique_ptr<wxGraphicsContext> pGc(wxGraphicsContext::CreateFromUnknownDC(rDc));
			if (pGc)
			{
				pGc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
				GlyphFor(eKind)(*pGc, box, rColour);
			}
		}

		if (!sCaption.empty())
		{
			const wxString sShown =
				wxControl::Ellipsize(sCaption, rDc, wxELLIPSIZE_MIDDLE, Inner.width);
			const wxSize TextSize = rDc.GetTextExtent(sShown);
			rDc.SetTextForeground(rColour);
			rDc.DrawText(
				sShown,
				Inner.x + (Inner.width - TextSize.x) / 2,
				static_cast<int>(box.dY + dGlyph) + UI_PLACEHOLDER_CAPTION_GAP_PX);
		}
	}
}

void PaintKindBadge(
	wxDC&           rDc,
	const wxRect&   rTileBounds,
	EMediaKind      eKind,
	const wxColour& rFg,
	const wxColour& rBg)
{
	if ((EMediaKind::Image == eKind) || (EMediaKind::Unknown == eKind))
	{
		return;
	}
	if ((rTileBounds.width < UI_THUMB_KIND_BADGE_SIZE_PX)
		|| (rTileBounds.height < UI_THUMB_KIND_BADGE_SIZE_PX))
	{
		return;
	}

	const int nSize = UI_THUMB_KIND_BADGE_SIZE_PX;
	const int nX =
		rTileBounds.GetRight() - nSize - UI_THUMB_KIND_BADGE_MARGIN_PX + 1;
	const int nY =
		rTileBounds.GetBottom() - nSize - UI_THUMB_KIND_BADGE_MARGIN_PX + 1;
	const wxRect BadgeRect(nX, nY, nSize, nSize);

	wxColour Bg = rBg;
	if (!Bg.IsOk())
	{
		Bg = wxColour(0, 0, 0, UI_THUMB_KIND_BADGE_BG_ALPHA);
	}
	else if (Bg.Alpha() == wxALPHA_OPAQUE)
	{
		Bg = wxColour(Bg.Red(), Bg.Green(), Bg.Blue(), UI_THUMB_KIND_BADGE_BG_ALPHA);
	}

	rDc.SetPen(*wxTRANSPARENT_PEN);
	rDc.SetBrush(wxBrush(Bg));
	rDc.DrawRoundedRectangle(
		BadgeRect,
		static_cast<double>(UI_THUMB_KIND_BADGE_PAD_PX));

	wxRect GlyphRect = BadgeRect;
	GlyphRect.Deflate(UI_THUMB_KIND_BADGE_PAD_PX);
	if ((GlyphRect.width > 0) && (GlyphRect.height > 0))
	{
		std::unique_ptr<wxGraphicsContext> pGc(wxGraphicsContext::CreateFromUnknownDC(rDc));
		if (pGc)
		{
			pGc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
			CGlyphBox box;
			box.dSize = static_cast<double>(std::min(GlyphRect.width, GlyphRect.height));
			box.dX = static_cast<double>(GlyphRect.x)
				+ (static_cast<double>(GlyphRect.width) - box.dSize) / 2.0;
			box.dY = static_cast<double>(GlyphRect.y)
				+ (static_cast<double>(GlyphRect.height) - box.dSize) / 2.0;
			GlyphFor(eKind)(*pGc, box, rFg);
		}
	}
}

} /* namespace MediaPlaceholderPainter */
