#ifndef AUDIO_COVER_ART_H
#define AUDIO_COVER_ART_H

#include <string>
#include <vector>

/* ========================================================================= */
/* ============================= AudioCoverArt ============================= */
/* ========================================================================= */
/* Embedded cover-art extraction via TagLib's unified "PICTURE" complex
   property (ID3v2 APIC, FLAC / Ogg pictures, MP4 covr, ASF, APE).
   Returns the raw encoded image bytes (PNG / JPEG / ...); decoding is left to
   the caller. No wxWidgets dependency. */
/* ========================================================================= */
namespace AudioCoverArt
{
	/* True and fills rOutBytes when sUtf8Path has an embedded picture. Prefers
	   the "Front Cover" picture, otherwise the first one. False (rOutBytes
	   cleared) when the file is missing, unreadable, or has no picture. */
	bool ExtractAudioCoverArt(
		const std::string&          sUtf8Path,
		std::vector<unsigned char>& rOutBytes);
}

#endif
