#include "Ai/HeatmapStore.h"
#include "Ai/SpatialCamJson.h"
#include "ImageHeatmapLayout.h"
#include "ImageLayout.h"

#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_nHeatmapFailures = 0;

void ExpectTrue(bool bCond, const char* pszMsg)
{
	if (!bCond)
	{
		std::fprintf(stderr, "FAIL: %s\n", pszMsg);
		++g_nHeatmapFailures;
	}
}

std::string TempDbPath()
{
	static int nCounter = 0;
	++nCounter;
	char szName[64];
	std::snprintf(szName, sizeof(szName), "taggin_heatmap_test_%d.sqlite", nCounter);
	return std::string(szName);
}

void TestSpatialCamJsonParse()
{
	const char* pszJson =
		"{\"mode\":\"evaluate\",\"spatial_meta\":{"
		"\"model_width\":512,\"model_height\":512,"
		"\"content_x\":0,\"content_y\":64,\"content_width\":512,\"content_height\":384},"
		"\"suggestions\":[{"
		"\"tag\":\"cat_ears\",\"score\":0.91,\"source\":\"danbooru\","
		"\"spatial\":{\"width\":2,\"height\":2,\"values\":[0.0,0.5,0.25,1.0]}}"
		"]}";

	std::vector<DeepDanbooruTagSuggestion> suggestions;
	CSpatialMeta meta;
	ExpectTrue(
		SpatialCamJson::ParseEvaluateJson(pszJson, suggestions, &meta),
		"ParseEvaluateJson succeeds");
	ExpectTrue(1 == suggestions.size(), "one suggestion");
	ExpectTrue(suggestions[0].sTag == "cat_ears", "tag name");
	ExpectTrue(suggestions[0].Heatmap.HasData(), "heatmap has data");
	ExpectTrue(2 == suggestions[0].Heatmap.unWidth, "heatmap width");
	ExpectTrue(512 == suggestions[0].Heatmap.Meta.unModelWidth, "meta model width");
	ExpectTrue(64 == suggestions[0].Heatmap.Meta.unContentY, "meta content y");
}

void TestHeatmapStoreRoundTrip()
{
	const std::string sDb = TempDbPath();
	CHeatmapStore store(sDb);

	CSpatialHeatmap map;
	map.unWidth = 2;
	map.unHeight = 2;
	map.Heatmap.push_back(0.1f);
	map.Heatmap.push_back(0.2f);
	map.Heatmap.push_back(0.3f);
	map.Heatmap.push_back(0.4f);
	map.Meta.unModelWidth = 512;
	map.Meta.unModelHeight = 512;
	map.Meta.unContentX = 0;
	map.Meta.unContentY = 0;
	map.Meta.unContentWidth = 512;
	map.Meta.unContentHeight = 512;

	store.StoreHeatmap("C:/img/a.png", "1girl", map);
	store.ClearCache();
	const CSpatialHeatmap* pLoaded = store.GetHeatmap("C:/img/a.png", "1girl");
	ExpectTrue(NULL != pLoaded, "loaded heatmap non-null");
	if (NULL != pLoaded)
	{
		ExpectTrue(pLoaded->HasData(), "loaded has data");
		ExpectTrue(4 == pLoaded->Heatmap.size(), "loaded float count");
		ExpectTrue(0.4f == pLoaded->Heatmap[3], "loaded last float");
	}

	ExpectTrue(store.RemoveHeatmap("C:/img/a.png", "1girl"), "remove ok");
	store.ClearCache();
	ExpectTrue(NULL == store.GetHeatmap("C:/img/a.png", "1girl"), "removed");

	std::remove(sDb.c_str());
}

void TestImageHeatmapSample()
{
	CSpatialHeatmap map;
	map.unWidth = 2;
	map.unHeight = 2;
	map.Heatmap.push_back(0.0f);
	map.Heatmap.push_back(1.0f);
	map.Heatmap.push_back(0.0f);
	map.Heatmap.push_back(0.0f);
	map.Meta.unModelWidth = 100;
	map.Meta.unModelHeight = 100;
	map.Meta.unContentX = 0;
	map.Meta.unContentY = 0;
	map.Meta.unContentWidth = 100;
	map.Meta.unContentHeight = 100;

	ImageLayout::ScaledImageLayout draw;
	draw.nDrawX = 10;
	draw.nDrawY = 10;
	draw.nDrawW = 100;
	draw.nDrawH = 100;

	float fValue = 0.0f;
	ExpectTrue(
		ImageHeatmapLayout::SampleHeatmapAtDrawPoint(map, draw, 80, 20, &fValue),
		"sample inside draw");
	ExpectTrue(fValue > 0.4f, "right-top cell hot");
}

void TestImageHeatmapLetterboxTall()
{
	/* Wide model canvas with tall content letterboxed (bars left/right). */
	CSpatialHeatmap map;
	map.unWidth = 4;
	map.unHeight = 4;
	for (int i = 0; i < 16; ++i)
	{
		map.Heatmap.push_back(0.0f);
	}
	/* Hot cell near center of content. */
	map.Heatmap[5] = 1.0f;
	map.Meta.unModelWidth = 200;
	map.Meta.unModelHeight = 100;
	map.Meta.unContentX = 50;
	map.Meta.unContentY = 0;
	map.Meta.unContentWidth = 100;
	map.Meta.unContentHeight = 100;

	ImageLayout::ScaledImageLayout draw;
	draw.nDrawX = 0;
	draw.nDrawY = 0;
	draw.nDrawW = 100;
	draw.nDrawH = 100;

	float fCenter = 0.0f;
	ExpectTrue(
		ImageHeatmapLayout::SampleHeatmapAtDrawPoint(map, draw, 40, 40, &fCenter),
		"tall letterbox sample");
	ExpectTrue(fCenter > 0.2f, "tall letterbox maps into content");
}

void TestImageHeatmapLetterboxWide()
{
	/* Tall model canvas with wide content letterboxed (bars top/bottom). */
	CSpatialHeatmap map;
	map.unWidth = 4;
	map.unHeight = 4;
	for (int i = 0; i < 16; ++i)
	{
		map.Heatmap.push_back(0.0f);
	}
	map.Heatmap[5] = 1.0f;
	map.Meta.unModelWidth = 100;
	map.Meta.unModelHeight = 200;
	map.Meta.unContentX = 0;
	map.Meta.unContentY = 50;
	map.Meta.unContentWidth = 100;
	map.Meta.unContentHeight = 100;

	ImageLayout::ScaledImageLayout draw;
	draw.nDrawX = 0;
	draw.nDrawY = 0;
	draw.nDrawW = 100;
	draw.nDrawH = 100;

	float fCenter = 0.0f;
	ExpectTrue(
		ImageHeatmapLayout::SampleHeatmapAtDrawPoint(map, draw, 40, 40, &fCenter),
		"wide letterbox sample");
	ExpectTrue(fCenter > 0.2f, "wide letterbox maps into content");
}

void TestDrawPointToImageUV()
{
	ImageLayout::ScaledImageLayout draw;
	draw.nDrawX = 10;
	draw.nDrawY = 20;
	draw.nDrawW = 100;
	draw.nDrawH = 50;

	float fU = -1.0f;
	float fV = -1.0f;
	ExpectTrue(
		ImageHeatmapLayout::DrawPointToImageUV(draw, 60, 45, &fU, &fV),
		"uv inside draw rect");
	ExpectTrue(fU > 0.49f && fU < 0.51f, "uv u at horizontal center");
	ExpectTrue(fV > 0.49f && fV < 0.51f, "uv v at vertical center");

	ExpectTrue(
		!ImageHeatmapLayout::DrawPointToImageUV(draw, 5, 45, &fU, &fV),
		"uv left of draw rect rejected");
	ExpectTrue(
		!ImageHeatmapLayout::DrawPointToImageUV(draw, 60, 70, &fU, &fV),
		"uv below draw rect rejected");
}

void TestSampleHeatmapAtImageUVMatchesDrawPoint()
{
	CSpatialHeatmap map;
	map.unWidth = 2;
	map.unHeight = 2;
	map.Heatmap.push_back(0.0f);
	map.Heatmap.push_back(1.0f);
	map.Heatmap.push_back(0.0f);
	map.Heatmap.push_back(0.0f);

	ImageLayout::ScaledImageLayout draw;
	draw.nDrawX = 10;
	draw.nDrawY = 10;
	draw.nDrawW = 100;
	draw.nDrawH = 100;

	float fFromDraw = 0.0f;
	float fFromUV = 0.0f;
	ExpectTrue(
		ImageHeatmapLayout::SampleHeatmapAtDrawPoint(map, draw, 80, 20, &fFromDraw),
		"draw point sample ok");
	ExpectTrue(
		ImageHeatmapLayout::SampleHeatmapAtImageUV(map, 0.7f, 0.1f, &fFromUV),
		"image uv sample ok");
	ExpectTrue(
		fFromDraw - fFromUV < 0.001f && fFromUV - fFromDraw < 0.001f,
		"image uv sample matches draw point sample");

	CSpatialHeatmap empty;
	ExpectTrue(
		!ImageHeatmapLayout::SampleHeatmapAtImageUV(empty, 0.5f, 0.5f, &fFromUV),
		"empty heatmap rejected");
}

} /* anonymous namespace */

int RunHeatmapStoreTests()
{
	g_nHeatmapFailures = 0;
	TestSpatialCamJsonParse();
	TestHeatmapStoreRoundTrip();
	TestImageHeatmapSample();
	TestImageHeatmapLetterboxTall();
	TestImageHeatmapLetterboxWide();
	TestDrawPointToImageUV();
	TestSampleHeatmapAtImageUVMatchesDrawPoint();
	return g_nHeatmapFailures;
}
