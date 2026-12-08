#include "Media/MediaFileType.h"

#include <cstdio>
#include <set>
#include <string>

namespace
{

int g_nFailures = 0;

const char kWildcardSeparator = '|';

void ExpectTrue(bool bCondition, const char* pszMessage)
{
	if (!bCondition)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void ExpectKind(const std::string& sPath, EMediaKind eExpected, const char* pszMessage)
{
	ExpectTrue(MediaFileType::ClassifyMediaPath(sPath) == eExpected, pszMessage);
}

void TestClassifiesKnownExtensionsCaseInsensitively()
{
	ExpectKind("C:\\music\\Song.MP3", EMediaKind::Audio, "upper-case .MP3 is audio");
	ExpectKind("C:\\music\\track.flac", EMediaKind::Audio, ".flac is audio");
	ExpectKind("C:/music/album/01.M4a", EMediaKind::Audio, "mixed-case .M4a with forward slashes is audio");
	ExpectKind("C:\\img\\cat.PNG", EMediaKind::Image, "upper-case .PNG is image");
	ExpectKind("photo.JpEg", EMediaKind::Image, "mixed-case .JpEg is image");
	ExpectKind("scan.webp", EMediaKind::Image, ".webp is image");
	ExpectKind("C:\\docs\\notes.TXT", EMediaKind::Document, "upper-case .TXT is document");
	ExpectKind("report.pdf", EMediaKind::Document, ".pdf is document");
	ExpectKind("letter.Docx", EMediaKind::Document, "mixed-case .Docx is document");
	ExpectKind("sheet.xlsx", EMediaKind::Document, ".xlsx is document");
}

void TestUnknownAndEdgeCases()
{
	ExpectKind("C:\\bin\\tool.exe", EMediaKind::Unknown, "unlisted extension is unknown");
	ExpectKind("C:\\docs\\README", EMediaKind::Unknown, "no extension is unknown");
	ExpectKind("C:\\album.mp3\\cover", EMediaKind::Unknown, "dotted directory name does not leak an extension");
	ExpectKind("C:\\music\\.mp3", EMediaKind::Unknown, "dot-prefixed name has no extension");
	ExpectKind("C:\\music\\song.", EMediaKind::Unknown, "trailing dot has no extension");
	ExpectKind("", EMediaKind::Unknown, "empty path is unknown");
	ExpectTrue(MediaFileType::ExtensionOf("C:\\a\\b.Tar.GZ") == "gz", "ExtensionOf returns last lower-cased extension");
}

void TestKindTableIntegrity()
{
	std::set<std::string> seen;
	bool bNoDuplicates = true;
	bool bRowsComplete = true;
	for (size_t k = 0; k < MediaFileType::MediaKindCount(); ++k)
	{
		const CMediaKindInfo& rInfo = MediaFileType::MediaKindInfoAt(k);
		const bool bHasLabel = (NULL != rInfo.pszLabelKey) && ('\0' != rInfo.pszLabelKey[0]);
		const bool bHasExtensions = (NULL != rInfo.ppszExtensions) && (NULL != rInfo.ppszExtensions[0]);
		bRowsComplete = bRowsComplete && bHasLabel && bHasExtensions
			&& (EMediaKind::Unknown != rInfo.eKind);
		for (const char* const* pp = rInfo.ppszExtensions; (NULL != pp) && (NULL != *pp); ++pp)
		{
			bNoDuplicates = bNoDuplicates && seen.insert(*pp).second;
			ExpectTrue(
				MediaFileType::ClassifyMediaPath(std::string("x.") + *pp) == rInfo.eKind,
				"every table extension classifies as its row's kind");
		}
	}
	ExpectTrue(bNoDuplicates, "no extension is listed under two kinds");
	ExpectTrue(bRowsComplete, "every row has a label, extensions, and a concrete kind");
	ExpectTrue(NULL != MediaFileType::FindMediaKindInfo(EMediaKind::Image), "Image has a table row");
	ExpectTrue(NULL != MediaFileType::FindMediaKindInfo(EMediaKind::Audio), "Audio has a table row");
	ExpectTrue(NULL != MediaFileType::FindMediaKindInfo(EMediaKind::Video), "Video has a table row");
	ExpectTrue(NULL != MediaFileType::FindMediaKindInfo(EMediaKind::Document), "Document has a table row");
	ExpectTrue(NULL == MediaFileType::FindMediaKindInfo(EMediaKind::Unknown), "Unknown has no table row");
}

void TestVideoExtensions()
{
	ExpectKind("clip.mp4", EMediaKind::Video, ".mp4 is video");
	ExpectKind("C:\\movies\\ep.MKV", EMediaKind::Video, "upper-case .MKV is video");
	ExpectKind("trailer.webm", EMediaKind::Video, ".webm is video");
	ExpectKind("cam.mov", EMediaKind::Video, ".mov is video");
	ExpectTrue(MediaFileType::ClassifyMediaPath("song.mp3") != EMediaKind::Video, "mp3 is not video");
}

void TestWildcardHasOneGroupPerRow()
{
	const std::string sWildcard = MediaFileType::BuildAddFileWildcard(
		"ALL_SUPPORTED",
		"ALL_FILES",
		[](const char* pszKey) { return std::string("LBL:") + pszKey; });

	size_t nSeparators = 0;
	for (size_t i = 0; i < sWildcard.size(); ++i)
	{
		if (kWildcardSeparator == sWildcard[i])
		{
			++nSeparators;
		}
	}
	/* Groups: all-supported + one per row + all-files; "label|patterns" each,
	   joined by '|'. */
	const size_t nGroups = MediaFileType::MediaKindCount() + 2;
	ExpectTrue(nSeparators == (2 * nGroups) - 1, "wildcard has label|pattern pairs for every group");
	ExpectTrue(0 == sWildcard.find("ALL_SUPPORTED|"), "wildcard starts with the all-supported group");
	ExpectTrue(std::string::npos != sWildcard.find("|ALL_FILES|*.*"), "wildcard ends with the all-files group");

	for (size_t k = 0; k < MediaFileType::MediaKindCount(); ++k)
	{
		const CMediaKindInfo& rInfo = MediaFileType::MediaKindInfoAt(k);
		ExpectTrue(
			std::string::npos != sWildcard.find(std::string("LBL:") + rInfo.pszLabelKey),
			"wildcard uses the label callback for each row");
		for (const char* const* pp = rInfo.ppszExtensions; NULL != *pp; ++pp)
		{
			ExpectTrue(
				std::string::npos != sWildcard.find(std::string("*.") + *pp),
				"wildcard covers every table extension");
		}
	}
}

void TestKindFilterRule()
{
	std::set<EMediaKind> active;
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Image), "no active kinds shows images");
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Audio), "no active kinds shows audio");
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Document), "no active kinds shows documents");
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Unknown), "no active kinds shows other");

	active.insert(EMediaKind::Audio);
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Audio), "audio chip shows audio");
	ExpectTrue(!MediaFileType::KindPassesFilter(active, EMediaKind::Image), "audio chip hides images");
	ExpectTrue(!MediaFileType::KindPassesFilter(active, EMediaKind::Document), "audio chip hides documents");
	ExpectTrue(!MediaFileType::KindPassesFilter(active, EMediaKind::Unknown), "audio chip hides other");

	active.insert(EMediaKind::Document);
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Document), "document chip shows documents");
	ExpectTrue(!MediaFileType::KindPassesFilter(active, EMediaKind::Image), "images stay hidden with doc chip");

	active.clear();
	active.insert(EMediaKind::Unknown);
	ExpectTrue(MediaFileType::KindPassesFilter(active, EMediaKind::Unknown), "other chip adds unknown files");
	ExpectTrue(!MediaFileType::KindPassesFilter(active, EMediaKind::Document), "other chip hides documents");
	ExpectTrue(!MediaFileType::KindPassesFilter(active, EMediaKind::Image), "images stay hidden");
}

} /* anonymous namespace */

int RunMediaFileTypeTests()
{
	g_nFailures = 0;
	TestClassifiesKnownExtensionsCaseInsensitively();
	TestVideoExtensions();
	TestUnknownAndEdgeCases();
	TestKindTableIntegrity();
	TestWildcardHasOneGroupPerRow();
	TestKindFilterRule();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "MediaFileTypeTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("MediaFileTypeTest: all passed\n");
	}
	return g_nFailures;
}
