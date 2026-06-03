#include "HistoryManager.h"

#include "File.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "TagManager.h"

HistoryManager& HistoryManager::instance()
{
	static HistoryManager s;
	return s;
}

FileSnapshot HistoryManager::CaptureFile(const File* pFile)
{
	FileSnapshot snap;
	snap.id       = static_cast<ENTITY_ID_T>(INVALID_ID);
	snap.filePath = std::string();

	if (NULL == pFile)
	{
		return snap;
	}

	snap.id       = pFile->GetId();
	snap.filePath = pFile->GetFilePath();

	/* Capture the link sets by id so the snapshot survives the destruction
	   of the originating File and remains valid for an undo applied later. */
	const std::vector<PTag>& tags = pFile->getTags();
	snap.tagIds.reserve(tags.size());
	for (size_t i = 0; i < tags.size(); ++i)
	{
		if (NULL != tags[i])
		{
			snap.tagIds.push_back(tags[i]->GetId());
		}
	}

	const std::vector<PAttr>& attrs = pFile->getAttributes();
	snap.attributeIds.reserve(attrs.size());
	for (size_t i = 0; i < attrs.size(); ++i)
	{
		if (NULL != attrs[i])
		{
			snap.attributeIds.push_back(attrs[i]->GetId());
		}
	}

	const std::vector<PEntity>& ents = pFile->getEntities();
	snap.entityIds.reserve(ents.size());
	for (size_t i = 0; i < ents.size(); ++i)
	{
		if (NULL != ents[i])
		{
			snap.entityIds.push_back(ents[i]->GetId());
		}
	}

	return snap;
}

void HistoryManager::PushUserRecord(const ChangeRecord& rec)
{
	m_records.push_back(rec);
	/* A fresh user action diverges from any pending redo history, so any
	   replayable "future" we were holding is no longer reachable. */
	m_redo.clear();
}

void HistoryManager::RecordFileAdded(const File* pFile)
{
	if (NULL == pFile)
	{
		return;
	}
	ChangeRecord rec;
	rec.kind = ChangeKind::FileAdded;
	rec.file = CaptureFile(pFile);
	PushUserRecord(rec);
}

void HistoryManager::RecordFileDeleted(const File* pFile)
{
	if (NULL == pFile)
	{
		return;
	}
	ChangeRecord rec;
	rec.kind = ChangeKind::FileDeleted;
	rec.file = CaptureFile(pFile);
	PushUserRecord(rec);
}

void HistoryManager::RecordFileDeleted(const FileSnapshot& snapshot)
{
	ChangeRecord rec;
	rec.kind = ChangeKind::FileDeleted;
	rec.file = snapshot;
	PushUserRecord(rec);
}

bool HistoryManager::CanUndo() const { return !m_records.empty(); }
bool HistoryManager::CanRedo() const { return !m_redo.empty();    }
size_t HistoryManager::Size() const  { return m_records.size();   }
void HistoryManager::Clear()
{
	m_records.clear();
	m_redo.clear();
}

const std::vector<ChangeRecord>& HistoryManager::Records() const
{
	return m_records;
}

/* ------------------------------------------------------------------------- */
/* Inverse / forward primitives. Both work on a snapshot only, so Undo and
   Redo can compose them in opposite orders without duplicating logic.    */
/* ------------------------------------------------------------------------- */

bool HistoryManager::ApplyAdd(const FileSnapshot& snapshot)
{
	/* Recreates the file row plus its tag / attribute / entity link rows.
	   We rebuild the in-memory File first, attach references for any
	   associations whose objects still exist in TagManager, then persist
	   it. Associations whose underlying tags / attrs / entities have
	   themselves been deleted are dropped silently - more advanced
	   restoration would require also recording the related entity
	   snapshots. */
	File* const pFile = new File();
	pFile->SetFilePath(snapshot.filePath);

	for (size_t i = 0; i < snapshot.tagIds.size(); ++i)
	{
		Tag* const pTag = TagManager::instance().getTagById(snapshot.tagIds[i]);
		if (NULL != pTag)
		{
			pFile->addTag(pTag);
		}
	}
	for (size_t i = 0; i < snapshot.attributeIds.size(); ++i)
	{
		Attr* const pAttr =
			TagManager::instance().getAttributeById(snapshot.attributeIds[i]);
		if (NULL != pAttr)
		{
			pFile->addAttribute(pAttr);
		}
	}
	for (size_t i = 0; i < snapshot.entityIds.size(); ++i)
	{
		Entity* const pEntity =
			TagManager::instance().getEntityById(snapshot.entityIds[i]);
		if (NULL != pEntity)
		{
			pFile->addEntity(pEntity);
		}
	}

	if (!TagManager::instance().addFile(pFile))
	{
		delete pFile;
		return false;
	}
	if (!TagManager::instance().SaveFileToDatabase(pFile))
	{
		TagManager::instance().removeFile(pFile);
		return false;
	}
	return true;
}

bool HistoryManager::ApplyDelete(const FileSnapshot& snapshot)
{
	/* Locate by id; fall back to a path scan for files re-created by an
	   earlier undo (in which case the recorded id is stale because
	   SaveFileToDatabase assigned a fresh row). */
	PFile pFile = TagManager::instance().getFileById(snapshot.id);
	if (NULL == pFile)
	{
		const std::vector<PFile>& all = TagManager::instance().files();
		for (size_t i = 0; i < all.size(); ++i)
		{
			if (NULL != all[i] && all[i]->GetFilePath() == snapshot.filePath)
			{
				pFile = all[i];
				break;
			}
		}
	}
	if (NULL == pFile)
	{
		return false;
	}
	TagManager::instance().DeleteFileFromDatabase(pFile);
	TagManager::instance().removeFile(pFile);
	return true;
}

bool HistoryManager::Undo()
{
	if (m_records.empty())
	{
		return false;
	}

	const ChangeRecord rec = m_records.back();
	m_records.pop_back();

	bool bOk = false;
	switch (rec.kind)
	{
	case ChangeKind::FileAdded:   bOk = ApplyDelete(rec.file); break;
	case ChangeKind::FileDeleted: bOk = ApplyAdd   (rec.file); break;
	}

	if (bOk)
	{
		/* The record is now replayable - move it to the redo stack so
		   a subsequent Redo() can re-apply it forward. */
		m_redo.push_back(rec);
	}
	return bOk;
}

bool HistoryManager::Redo()
{
	if (m_redo.empty())
	{
		return false;
	}

	const ChangeRecord rec = m_redo.back();
	m_redo.pop_back();

	bool bOk = false;
	switch (rec.kind)
	{
	case ChangeKind::FileAdded:   bOk = ApplyAdd   (rec.file); break;
	case ChangeKind::FileDeleted: bOk = ApplyDelete(rec.file); break;
	}

	if (bOk)
	{
		m_records.push_back(rec);
	}
	return bOk;
}
