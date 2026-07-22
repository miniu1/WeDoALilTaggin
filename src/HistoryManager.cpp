#include "HistoryManager.h"

#include "Ai/CAiManager.h"
#include "File.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "Localization.h"
#include "TagManager.h"

namespace {

/* Locate a file by its snapshot/link id, falling back to a path scan for
   files re-created by an earlier undo (whose recorded id is stale because
   SaveFileToDatabase assigned a fresh row). Shared by the link apply paths. */
PFile ResolveFile(ENTITY_ID_T id, const std::string& sFilePath)
{
	PFile pFile = TagManager::instance().getFileById(id);
	if (NULL != pFile)
	{
		return pFile;
	}
	const std::vector<PFile>& all = TagManager::instance().files();
	for (size_t i = 0; i < all.size(); ++i)
	{
		if (NULL != all[i] && all[i]->GetFilePath() == sFilePath)
		{
			return all[i];
		}
	}
	return NULL;
}

/* Prefer the tag pointer already on the file so removeTag() matches by
   pointer equality (File::removeTag compares addresses, not ids). */
PTag ResolveTagOnFile(PFile pFile, ENTITY_ID_T tagId)
{
	if (NULL != pFile)
	{
		const std::vector<PTag>& tags = pFile->getTags();
		for (size_t i = 0; i < tags.size(); ++i)
		{
			if (NULL != tags[i] && tags[i]->GetId() == tagId)
			{
				return tags[i];
			}
		}
	}
	return TagManager::instance().getTagById(tagId);
}

} /* anonymous namespace */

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

void HistoryManager::RecordFileLink(ChangeKind kind, const File* pFile, ENTITY_ID_T linkId)
{
	if (NULL == pFile)
	{
		return;
	}
	ChangeRecord rec;
	rec.kind          = kind;
	rec.link.fileId   = pFile->GetId();
	rec.link.filePath = pFile->GetFilePath();
	rec.link.linkId   = linkId;
	PushUserRecord(rec);
}

void HistoryManager::RecordTagAddedToFile(const File* pFile, const Tag* pTag)
{
	if (NULL == pTag) { return; }
	RecordFileLink(ChangeKind::TagAddedToFile, pFile, pTag->GetId());
}

void HistoryManager::RecordTagRemovedFromFile(const File* pFile, const Tag* pTag)
{
	if (NULL == pTag) { return; }
	RecordFileLink(ChangeKind::TagRemovedFromFile, pFile, pTag->GetId());
}

void HistoryManager::RecordAttributeAddedToFile(const File* pFile, const Attribute* pAttr)
{
	if (NULL == pAttr) { return; }
	RecordFileLink(ChangeKind::AttributeAddedToFile, pFile, pAttr->GetId());
}

void HistoryManager::RecordAttributeRemovedFromFile(const File* pFile, const Attribute* pAttr)
{
	if (NULL == pAttr) { return; }
	RecordFileLink(ChangeKind::AttributeRemovedFromFile, pFile, pAttr->GetId());
}

void HistoryManager::RecordEntityAddedToFile(const File* pFile, const Entity* pEntity)
{
	if (NULL == pEntity) { return; }
	RecordFileLink(ChangeKind::EntityAddedToFile, pFile, pEntity->GetId());
}

void HistoryManager::RecordEntityRemovedFromFile(const File* pFile, const Entity* pEntity)
{
	if (NULL == pEntity) { return; }
	RecordFileLink(ChangeKind::EntityRemovedFromFile, pFile, pEntity->GetId());
}

void HistoryManager::RecordDeepDanbooruTrain(const DeepDanbooruTrainHistoryPayload& payload)
{
	ChangeRecord rec;
	rec.kind    = ChangeKind::DeepDanbooruTrain;
	rec.ddTrain = payload;
	PushUserRecord(rec);
}

wxString HistoryManager::ActionLabelForKind(ChangeKind kind) const
{
	Localization& loc = Localization::instance();
	switch (kind)
	{
	case ChangeKind::FileAdded:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_ADD_FILE);
	case ChangeKind::FileDeleted:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_REMOVE_FILE);
	case ChangeKind::TagAddedToFile:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_ADD_TAG);
	case ChangeKind::TagRemovedFromFile:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_REMOVE_TAG);
	case ChangeKind::AttributeAddedToFile:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_ADD_ATTRIBUTE);
	case ChangeKind::AttributeRemovedFromFile:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_REMOVE_ATTRIBUTE);
	case ChangeKind::EntityAddedToFile:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_ADD_ENTITY);
	case ChangeKind::EntityRemovedFromFile:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_REMOVE_ENTITY);
	case ChangeKind::DeepDanbooruTrain:
		return loc.GetString(STRING_ID::STR_HISTORY_ACTION_TRAIN_DEEPDANBOORU);
	default:
		return wxString();
	}
}

wxString HistoryManager::GetUndoMenuLabel() const
{
	Localization& loc = Localization::instance();
	if (!CanUndo())
	{
		return loc.GetString(STRING_ID::STR_MENU_UNDO);
	}
	return wxString::Format(
		loc.GetString(STRING_ID::STR_MENU_UNDO_ACTION_FMT),
		ActionLabelForKind(m_records.back().kind));
}

wxString HistoryManager::GetRedoMenuLabel() const
{
	Localization& loc = Localization::instance();
	if (!CanRedo())
	{
		return loc.GetString(STRING_ID::STR_MENU_REDO);
	}
	return wxString::Format(
		loc.GetString(STRING_ID::STR_MENU_REDO_ACTION_FMT),
		ActionLabelForKind(m_redo.back().kind));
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

bool HistoryManager::ApplyLinkAdd(const ChangeRecord& rec)
{
	PFile pFile = ResolveFile(rec.link.fileId, rec.link.filePath);
	if (NULL == pFile)
	{
		return false;
	}

	switch (rec.kind)
	{
	case ChangeKind::TagAddedToFile:
	case ChangeKind::TagRemovedFromFile:
	{
		Tag* const pTag = TagManager::instance().getTagById(rec.link.linkId);
		if (NULL == pTag) { return false; }
		pFile->addTag(pTag);
		return TagManager::instance().SaveFileTagsToDatabase(pFile);
	}
	case ChangeKind::AttributeAddedToFile:
	case ChangeKind::AttributeRemovedFromFile:
	{
		Attr* const pAttr = TagManager::instance().getAttributeById(rec.link.linkId);
		if (NULL == pAttr) { return false; }
		pFile->addAttribute(pAttr);
		return TagManager::instance().SaveFileAttributesToDatabase(pFile);
	}
	case ChangeKind::EntityAddedToFile:
	case ChangeKind::EntityRemovedFromFile:
	{
		Entity* const pEntity = TagManager::instance().getEntityById(rec.link.linkId);
		if (NULL == pEntity) { return false; }
		pFile->addEntity(pEntity);
		return TagManager::instance().SaveFileEntitiesToDatabase(pFile);
	}
	default:
		return false;
	}
}

bool HistoryManager::ApplyLinkRemove(const ChangeRecord& rec)
{
	PFile pFile = ResolveFile(rec.link.fileId, rec.link.filePath);
	if (NULL == pFile)
	{
		return false;
	}

	switch (rec.kind)
	{
	case ChangeKind::TagAddedToFile:
	case ChangeKind::TagRemovedFromFile:
	{
		Tag* const pTag = ResolveTagOnFile(pFile, rec.link.linkId);
		if (NULL == pTag) { return false; }
		pFile->removeTag(pTag);
		return TagManager::instance().RemoveFileTagFromDatabase(pFile, pTag);
	}
	case ChangeKind::AttributeAddedToFile:
	case ChangeKind::AttributeRemovedFromFile:
	{
		Attr* const pAttr = TagManager::instance().getAttributeById(rec.link.linkId);
		if (NULL == pAttr) { return false; }
		pFile->removeAttribute(pAttr);
		return TagManager::instance().RemoveFileAttributeFromDatabase(pFile, pAttr);
	}
	case ChangeKind::EntityAddedToFile:
	case ChangeKind::EntityRemovedFromFile:
	{
		Entity* const pEntity = TagManager::instance().getEntityById(rec.link.linkId);
		if (NULL == pEntity) { return false; }
		pFile->removeEntity(pEntity);
		return TagManager::instance().RemoveFileEntityFromDatabase(pFile, pEntity);
	}
	default:
		return false;
	}
}

bool HistoryManager::ApplyDeepDanbooruTrainSnapshot(const CAiTrainSnapshot& snapshot)
{
	return CAiManager::instance().ApplyTrainSnapshot(snapshot);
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

	/* Undo of an add is a remove; undo of a remove is an add. */
	case ChangeKind::TagAddedToFile:
	case ChangeKind::AttributeAddedToFile:
	case ChangeKind::EntityAddedToFile:
		bOk = ApplyLinkRemove(rec); 
		break;
	case ChangeKind::TagRemovedFromFile:
	case ChangeKind::AttributeRemovedFromFile:
	case ChangeKind::EntityRemovedFromFile:
		bOk = ApplyLinkAdd(rec); 
		break;
	case ChangeKind::DeepDanbooruTrain:
		bOk = ApplyDeepDanbooruTrainSnapshot(rec.ddTrain.before);
		break;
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

	/* Redo replays the action in its original direction. */
	case ChangeKind::TagAddedToFile:
	case ChangeKind::AttributeAddedToFile:
	case ChangeKind::EntityAddedToFile:
		bOk = ApplyLinkAdd(rec); 
		break;
	case ChangeKind::TagRemovedFromFile:
	case ChangeKind::AttributeRemovedFromFile:
	case ChangeKind::EntityRemovedFromFile:
		bOk = ApplyLinkRemove(rec); 
		break;
	case ChangeKind::DeepDanbooruTrain:
		bOk = ApplyDeepDanbooruTrainSnapshot(rec.ddTrain.after);
		break;
	}

	if (bOk)
	{
		m_records.push_back(rec);
	}
	return bOk;
}
