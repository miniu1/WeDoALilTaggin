#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include "Top.h" /* ENTITY_ID_T */

#include <string>
#include <vector>

#include <wx/string.h>

/* ========================================================================= */
/* ============================= HistoryManager ============================ */
/* ========================================================================= */
/* Records user-driven changes so each one can be inspected and (eventually)
   undone. v1 covers the two coarsest file-level mutations:
     - file added to the catalog
     - file removed from the catalog
   New mutation types should be added by extending ChangeKind and
   ChangeRecord and giving HistoryManager::Undo a new branch.

   The manager intentionally talks to the data layer (TagManager) rather
   than to any UI - callers are responsible for refreshing UI after Undo. */
/* ========================================================================= */

class File;      /* forward decl - full type only needed inside the .cpp */
class Tag;       /* forward decl - link operands resolved by id in the .cpp */
class Attribute; /* forward decl */
class Entity;    /* forward decl */

enum class ChangeKind
{
	FileAdded,
	FileDeleted,

	/* File-level association changes: a single tag / attribute / entity was
	   linked to (…AddedToFile) or unlinked from (…RemovedFromFile) one file.
	   These carry a FileLinkChange (see ChangeRecord::link) rather than a full
	   FileSnapshot. */
	TagAddedToFile,
	TagRemovedFromFile,
	AttributeAddedToFile,
	AttributeRemovedFromFile,
	EntityAddedToFile,
	EntityRemovedFromFile,

	/* DeepDanbooru sync+train completed successfully. Undo restores the pre-train
	   snapshot; redo restores the post-train snapshot. */
	DeepDanbooruTrain
};

struct DeepDanbooruTrainDbRowSnapshot
{
	std::string sMd5;
	bool        bRowExisted;
	std::string sTagString;
	int         nTagCountGeneral;
	std::string sFileExt;
};

struct DeepDanbooruTrainFileSnapshot
{
	std::string                    sCatalogFilePath;
	std::string                    sTrainingImagePath;
	bool                           bCopiedTrainingImage;
	DeepDanbooruTrainDbRowSnapshot dbRow;
};

struct DeepDanbooruTrainSnapshot
{
	std::string                         sModelBackupPath;
	std::string                         sTagsBackupPath;
	bool                                bHadModelBeforeTrain;
	std::vector<DeepDanbooruTrainFileSnapshot> files;
	std::vector<std::string>            tagsAddedToTagsTxt;
	std::vector<std::string>            pendingFilePaths;
	std::vector<std::string>            pendingTagNames;
	std::string                         sLastDdTrainAt;
	bool                                bLastTrainHeadOnly;
};

struct DeepDanbooruTrainHistoryPayload
{
	DeepDanbooruTrainSnapshot before;
	DeepDanbooruTrainSnapshot after;
};

/* Snapshot of a File at the moment a change is recorded. Captures everything
   needed to recreate the row + its junction links (tags / attributes /
   entities) on Undo. Stored by value so it stays valid even after the
   originating File* has been deleted. */
struct FileSnapshot
{
	ENTITY_ID_T              id;        /* DB id at snapshot time (may be INVALID_ID) */
	std::string              filePath;
	std::vector<ENTITY_ID_T> tagIds;
	std::vector<ENTITY_ID_T> attributeIds;
	std::vector<ENTITY_ID_T> entityIds;
};

/* Identifies one (file, linked-object) pair for a file-level association
   change. The file is located by id on undo/redo, with a path fallback for
   files that were re-created by an earlier undo (which assigns a fresh id).
   linkId is the id of the tag / attribute / entity that was added/removed. */
struct FileLinkChange
{
	ENTITY_ID_T fileId;
	std::string filePath;
	ENTITY_ID_T linkId;
};

/* One entry in the history log. Which payload is meaningful depends on `kind`:
   FileAdded / FileDeleted use `file`; the …ToFile / …FromFile kinds use
   `link`. */
struct ChangeRecord
{
	ChangeKind                      kind;
	FileSnapshot                    file;
	FileLinkChange                  link;
	DeepDanbooruTrainHistoryPayload ddTrain;
};

class HistoryManager
{
public:
	static HistoryManager& instance();

	HistoryManager(const HistoryManager&) = delete;
	HistoryManager& operator=(const HistoryManager&) = delete;
	HistoryManager(HistoryManager&&) = delete;
	HistoryManager& operator=(HistoryManager&&) = delete;

	/* Append a ChangeKind::FileAdded record. Call after the file has been
	   committed to the database (so its id is set). */
	void RecordFileAdded(const File* pFile);

	/* Append a ChangeKind::FileDeleted record. Must be called BEFORE
	   TagManager::DeleteFileFromDatabase / removeFile, while the File
	   instance and its junction links still exist in memory. */
	void RecordFileDeleted(const File* pFile);

	/* Two-phase variant for callers that want to commit only on success:
	     FileSnapshot snap = HistoryManager::CaptureFile(pFile);
	     if (...DeleteFileFromDatabase + removeFile succeed...)
	         HistoryManager::instance().RecordFileDeleted(snap);
	   `CaptureFile` is safe to call any time pFile is still valid; storing
	   the result decouples snapshot timing from history commit timing. */
	static FileSnapshot CaptureFile(const File* pFile);
	void RecordFileDeleted(const FileSnapshot& snapshot);

	/* File-level association changes. Each records that a single tag /
	   attribute / entity was linked to (Record…AddedToFile) or unlinked from
	   (Record…RemovedFromFile) pFile, so the action can be undone/redone.
	   Call after the in-memory + database mutation has been applied; the
	   operands must still have valid ids at call time. */
	void RecordTagAddedToFile        (const File* pFile, const Tag* pTag);
	void RecordTagRemovedFromFile    (const File* pFile, const Tag* pTag);
	void RecordAttributeAddedToFile  (const File* pFile, const Attribute* pAttr);
	void RecordAttributeRemovedFromFile(const File* pFile, const Attribute* pAttr);
	void RecordEntityAddedToFile     (const File* pFile, const Entity* pEntity);
	void RecordEntityRemovedFromFile (const File* pFile, const Entity* pEntity);

	void RecordDeepDanbooruTrain(const DeepDanbooruTrainHistoryPayload& payload);

	/* Pop the most recent record and apply its inverse via TagManager.
	   The popped record is moved onto the redo stack so a subsequent
	   Redo() call can replay it. Returns true if a record was undone.
	   The caller should refresh any UI that reflects the catalog (e.g.
	   FilesPanel) after a successful undo - HistoryManager intentionally
	   does not touch wx widgets. */
	bool Undo();

	/* Pop the most recent record from the redo stack and re-apply it
	   forward. The replayed record goes back onto the undo stack.
	   Returns true if anything was redone. */
	bool Redo();

	bool   CanUndo() const;
	bool   CanRedo() const;
	size_t Size()    const;
	void   Clear();

	/* Localized menu labels including the next action name when available. */
	wxString GetUndoMenuLabel() const;
	wxString GetRedoMenuLabel() const;

	/* Read-only view of the recorded changes (oldest first). Useful for
	   future debug / inspection UI. */
	const std::vector<ChangeRecord>& Records() const;

private:
	HistoryManager() = default;
	~HistoryManager() = default;

	/* Push a new user-driven record. Clears the redo stack because any
	   pending "future" history would no longer be reachable after a new
	   divergent action. */
	void PushUserRecord(const ChangeRecord& rec);

	/* Append a file-level association record (shared by the six public
	   Record…ToFile / …FromFile entry points). */
	void RecordFileLink(ChangeKind kind, const File* pFile, ENTITY_ID_T linkId);

	/* The primitives Undo / Redo are built from. They mutate the TagManager
	   catalog only and do not push anything onto either stack. */
	bool ApplyAdd   (const FileSnapshot& snapshot);
	bool ApplyDelete(const FileSnapshot& snapshot);

	/* Add / remove the single association described by `rec` (which file,
	   which tag/attribute/entity, inferred from rec.kind) and persist it.
	   Used by Undo/Redo to invert or replay a …ToFile / …FromFile record. */
	bool ApplyLinkAdd   (const ChangeRecord& rec);
	bool ApplyLinkRemove(const ChangeRecord& rec);
	bool ApplyDeepDanbooruTrainSnapshot(const DeepDanbooruTrainSnapshot& snapshot);

	wxString ActionLabelForKind(ChangeKind kind) const;

	std::vector<ChangeRecord> m_records;
	std::vector<ChangeRecord> m_redo;
};

#endif
