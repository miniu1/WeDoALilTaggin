#include "ImageLayout.h"

#include <cstdio>
#include <cstdlib>

namespace {

int g_nFailures = 0;

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void ExpectEq(int nActual, int nExpected, const char* pszMessage)
{
	if (nActual != nExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (expected %d, got %d)\n",
			pszMessage,
			nExpected,
			nActual);
	}
}

void TestScaledImageFitsInsideClient()
{
	const ImageLayout::ScaledImageLayout Layout =
		ImageLayout::ComputeScaledImageLayout(320, 240, 1920, 1080);

	ExpectTrue(Layout.nDrawW <= 320, "scaled width fits client");
	ExpectTrue(Layout.nDrawH <= 240, "scaled height fits client");
	ExpectTrue(Layout.nDrawW >= 1, "scaled width is positive");
	ExpectTrue(Layout.nDrawH >= 1, "scaled height is positive");
	ExpectEq(Layout.nDrawX, (320 - Layout.nDrawW) / 2, "image centered horizontally");
	ExpectEq(Layout.nDrawY, (240 - Layout.nDrawH) / 2, "image centered vertically");
}

void TestScaledImagePreservesAspectRatio()
{
	const ImageLayout::ScaledImageLayout Layout =
		ImageLayout::ComputeScaledImageLayout(100, 100, 200, 100);

	ExpectEq(Layout.nDrawW, 100, "wide image uses full client width");
	ExpectEq(Layout.nDrawH, 50, "wide image height scaled proportionally");
}

void TestScaledImageZeroClientReturnsEmptyLayout()
{
	const ImageLayout::ScaledImageLayout Layout =
		ImageLayout::ComputeScaledImageLayout(0, 240, 800, 600);

	ExpectEq(Layout.nDrawW, 0, "zero client width yields zero draw width");
	ExpectEq(Layout.nDrawH, 0, "zero client width yields zero draw height");
}

void TestMaximizeButtonRectPlacement()
{
	const ImageLayout::Rect ButtonRect = ImageLayout::ComputeMaximizeButtonRect(
		400,
		300,
		28,
		4);

	ExpectEq(ButtonRect.nWidth, 28, "button width");
	ExpectEq(ButtonRect.nHeight, 28, "button height");
	ExpectEq(ButtonRect.nX, 400 - 28 - 4, "button aligned to top-right");
	ExpectEq(ButtonRect.nY, 4, "button top margin");
}

void TestMaximizeHitTest()
{
	const ImageLayout::Rect ButtonRect = ImageLayout::ComputeMaximizeButtonRect(
		200,
		150,
		28,
		4);

	const ImageLayout::Point Inside = {
		ButtonRect.nX + 1,
		ButtonRect.nY + 1
	};
	const ImageLayout::Point Outside = {
		ButtonRect.nX - 1,
		ButtonRect.nY + 1
	};

	ExpectTrue(
		ImageLayout::RectContains(ButtonRect, Inside),
		"point inside button rect hits");
	ExpectTrue(
		!ImageLayout::RectContains(ButtonRect, Outside),
		"point outside button rect misses");
}

void TestMaximizeButtonClampsNegativeOrigin()
{
	const ImageLayout::Rect ButtonRect = ImageLayout::ComputeMaximizeButtonRect(
		10,
		10,
		28,
		4);

	ExpectEq(ButtonRect.nX, 0, "button x clamped when client is narrower than button+margin");
	ExpectEq(ButtonRect.nY, 4, "button y keeps margin when margin fits");
}

void TestZoomedLayoutScalesFromFit()
{
	const ImageLayout::ScaledImageLayout Fit =
		ImageLayout::ComputeScaledImageLayout(200, 100, 400, 200);
	const ImageLayout::ScaledImageLayout Zoomed =
		ImageLayout::ComputeZoomedImageLayout(200, 100, 400, 200, 2.0, 0, 0);

	ExpectEq(Zoomed.nDrawW, Fit.nDrawW * 2, "2x zoom doubles fit width");
	ExpectEq(Zoomed.nDrawH, Fit.nDrawH * 2, "2x zoom doubles fit height");
}

void TestClampZoomFactorBounds()
{
	ExpectTrue(
		ImageLayout::ClampZoomFactor(0.5, 1.0, 8.0) == 1.0,
		"zoom clamps to min");
	ExpectTrue(
		ImageLayout::ClampZoomFactor(20.0, 1.0, 8.0) == 8.0,
		"zoom clamps to max");
	ExpectTrue(
		ImageLayout::ClampZoomFactor(3.0, 1.0, 8.0) == 3.0,
		"zoom in range unchanged");
}

void TestAdjustPanKeepsFocusPoint()
{
	const ImageLayout::Point Pan = ImageLayout::AdjustPanForZoomAtPoint(
		200,
		200,
		100,
		100,
		1.0,
		2.0,
		0,
		0,
		100,
		100);
	const ImageLayout::ScaledImageLayout Layout =
		ImageLayout::ComputeZoomedImageLayout(200, 200, 100, 100, 2.0, Pan.nX, Pan.nY);

	ExpectTrue(
		Layout.nDrawX <= 100 && (Layout.nDrawX + Layout.nDrawW) >= 100,
		"focus x remains inside zoomed image");
	ExpectTrue(
		Layout.nDrawY <= 100 && (Layout.nDrawY + Layout.nDrawH) >= 100,
		"focus y remains inside zoomed image");
}

} /* anonymous namespace */

int RunAiSuggestionMergerTests();
int RunAiModelStatusTests();
int RunAiThreadSafetyTests();
int RunTagAutocompleteTests();
int RunSuggestionVocabularyCacheTests();
int RunAttributeDbIdentityTests();
int RunCatalogSchemaTests();
int RunAttributeQuickInputTests();
int RunSqliteTagStoreTests();
int RunTagStorePathTests();
int RunLoggingTests();
int RunHeatmapStoreTests();
int RunMediaFileTypeTests();
int RunAiMediaSupportTests();
int RunAudioCoverArtTests();
int RunVideoThumbnailTests();
int RunOpenWithDefaultAppTests();
int RunTagEmbeddingSimilarityTests();
int RunWdTagNamesTests();
int RunTemporalSpanTests();

int main()
{
	TestScaledImageFitsInsideClient();
	TestScaledImagePreservesAspectRatio();
	TestScaledImageZeroClientReturnsEmptyLayout();
	TestMaximizeButtonRectPlacement();
	TestMaximizeHitTest();
	TestMaximizeButtonClampsNegativeOrigin();
	TestZoomedLayoutScalesFromFit();
	TestClampZoomFactorBounds();
	TestAdjustPanKeepsFocusPoint();

	const int nMergerFailures = RunAiSuggestionMergerTests();
	const int nAiModelStatusFailures = RunAiModelStatusTests();
	const int nAiThreadSafetyFailures = RunAiThreadSafetyTests();
	const int nTagAutocompleteFailures = RunTagAutocompleteTests();
	const int nSuggestionVocabFailures = RunSuggestionVocabularyCacheTests();
	const int nAttributeDbIdentityFailures = RunAttributeDbIdentityTests();
	const int nCatalogSchemaFailures = RunCatalogSchemaTests();
	const int nAttributeQuickInputFailures = RunAttributeQuickInputTests();
	const int nSqliteTagStoreFailures = RunSqliteTagStoreTests();
	const int nTagStorePathFailures = RunTagStorePathTests();
	const int nLoggingFailures = RunLoggingTests();
	const int nHeatmapFailures = RunHeatmapStoreTests();
	const int nMediaFileTypeFailures = RunMediaFileTypeTests();
	const int nAiMediaSupportFailures = RunAiMediaSupportTests();
	const int nAudioCoverArtFailures = RunAudioCoverArtTests();
	const int nVideoThumbnailFailures = RunVideoThumbnailTests();
	const int nOpenWithDefaultAppFailures = RunOpenWithDefaultAppTests();
	const int nTagEmbedFailures = RunTagEmbeddingSimilarityTests();
	const int nWdTagNamesFailures = RunWdTagNamesTests();
	const int nTemporalSpanFailures = RunTemporalSpanTests();

	if (0 != g_nFailures
		|| 0 != nMergerFailures
		|| 0 != nAiModelStatusFailures
		|| 0 != nAiThreadSafetyFailures
		|| 0 != nTagAutocompleteFailures
		|| 0 != nSuggestionVocabFailures
		|| 0 != nAttributeDbIdentityFailures
		|| 0 != nCatalogSchemaFailures
		|| 0 != nAttributeQuickInputFailures
		|| 0 != nSqliteTagStoreFailures
		|| 0 != nTagStorePathFailures
		|| 0 != nLoggingFailures
		|| 0 != nHeatmapFailures
		|| 0 != nMediaFileTypeFailures
		|| 0 != nAiMediaSupportFailures
		|| 0 != nAudioCoverArtFailures
		|| 0 != nVideoThumbnailFailures
		|| 0 != nOpenWithDefaultAppFailures
		|| 0 != nTagEmbedFailures
		|| 0 != nWdTagNamesFailures
		|| 0 != nTemporalSpanFailures)
	{
		std::fprintf(
			stderr,
			"%d ImageLayout + %d merger + %d AI model status + %d thread safety + %d tag autocomplete + %d suggestion vocab + %d attribute db identity + %d catalog schema + %d attribute quick input + %d sqlite tag store + %d tag store path + %d logging + %d heatmap + %d media file type + %d AI media support + %d audio cover art + %d video thumbnail + %d open default app + %d tag embedding + %d WD tag name + %d temporal span test assertion(s) failed.\n",
			g_nFailures,
			nMergerFailures,
			nAiModelStatusFailures,
			nAiThreadSafetyFailures,
			nTagAutocompleteFailures,
			nSuggestionVocabFailures,
			nAttributeDbIdentityFailures,
			nCatalogSchemaFailures,
			nAttributeQuickInputFailures,
			nSqliteTagStoreFailures,
			nTagStorePathFailures,
			nLoggingFailures,
			nHeatmapFailures,
			nMediaFileTypeFailures,
			nAiMediaSupportFailures,
			nAudioCoverArtFailures,
			nVideoThumbnailFailures,
			nOpenWithDefaultAppFailures,
			nTagEmbedFailures,
			nWdTagNamesFailures,
			nTemporalSpanFailures);
		return EXIT_FAILURE;
	}

	std::printf("All unit tests passed.\n");
	return EXIT_SUCCESS;
}
