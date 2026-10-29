#include "Media/AudioCoverArt.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace
{

int g_nFailures = 0;

typedef std::vector<unsigned char> Bytes;

/* ---- ID3v2.3 / MPEG layout constants ---- */
const unsigned char kId3VersionMajor    = 3;
const unsigned char kId3VersionRevision = 0;
const unsigned char kId3NoFlags         = 0;
const int           kSyncsafeBitsPerByte = 7;
const unsigned int  kSyncsafeByteMask    = 0x7F;
const int           kSizeFieldBytes      = 4;
const int           kBitsPerByte         = 8;
const unsigned int  kByteMask            = 0xFF;
const unsigned char kTextEncodingLatin1  = 0;
const unsigned char kPictureTypeOther    = 0x00;
const unsigned char kPictureTypeFront    = 0x03;

/* MPEG-1 Layer III, 128 kbit/s, 44.1 kHz, no padding, no CRC:
   frame length = 144 * 128000 / 44100 = 417 bytes. */
const unsigned char kMpegHeader[]  = { 0xFF, 0xFB, 0x90, 0x00 };
const size_t        kMpegFrameSize = 417;
const int           kMpegFrameCount = 8;

/* Any bytes work: TagLib stores picture data opaquely. */
const unsigned char kFrontCoverBytes[] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A, 0x01, 0x02 };
const unsigned char kOtherPictureBytes[] = { 0xFF, 0xD8, 0xFF, 0xE0, 0x10, 0x20 };

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void AppendString(Bytes& rOut, const std::string& sText, bool bNullTerminate)
{
	rOut.insert(rOut.end(), sText.begin(), sText.end());
	if (bNullTerminate)
	{
		rOut.push_back(0);
	}
}

void AppendBigEndian(Bytes& rOut, unsigned int unValue)
{
	for (int i = kSizeFieldBytes - 1; i >= 0; --i)
	{
		rOut.push_back(static_cast<unsigned char>((unValue >> (i * kBitsPerByte)) & kByteMask));
	}
}

void AppendSyncsafe(Bytes& rOut, unsigned int unValue)
{
	for (int i = kSizeFieldBytes - 1; i >= 0; --i)
	{
		rOut.push_back(static_cast<unsigned char>((unValue >> (i * kSyncsafeBitsPerByte)) & kSyncsafeByteMask));
	}
}

void AppendFrame(Bytes& rOut, const std::string& sId, const Bytes& rBody)
{
	AppendString(rOut, sId, false);
	AppendBigEndian(rOut, static_cast<unsigned int>(rBody.size()));
	rOut.push_back(kId3NoFlags);
	rOut.push_back(kId3NoFlags);
	rOut.insert(rOut.end(), rBody.begin(), rBody.end());
}

Bytes MakeApicBody(
	unsigned char      cPictureType,
	const std::string& sDescription,
	const Bytes&       rPicture)
{
	Bytes body;
	body.push_back(kTextEncodingLatin1);
	AppendString(body, "image/png", true);
	body.push_back(cPictureType);
	AppendString(body, sDescription, true);
	body.insert(body.end(), rPicture.begin(), rPicture.end());
	return body;
}

Bytes MakeTitleBody(const std::string& sTitle)
{
	Bytes body;
	body.push_back(kTextEncodingLatin1);
	AppendString(body, sTitle, false);
	return body;
}

Bytes BuildMp3(const Bytes& rFrames)
{
	Bytes file;
	AppendString(file, "ID3", false);
	file.push_back(kId3VersionMajor);
	file.push_back(kId3VersionRevision);
	file.push_back(kId3NoFlags);
	AppendSyncsafe(file, static_cast<unsigned int>(rFrames.size()));
	file.insert(file.end(), rFrames.begin(), rFrames.end());

	for (int f = 0; f < kMpegFrameCount; ++f)
	{
		Bytes frame(kMpegFrameSize, 0);
		for (size_t i = 0; i < sizeof(kMpegHeader); ++i)
		{
			frame[i] = kMpegHeader[i];
		}
		file.insert(file.end(), frame.begin(), frame.end());
	}
	return file;
}

std::string TempPath(const char* pszName)
{
	const char* pszTemp = std::getenv("TEMP");
	std::string sDir = (NULL != pszTemp) ? pszTemp : ".";
	return sDir + "\\" + pszName;
}

bool WriteBytes(const std::string& sPath, const Bytes& rBytes)
{
	std::ofstream out(sPath.c_str(), std::ios::binary | std::ios::trunc);
	out.write(reinterpret_cast<const char*>(&rBytes[0]), static_cast<std::streamsize>(rBytes.size()));
	return out.good();
}

Bytes ToBytes(const unsigned char* pData, size_t nSize)
{
	return Bytes(pData, pData + nSize);
}

void TestExtractsFrontCover()
{
	const Bytes front = ToBytes(kFrontCoverBytes, sizeof(kFrontCoverBytes));
	Bytes frames;
	AppendFrame(frames, "TIT2", MakeTitleBody("Synth"));
	AppendFrame(frames, "APIC", MakeApicBody(kPictureTypeFront, "", front));

	const std::string sPath = TempPath("taggin_cover_art_front.mp3");
	ExpectTrue(WriteBytes(sPath, BuildMp3(frames)), "wrote synthesized mp3 with cover");

	Bytes extracted;
	ExpectTrue(AudioCoverArt::ExtractAudioCoverArt(sPath, extracted), "cover art found");
	ExpectTrue(extracted == front, "extracted bytes equal the embedded picture");
	std::remove(sPath.c_str());
}

void TestPrefersFrontCoverOverOtherPicture()
{
	const Bytes other = ToBytes(kOtherPictureBytes, sizeof(kOtherPictureBytes));
	const Bytes front = ToBytes(kFrontCoverBytes, sizeof(kFrontCoverBytes));
	Bytes frames;
	AppendFrame(frames, "APIC", MakeApicBody(kPictureTypeOther, "back", other));
	AppendFrame(frames, "APIC", MakeApicBody(kPictureTypeFront, "front", front));

	const std::string sPath = TempPath("taggin_cover_art_two.mp3");
	ExpectTrue(WriteBytes(sPath, BuildMp3(frames)), "wrote synthesized mp3 with two pictures");

	Bytes extracted;
	ExpectTrue(AudioCoverArt::ExtractAudioCoverArt(sPath, extracted), "a picture is found");
	ExpectTrue(extracted == front, "front cover wins over an earlier non-front picture");
	std::remove(sPath.c_str());
}

void TestNoPictureReturnsFalse()
{
	Bytes frames;
	AppendFrame(frames, "TIT2", MakeTitleBody("No art"));

	const std::string sPath = TempPath("taggin_cover_art_none.mp3");
	ExpectTrue(WriteBytes(sPath, BuildMp3(frames)), "wrote synthesized mp3 without cover");

	Bytes extracted(1, 0);
	ExpectTrue(!AudioCoverArt::ExtractAudioCoverArt(sPath, extracted), "no picture returns false");
	ExpectTrue(extracted.empty(), "output is cleared when no picture");
	std::remove(sPath.c_str());
}

void TestMissingFileReturnsFalse()
{
	Bytes extracted;
	ExpectTrue(
		!AudioCoverArt::ExtractAudioCoverArt(TempPath("taggin_cover_art_missing_404.mp3"), extracted),
		"missing file returns false");
	ExpectTrue(!AudioCoverArt::ExtractAudioCoverArt("", extracted), "empty path returns false");
}

} /* anonymous namespace */

int RunAudioCoverArtTests()
{
	g_nFailures = 0;
	TestExtractsFrontCover();
	TestPrefersFrontCoverOverOtherPicture();
	TestNoPictureReturnsFalse();
	TestMissingFileReturnsFalse();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "AudioCoverArtTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("AudioCoverArtTest: all passed\n");
	}
	return g_nFailures;
}
