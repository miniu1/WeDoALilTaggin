#include "Media/VideoThumbnail.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{

int g_nFailures = 0;

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void TestRejectsBadArgs()
{
	std::vector<unsigned char> rgb;
	int nWidth = 0;
	int nHeight = 0;

	ExpectTrue(
		!VideoThumbnail::ExtractShellThumbnailRgb(
			"",
			VideoThumbnail::kDefaultMaxEdgePx,
			rgb,
			&nWidth,
			&nHeight),
		"empty path fails");
	ExpectTrue(rgb.empty(), "empty path clears rgb");

	ExpectTrue(
		!VideoThumbnail::ExtractShellThumbnailRgb(
			"C:\\does\\not\\exist\\taggin_video_thumb_missing.mp4",
			VideoThumbnail::kDefaultMaxEdgePx,
			rgb,
			&nWidth,
			&nHeight),
		"missing file fails");

	ExpectTrue(
		!VideoThumbnail::ExtractShellThumbnailRgb(
			"clip.mp4",
			1,
			rgb,
			&nWidth,
			&nHeight),
		"max edge below minimum fails");

	ExpectTrue(
		!VideoThumbnail::ExtractShellThumbnailRgb(
			"clip.mp4",
			VideoThumbnail::kDefaultMaxEdgePx,
			rgb,
			NULL,
			&nHeight),
		"null width out fails");
}

void TestOptionalSampleVideo()
{
	const char* const pszSample = std::getenv("TAGGIN_TEST_VIDEO");
	if ((NULL == pszSample) || (pszSample[0] == '\0'))
	{
		std::printf("VideoThumbnailTest: skip live extract (set TAGGIN_TEST_VIDEO)\n");
		return;
	}

	std::vector<unsigned char> rgb;
	int nWidth = 0;
	int nHeight = 0;
	const bool bOk = VideoThumbnail::ExtractShellThumbnailRgb(
		pszSample,
		VideoThumbnail::kDefaultMaxEdgePx,
		rgb,
		&nWidth,
		&nHeight);
	ExpectTrue(bOk, "sample video extracts a still");
	if (bOk)
	{
		ExpectTrue(nWidth > 0, "sample width > 0");
		ExpectTrue(nHeight > 0, "sample height > 0");
		ExpectTrue(
			rgb.size() == static_cast<size_t>(nWidth) * static_cast<size_t>(nHeight) * 3u,
			"rgb buffer size matches dimensions");
	}
}

} /* anonymous namespace */

int RunVideoThumbnailTests()
{
	g_nFailures = 0;
	TestRejectsBadArgs();
	TestOptionalSampleVideo();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "VideoThumbnailTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("VideoThumbnailTest: all passed\n");
	}
	return g_nFailures;
}
