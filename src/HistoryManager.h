#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include "Top.h" /* ENTITY_ID_T */

#include <string>
#include <vector>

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

class File; /* forward decl - full type only needed inside the .cpp */

enum class ChangeKind
{
	FileAdded,
	FileDeleted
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

/* One entry in the history log. */
struct ChangeRecord
{
	ChangeKind   kind;
	FileSnapshot file;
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

	/* The two primitives Undo / Redo are built from. They mutate the
	   TagManager catalog only and do not push anything onto either stack. */
	bool ApplyAdd   (const FileSnapshot& snapshot);
	bool ApplyDelete(const FileSnapshot& snapshot);

	std::vector<ChangeRecord> m_records;
	std::vector<ChangeRecord> m_redo;
};

#endif
