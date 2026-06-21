#ifndef DEEPDANBOORU_H
#define DEEPDANBOORU_H

#include <functional>
#include <string>
#include <vector>

#include <wx/arrstr.h>

#include "File.h"
#include "Tag.h"

struct DeepDanbooruTagSuggestion
{
	std::string sTag;
	float       fScore;
};

class CDeepDanbooruManager
{
public:
	static CDeepDanbooruManager& instance();

	CDeepDanbooruManager(const CDeepDanbooruManager&)            = delete;
	CDeepDanbooruManager& operator=(const CDeepDanbooruManager&) = delete;

	void MarkFileDirty(PFile pFile);
	void AddNewFile(PFile pFile);
	void AddNewTag(PTag pTag);

	std::vector<PFile>* GetNewFiles(void);
	std::vector<PTag>*  GetNewTags(void);

	int PendingFileCount(void) const;
	int PendingTagCount(void)  const;

	bool DoesTagExist(PTag pTag) const;

	/* Sync queued files/tags, expand model if needed, then train. */
	bool SyncAndTrain(void);

private:
	CDeepDanbooruManager() = default;

	bool ContainsFile(PFile pFile) const;
	bool ContainsTag(PTag pTag)  const;

	std::vector<PFile> m_NewFiles;
	std::vector<PTag>  m_NewTags;
};

bool DeepDanbooruDoesTagExist(Tag* pTag);
void DeepDanbooruBackupTagsFileIfNeeded(void);
void DeepDanbooruAddTagtoTagsTextFile(PTag pTag);
void DeepDanbooruAddTagToTagsTextFileIfNotExist(PTag pTag);
void DeepDanbooruAddFileToDatabase(PFile pFile);

bool DeepDanbooruExpandModel(void);
bool DeepDanbooruTrain(void);

std::vector<DeepDanbooruTagSuggestion> DeepDanbooruInterrogateImage(PFile pFile);

/* Legacy wrapper returning tag names only. */
wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file);

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile);

using DeepDanbooruInterrogateCallback =
	std::function<void(const std::vector<DeepDanbooruTagSuggestion>&)>;

/* Runs interrogation on a worker thread; callback is invoked on the GUI thread. */
void DeepDanbooruInterrogateImageAsync(
	PFile pFile,
	DeepDanbooruInterrogateCallback fnCallback);

#endif
