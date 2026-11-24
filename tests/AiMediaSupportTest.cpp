#include "Ai/AiMediaSupport.h"
#include "Ai/IAiModelBackend.h"

#include <cstdio>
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

/* Backend that supports exactly one media kind; optionally interrogates. */
class CFakeMediaBackend
	: public IAiModelBackend
	, public IAiModelInterrogationBackend
{
public:
	CFakeMediaBackend(EMediaKind eSupported, bool bInterrogates)
		: m_eSupported(eSupported),
		  m_bInterrogates(bInterrogates)
	{
	}

	std::string    Id() const override { return "fake"; }
	EAiBackendRole Role() const override { return EAiBackendRole::Primary; }
	bool SupportsMediaKind(EMediaKind eKind) const override { return m_eSupported == eKind; }

	IAiModelInterrogationBackend* Interrogation() override
	{
		return m_bInterrogates ? this : NULL;
	}
	const IAiModelInterrogationBackend* Interrogation() const override
	{
		return m_bInterrogates ? this : NULL;
	}
	IAiModelTrainingBackend* Training() override { return NULL; }
	const IAiModelTrainingBackend* Training() const override { return NULL; }
	IAiModelVocabularyBackend* Vocabulary() override { return NULL; }
	const IAiModelVocabularyBackend* Vocabulary() const override { return NULL; }

	CInterrogateImageResult Interrogate(File* /*pFile*/) override
	{
		return CInterrogateImageResult();
	}
	CLocalizeTagsResult LocalizeTags(
		File* /*pFile*/,
		const std::vector<std::string>& /*rTagNames*/) override
	{
		return CLocalizeTagsResult();
	}
	bool OwnsTag(const std::string& /*sTag*/) const override { return false; }

private:
	EMediaKind m_eSupported;
	bool       m_bInterrogates;
};

void TestBackendSupportsPath()
{
	CFakeMediaBackend imageModel(EMediaKind::Image, true);
	ExpectTrue(AiMediaSupport::BackendSupportsPath(&imageModel, "C:\\img\\cat.png"),
		"image model supports .png");
	ExpectTrue(!AiMediaSupport::BackendSupportsPath(&imageModel, "C:\\music\\song.mp3"),
		"image model rejects .mp3");
	ExpectTrue(!AiMediaSupport::BackendSupportsPath(&imageModel, "C:\\docs\\notes.txt"),
		"image model rejects unknown extensions");
	ExpectTrue(!AiMediaSupport::BackendSupportsPath(NULL, "C:\\img\\cat.png"),
		"NULL backend supports nothing");
	ExpectTrue(!AiMediaSupport::BackendSupportsKind(NULL, EMediaKind::Image),
		"NULL backend supports no kind");
}

void TestAnyInterrogatorSupportsKind()
{
	CFakeMediaBackend imageInterrogator(EMediaKind::Image, true);
	CFakeMediaBackend audioTrainerOnly(EMediaKind::Audio, false);
	CFakeMediaBackend audioInterrogator(EMediaKind::Audio, true);

	std::vector<IAiModelBackend*> imageOnly;
	imageOnly.push_back(&imageInterrogator);
	imageOnly.push_back(&audioTrainerOnly);
	imageOnly.push_back(NULL);

	ExpectTrue(AiMediaSupport::AnyInterrogatorSupportsKind(imageOnly, EMediaKind::Image),
		"image interrogator accepts images");
	ExpectTrue(!AiMediaSupport::AnyInterrogatorSupportsKind(imageOnly, EMediaKind::Audio),
		"audio-capable model without interrogation does not make audio interrogatable");
	ExpectTrue(!AiMediaSupport::AnyInterrogatorSupportsKind(imageOnly, EMediaKind::Unknown),
		"unknown files are not interrogatable by image models");

	std::vector<IAiModelBackend*> mixed = imageOnly;
	mixed.push_back(&audioInterrogator);
	ExpectTrue(AiMediaSupport::AnyInterrogatorSupportsKind(mixed, EMediaKind::Audio),
		"adding an audio interrogator makes audio interrogatable");

	ExpectTrue(!AiMediaSupport::AnyInterrogatorSupportsKind(std::vector<IAiModelBackend*>(), EMediaKind::Image),
		"no backends means nothing is interrogatable");
}

void TestFilterSupportedPaths()
{
	CFakeMediaBackend imageModel(EMediaKind::Image, true);
	std::vector<std::string> paths;
	paths.push_back("a.png");
	paths.push_back("b.mp3");
	paths.push_back("c.JPG");
	paths.push_back("d.flac");
	paths.push_back("e");

	const std::vector<std::string> kept = AiMediaSupport::FilterSupportedPaths(&imageModel, paths);
	ExpectTrue(2 == kept.size(), "only the two image paths are kept");
	ExpectTrue(!kept.empty() && "a.png" == kept[0], "order is preserved (first)");
	ExpectTrue(kept.size() > 1 && "c.JPG" == kept[1], "order is preserved (second)");
	ExpectTrue(AiMediaSupport::FilterSupportedPaths(NULL, paths).empty(), "NULL backend keeps nothing");
}

} /* anonymous namespace */

int RunAiMediaSupportTests()
{
	g_nFailures = 0;
	TestBackendSupportsPath();
	TestAnyInterrogatorSupportsKind();
	TestFilterSupportedPaths();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "AiMediaSupportTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("AiMediaSupportTest: all passed\n");
	}
	return g_nFailures;
}
