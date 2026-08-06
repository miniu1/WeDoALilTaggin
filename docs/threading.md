# Threading rules for backend managers

## Background workers

| Worker | Entry | Touches |
|--------|--------|---------|
| `InterrogateWorker` | `CAiManager::InterrogateAsync` | `CAiManager` → interrogation backends → `TagManager`, `DeepDanbooruConfig`, `CDeepDanbooruManager`, `TagFeedbackStore`, CLIP helpers |
| `AiModelStatusWorker` | `SettingsViewController` | `BuildAiModelStatusSnapshot` → same managers + CLIP collectors |

Async DeepDanbooru training (TAG-27) will use the same managers and must follow these rules.

## Shared lock

`AiThreadSafety::ManagersMutex()` (`src/Ai/AiThreadSafety.h`) is a process-wide
`std::recursive_mutex` covering:

1. `TagManager`
2. `DeepDanbooruConfig`
3. `CDeepDanbooruManager` (and the `CDeepDanbooruModel` facade)
4. `TagFeedbackStore`

One shared mutex is intentional: Config and the DD manager call into each other,
so separate per-manager locks would deadlock.

Public APIs on those types take `AiThreadSafety::Lock` at the boundary.
Private helpers do not lock; they run only under a locked public caller (no
internal worker threads). `CDeepDanbooruModel` needs no extra lock; it only
forwards to the manager.

## Rules

1. **Do not hold `AiThreadSafety::Lock` across `wxTheApp->CallAfter` or UI paint.**
   Copy results under the lock, unlock, then post to the UI thread.
2. **Do not hold the lock across slow external work** (Python/CLIP subprocess,
   large file copies). Snapshot inputs under the lock, then run the subprocess.
3. Reference-returning getters (`TagManager::tags()`, vocabulary `Tags()`, etc.)
   are only safe to use while the calling thread still holds `ManagersMutex`
   (directly or via a nested public API that took `Lock`). Prefer copying into
   locals/snapshots before unlock.
4. `CAiManager::EnsureDefaultModelBackends` keeps its own small mutex for
   one-time backend registration; manager data access still goes through
   `ManagersMutex`.
5. `CDeepDanbooruManager::SyncAndTrain` currently holds `ManagersMutex` for the
   full train (including Python). Training is already UI-synchronous; refine
   when TAG-27 lands so the lock is not held across the subprocess.

## Stress / manual checks

- Open Settings → AI Model (status worker) while interrogating a file.
- Edit tags on a file while status refresh is in flight.
- Reset AI model / clear catalog while status or interrogate is running
  (expect serialization, not crashes).
