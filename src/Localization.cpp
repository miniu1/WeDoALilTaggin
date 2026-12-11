#include "Localization.h"

#include <wx/fileconf.h>
#include <wx/xml/xml.h>
#include "logging/Logging.h"

namespace {

const wxChar* const LOCALIZATION_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const LOCALIZATION_CONFIG_GROUP = wxT("localization");
const wxChar* const LOCALIZATION_CONFIG_KEY   = wxT("language");

struct StringEntry
{
	STRING_ID     id;
	const wxChar* key;
	const wxChar* english;
};

static const StringEntry kStringTable[] = {
	{ STRING_ID::STR_KIND_TAG, wxT("STR_KIND_TAG"), wxT("Tag") },
	{ STRING_ID::STR_KIND_ATTRIBUTE, wxT("STR_KIND_ATTRIBUTE"), wxT("Attribute") },
	{ STRING_ID::STR_KIND_ENTITY, wxT("STR_KIND_ENTITY"), wxT("Entity") },
	{ STRING_ID::STR_KIND_FILE, wxT("STR_KIND_FILE"), wxT("File") },
	{ STRING_ID::STR_APP_TITLE, wxT("STR_APP_TITLE"), wxT("Taggin") },
	{ STRING_ID::STR_STATUS_DEFAULT, wxT("STR_STATUS_DEFAULT"), wxT("We do a lil' Taggin") },
	{ STRING_ID::STR_STATUS_UNDO, wxT("STR_STATUS_UNDO"), wxT("Undo") },
	{ STRING_ID::STR_STATUS_REDO, wxT("STR_STATUS_REDO"), wxT("Redo") },
	{ STRING_ID::STR_SEARCH_TOGGLE_TOOLTIP, wxT("STR_SEARCH_TOGGLE_TOOLTIP"), wxT("Search") },
	{ STRING_ID::STR_ABOUT_MESSAGE, wxT("STR_ABOUT_MESSAGE"), wxT("We do a lil' Taggin here") },
	{ STRING_ID::STR_ABOUT_TITLE, wxT("STR_ABOUT_TITLE"), wxT("About Taggin") },
	{ STRING_ID::STR_ADD_FILE_DIALOG_TITLE, wxT("STR_ADD_FILE_DIALOG_TITLE"), wxT("Add a file") },
	{ STRING_ID::STR_ADD_FILE_FILTER_ALL_SUPPORTED, wxT("STR_ADD_FILE_FILTER_ALL_SUPPORTED"), wxT("All supported files") },
	{ STRING_ID::STR_ADD_FILE_FILTER_ALL_FILES, wxT("STR_ADD_FILE_FILTER_ALL_FILES"), wxT("All files") },
	{ STRING_ID::STR_MEDIA_KIND_IMAGES, wxT("STR_MEDIA_KIND_IMAGES"), wxT("Images") },
	{ STRING_ID::STR_MEDIA_KIND_AUDIO, wxT("STR_MEDIA_KIND_AUDIO"), wxT("Audio") },
	{ STRING_ID::STR_MEDIA_KIND_VIDEO, wxT("STR_MEDIA_KIND_VIDEO"), wxT("Video") },
	{ STRING_ID::STR_TIMELINE_DURATION_UNKNOWN, wxT("STR_TIMELINE_DURATION_UNKNOWN"), wxT("duration unknown") },
	{ STRING_ID::STR_TIMELINE_ADD_SPAN, wxT("STR_TIMELINE_ADD_SPAN"), wxT("Add span…") },
	{ STRING_ID::STR_TIMELINE_EDIT_SPAN, wxT("STR_TIMELINE_EDIT_SPAN"), wxT("Edit span…") },
	{ STRING_ID::STR_TIMELINE_DELETE_SPAN, wxT("STR_TIMELINE_DELETE_SPAN"), wxT("Delete span") },
	{ STRING_ID::STR_TIMELINE_START_LABEL, wxT("STR_TIMELINE_START_LABEL"), wxT("Start (m:ss or ms)") },
	{ STRING_ID::STR_TIMELINE_END_LABEL, wxT("STR_TIMELINE_END_LABEL"), wxT("End (m:ss or ms)") },
	{ STRING_ID::STR_TIMELINE_PICK_TAG, wxT("STR_TIMELINE_PICK_TAG"), wxT("Tag for span") },
	{ STRING_ID::STR_TIMELINE_INVALID_RANGE, wxT("STR_TIMELINE_INVALID_RANGE"), wxT("Invalid time range.") },
	{ STRING_ID::STR_TAG_SPAN_POPUP_EMPTY, wxT("STR_TAG_SPAN_POPUP_EMPTY"), wxT("No timed parts") },
	{ STRING_ID::STR_MEDIA_KIND_DOCUMENTS, wxT("STR_MEDIA_KIND_DOCUMENTS"), wxT("Documents") },
	{ STRING_ID::STR_MENU_FILE, wxT("STR_MENU_FILE"), wxT("&File") },
	{ STRING_ID::STR_MENU_EDIT, wxT("STR_MENU_EDIT"), wxT("&Edit") },
	{ STRING_ID::STR_MENU_VIEW, wxT("STR_MENU_VIEW"), wxT("&View") },
	{ STRING_ID::STR_MENU_TRAIN, wxT("STR_MENU_TRAIN"), wxT("&Train") },
	{ STRING_ID::STR_MENU_HELP, wxT("STR_MENU_HELP"), wxT("&Help") },
	{ STRING_ID::STR_MENU_ADD_FILE, wxT("STR_MENU_ADD_FILE"), wxT("&Add File") },
	{ STRING_ID::STR_MENU_UNDO, wxT("STR_MENU_UNDO"), wxT("&Undo\tCtrl+Z") },
	{ STRING_ID::STR_MENU_REDO, wxT("STR_MENU_REDO"), wxT("&Redo\tCtrl+Y") },
	{ STRING_ID::STR_MENU_UNDO_ACTION_FMT, wxT("STR_MENU_UNDO_ACTION_FMT"), wxT("&Undo %s\tCtrl+Z") },
	{ STRING_ID::STR_MENU_REDO_ACTION_FMT, wxT("STR_MENU_REDO_ACTION_FMT"), wxT("&Redo %s\tCtrl+Y") },
	{ STRING_ID::STR_HISTORY_ACTION_ADD_FILE, wxT("STR_HISTORY_ACTION_ADD_FILE"), wxT("Add File") },
	{ STRING_ID::STR_HISTORY_ACTION_REMOVE_FILE, wxT("STR_HISTORY_ACTION_REMOVE_FILE"), wxT("Remove File") },
	{ STRING_ID::STR_HISTORY_ACTION_ADD_TAG, wxT("STR_HISTORY_ACTION_ADD_TAG"), wxT("Add Tag") },
	{ STRING_ID::STR_HISTORY_ACTION_REMOVE_TAG, wxT("STR_HISTORY_ACTION_REMOVE_TAG"), wxT("Remove Tag") },
	{ STRING_ID::STR_HISTORY_ACTION_ADD_ATTRIBUTE, wxT("STR_HISTORY_ACTION_ADD_ATTRIBUTE"), wxT("Add Attribute") },
	{ STRING_ID::STR_HISTORY_ACTION_REMOVE_ATTRIBUTE, wxT("STR_HISTORY_ACTION_REMOVE_ATTRIBUTE"), wxT("Remove Attribute") },
	{ STRING_ID::STR_HISTORY_ACTION_ADD_ENTITY, wxT("STR_HISTORY_ACTION_ADD_ENTITY"), wxT("Add Entity") },
	{ STRING_ID::STR_HISTORY_ACTION_REMOVE_ENTITY, wxT("STR_HISTORY_ACTION_REMOVE_ENTITY"), wxT("Remove Entity") },
	{ STRING_ID::STR_HISTORY_ACTION_TRAIN_DEEPDANBOORU, wxT("STR_HISTORY_ACTION_TRAIN_DEEPDANBOORU"), wxT("Train DeepDanbooru") },
	{ STRING_ID::STR_MENU_CATALOG, wxT("STR_MENU_CATALOG"), wxT("&Catalog") },
	{ STRING_ID::STR_MENU_LIBRARY, wxT("STR_MENU_LIBRARY"), wxT("&Library\tCtrl+L") },
	{ STRING_ID::STR_MENU_SETTINGS, wxT("STR_MENU_SETTINGS"), wxT("&Settings") },
	{ STRING_ID::STR_MENU_DARK_MODE, wxT("STR_MENU_DARK_MODE"), wxT("&Dark Mode") },
	{ STRING_ID::STR_MENU_TRAIN_DEEPDANBOORU, wxT("STR_MENU_TRAIN_DEEPDANBOORU"), wxT("&Train DeepDanbooru") },
	{ STRING_ID::STR_SIDEBAR_CATALOG, wxT("STR_SIDEBAR_CATALOG"), wxT("Catalog") },
	{ STRING_ID::STR_SIDEBAR_LIBRARY, wxT("STR_SIDEBAR_LIBRARY"), wxT("Library") },
	{ STRING_ID::STR_SIDEBAR_SETTINGS, wxT("STR_SIDEBAR_SETTINGS"), wxT("Settings") },
	{ STRING_ID::STR_SIDEBAR_COLLAPSE_TOOLTIP, wxT("STR_SIDEBAR_COLLAPSE_TOOLTIP"), wxT("Collapse sidebar") },
	{ STRING_ID::STR_SIDEBAR_EXPAND_TOOLTIP, wxT("STR_SIDEBAR_EXPAND_TOOLTIP"), wxT("Expand sidebar") },
	{ STRING_ID::STR_DD_TRAIN_TITLE, wxT("STR_DD_TRAIN_TITLE"), wxT("Train DeepDanbooru") },
	{ STRING_ID::STR_DD_TRAIN_INTRO, wxT("STR_DD_TRAIN_INTRO"), wxT("Review the project and pending changes below, then start training when ready.") },
	{ STRING_ID::STR_DD_TRAIN_PROJECT_SECTION, wxT("STR_DD_TRAIN_PROJECT_SECTION"), wxT("Project") },
	{ STRING_ID::STR_DD_TRAIN_PATHS_SECTION, wxT("STR_DD_TRAIN_PATHS_SECTION"), wxT("Training paths") },
	{ STRING_ID::STR_DD_TRAIN_PENDING_SECTION, wxT("STR_DD_TRAIN_PENDING_SECTION"), wxT("Pending changes") },
	{ STRING_ID::STR_DD_TRAIN_MODEL_LABEL, wxT("STR_DD_TRAIN_MODEL_LABEL"), wxT("Model file:") },
	{ STRING_ID::STR_DD_TRAIN_MODEL_EXISTS, wxT("STR_DD_TRAIN_MODEL_EXISTS"), wxT("(incremental fine-tune)") },
	{ STRING_ID::STR_DD_TRAIN_MODEL_MISSING, wxT("STR_DD_TRAIN_MODEL_MISSING"), wxT("(not found — train from scratch)") },
	{ STRING_ID::STR_DD_TRAIN_FILES_LABEL, wxT("STR_DD_TRAIN_FILES_LABEL"), wxT("Select files to train:") },
	{ STRING_ID::STR_DD_TRAIN_TAGS_LABEL, wxT("STR_DD_TRAIN_TAGS_LABEL"), wxT("New tags for tags.txt:") },
	{ STRING_ID::STR_DD_TRAIN_PENDING_SUMMARY_FMT, wxT("STR_DD_TRAIN_PENDING_SUMMARY_FMT"), wxT("%d of %d pending file(s) selected; %d new tag(s) on selection.") },
	{ STRING_ID::STR_DD_TRAIN_NO_PENDING, wxT("STR_DD_TRAIN_NO_PENDING"), wxT("No pending file or tag changes.") },
	{ STRING_ID::STR_DD_TRAIN_BLOCKED, wxT("STR_DD_TRAIN_BLOCKED"), wxT("No pending file or tag changes. Sync new files or tags before training.") },
	{ STRING_ID::STR_DD_TRAIN_PARAMS_SECTION, wxT("STR_DD_TRAIN_PARAMS_SECTION"), wxT("Training parameters") },
	{ STRING_ID::STR_DD_TRAIN_PARAMS_RATIONALE_FMT, wxT("STR_DD_TRAIN_PARAMS_RATIONALE_FMT"), wxT("%d pending file(s), %d new tag(s), %d images in training DB — recommended settings below.") },
	{ STRING_ID::STR_DD_TRAIN_EPOCHS_LABEL, wxT("STR_DD_TRAIN_EPOCHS_LABEL"), wxT("Epochs:") },
	{ STRING_ID::STR_DD_TRAIN_LR_LABEL, wxT("STR_DD_TRAIN_LR_LABEL"), wxT("Learning rate:") },
	{ STRING_ID::STR_DD_TRAIN_HEAD_ONLY_LABEL, wxT("STR_DD_TRAIN_HEAD_ONLY_LABEL"), wxT("Head-only training (freeze backbone)") },
	{ STRING_ID::STR_DD_TRAIN_NEW_IMAGES_ONLY_LABEL, wxT("STR_DD_TRAIN_NEW_IMAGES_ONLY_LABEL"), wxT("Train on pending images only") },
	{ STRING_ID::STR_DD_TRAIN_RESET_PARAMS_BTN, wxT("STR_DD_TRAIN_RESET_PARAMS_BTN"), wxT("Reset to recommended") },
	{ STRING_ID::STR_DD_TRAIN_STEPS_NOTE, wxT("STR_DD_TRAIN_STEPS_NOTE"), wxT("Training will copy queued images, update the database and tags.txt, expand the model if needed, then run train-project. For small feedback batches, head-only mode updates just the tag classifier and skips old checkpoints. This may take a long time and the app will be busy until it finishes.") },
	{ STRING_ID::STR_DD_TRAIN_START_BTN, wxT("STR_DD_TRAIN_START_BTN"), wxT("Start training") },
	{ STRING_ID::STR_DD_TRAIN_BUSY, wxT("STR_DD_TRAIN_BUSY"), wxT("Training DeepDanbooru model...") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_BLOCKED, wxT("STR_DD_TRAIN_READINESS_BLOCKED"), wxT("No pending file or tag changes.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FMT, wxT("STR_DD_TRAIN_READINESS_INSUFFICIENT_FMT"), wxT("Not enough samples to train safely. New tag \"%s\" has only %d positive example(s) in the selected batch (need %d+ for head-only). Select more files or tag more images first.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_FILES_FMT, wxT("STR_DD_TRAIN_READINESS_INSUFFICIENT_FILES_FMT"), wxT("Not enough selected files for fine-tune (need at least %d; you have %d). Select more tagged files first.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_INSUFFICIENT_EXISTING_FMT, wxT("STR_DD_TRAIN_READINESS_INSUFFICIENT_EXISTING_FMT"), wxT("Not enough samples to fine-tune safely. Existing tag \"%s\" appears on only %d selected image(s) (need %d+). Select more files that share this tag.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_FMT, wxT("STR_DD_TRAIN_READINESS_MARGINAL_FMT"), wxT("%d selected file(s) — head-only recommended. Partial fine-tune would suit this batch size but is not supported yet.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_SMALL_FMT, wxT("STR_DD_TRAIN_READINESS_MARGINAL_SMALL_FMT"), wxT("%d selected file(s) — below the recommended batch size (%d+) for confident head-only fine-tune.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_NEW_TAG_FMT, wxT("STR_DD_TRAIN_READINESS_MARGINAL_NEW_TAG_FMT"), wxT("%d selected file(s); scarcest new tag \"%s\" has only %d positive example(s) (recommended %d+).") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_EXISTING_FMT, wxT("STR_DD_TRAIN_READINESS_MARGINAL_EXISTING_FMT"), wxT("%d selected file(s); scarcest existing tag \"%s\" appears on only %d image(s) (recommended %d+ for fine-tune).") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_MARGINAL_DB_FMT, wxT("STR_DD_TRAIN_READINESS_MARGINAL_DB_FMT"), wxT("%d selected file(s) — training DB is still small (%d images). Head-only is strongly recommended.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_GOOD_FMT, wxT("STR_DD_TRAIN_READINESS_GOOD_FMT"), wxT("%d selected file(s); scarcest new tag has %d positive example(s) — adequate for incremental training.") },
	{ STRING_ID::STR_DD_TRAIN_READINESS_GOOD_FINETUNE_FMT, wxT("STR_DD_TRAIN_READINESS_GOOD_FINETUNE_FMT"), wxT("%d selected file(s); scarcest existing tag appears on %d image(s) — adequate for vocabulary fine-tune.") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_BLOCKED, wxT("STR_DD_TRAIN_ASSESSMENT_TIER_BLOCKED"), wxT("Blocked") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_INSUFFICIENT, wxT("STR_DD_TRAIN_ASSESSMENT_TIER_INSUFFICIENT"), wxT("Insufficient") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_MARGINAL, wxT("STR_DD_TRAIN_ASSESSMENT_TIER_MARGINAL"), wxT("Marginal") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_TIER_GOOD, wxT("STR_DD_TRAIN_ASSESSMENT_TIER_GOOD"), wxT("Good") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_BTN, wxT("STR_DD_TRAIN_ASSESSMENT_HELP_BTN"), wxT("?") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_GUIDE, wxT("STR_DD_TRAIN_ASSESSMENT_HELP_GUIDE"), wxT("Training readiness estimates how suitable your current file selection is.\n\nBlocked — Nothing to train, or no files selected. Start is disabled.\n\nInsufficient — Too few files or too little per-tag coverage. Start is disabled until you select more files or add tags to more images.\n\nMarginal — Training is allowed, but the batch is small or some tags are thinly represented. Results may be weak; add more examples if you can.\n\nGood — Meets recommended file and per-tag minimums for the suggested training mode.") },
	{ STRING_ID::STR_DD_TRAIN_ASSESSMENT_HELP_CURRENT_FMT, wxT("STR_DD_TRAIN_ASSESSMENT_HELP_CURRENT_FMT"), wxT("Your status: %s — %s") },
	{ STRING_ID::STR_DD_TRAIN_SUPERVISION_WARNING, wxT("STR_DD_TRAIN_SUPERVISION_WARNING"), wxT("Note: Labels on the selected files come only from accepted interrogation suggestions (no manual tags or rejections). Training may add little new signal and can reinforce what the model already predicts. Consider manual corrections or reviewing suggestions before training.") },
	{ STRING_ID::STR_DD_TRAIN_MODE_SECTION, wxT("STR_DD_TRAIN_MODE_SECTION"), wxT("Recommended training mode") },
	{ STRING_ID::STR_DD_TRAIN_MODE_RECOMMENDED_FMT, wxT("STR_DD_TRAIN_MODE_RECOMMENDED_FMT"), wxT("Recommended: %s (%s)") },
	{ STRING_ID::STR_DD_TRAIN_MODE_PARTIAL_ADVISORY, wxT("STR_DD_TRAIN_MODE_PARTIAL_ADVISORY"), wxT("Partial backbone fine-tune (last ResNet stages) would be ideal for this batch size but is not available yet — using head-only.") },
	{ STRING_ID::STR_DD_TRAIN_MODE_HEAD_ONLY_NOTE, wxT("STR_DD_TRAIN_MODE_HEAD_ONLY_NOTE"), wxT("Head-only: augmentation disabled; only the tag classifier layer trains.") },
	{ STRING_ID::STR_DD_TRAIN_MODE_FULL_WARNING, wxT("STR_DD_TRAIN_MODE_FULL_WARNING"), wxT("Full fine-tune needs %d+ pending files and %d+ positives per affected tag. Reduce scope or use head-only.") },
	{ STRING_ID::STR_DD_TRAIN_FEEDBACK_SECTION, wxT("STR_DD_TRAIN_FEEDBACK_SECTION"), wxT("Interrogation feedback (latest session per file)") },
	{ STRING_ID::STR_DD_TRAIN_FEEDBACK_SUMMARY_FMT, wxT("STR_DD_TRAIN_FEEDBACK_SUMMARY_FMT"), wxT("%d file(s) with feedback; %d accept / %d reject pairs; %d file(s) since last train.") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_SECTION, wxT("STR_DD_TRAIN_TAG_COVERAGE_SECTION"), wxT("Tags on selected files") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_INTRO_FMT, wxT("STR_DD_TRAIN_TAG_COVERAGE_INTRO_FMT"), wxT("New tags on selected files need at least %d image(s) each to enable Start (%d+ recommended). Existing tags need at least %d image(s) each to fine-tune (%d+ recommended). Tags below these counts are listed below.") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_WORST_FMT, wxT("STR_DD_TRAIN_TAG_COVERAGE_WORST_FMT"), wxT("Scarcest new tag: \"%s\" on %d of %d selected image(s) (need %d+ for head-only).") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_WORST_EXISTING_FMT, wxT("STR_DD_TRAIN_TAG_COVERAGE_WORST_EXISTING_FMT"), wxT("Scarcest existing tag: \"%s\" on %d of %d selected image(s) (need %d+ to fine-tune).") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_HIDDEN_FMT, wxT("STR_DD_TRAIN_TAG_COVERAGE_HIDDEN_FMT"), wxT("%d other tag(s) already meet recommended coverage on your selection and are omitted.") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_FMT, wxT("STR_DD_TRAIN_TAG_COVERAGE_FMT"), wxT("%s — %d / %d selected image(s)%s") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NEW_SUFFIX, wxT("STR_DD_TRAIN_TAG_COVERAGE_NEW_SUFFIX"), wxT(" (new tag)") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_BELOW_MIN_SUFFIX, wxT("STR_DD_TRAIN_TAG_COVERAGE_BELOW_MIN_SUFFIX"), wxT(" — below minimum (blocks Start)") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_EXISTING_THIN_SUFFIX, wxT("STR_DD_TRAIN_TAG_COVERAGE_EXISTING_THIN_SUFFIX"), wxT(" — thin coverage (Marginal)") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_DEFERRED_FMT, wxT("STR_DD_TRAIN_TAG_COVERAGE_DEFERRED_FMT"), wxT("%d pending new tag(s) are not on any selected file — they stay in the queue and are not taught this run.") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NONE_ON_SELECTION, wxT("STR_DD_TRAIN_TAG_COVERAGE_NONE_ON_SELECTION"), wxT("No tags in this batch need attention for the current selection.") },
	{ STRING_ID::STR_DD_TRAIN_TAG_COVERAGE_NO_NEW_ON_SELECTION, wxT("STR_DD_TRAIN_TAG_COVERAGE_NO_NEW_ON_SELECTION"), wxT("No new tags on selected files — this run only updates existing labels.") },
	{ STRING_ID::STR_DD_TRAIN_SELECT_ALL_BTN, wxT("STR_DD_TRAIN_SELECT_ALL_BTN"), wxT("Select all") },
	{ STRING_ID::STR_DD_TRAIN_SELECT_NONE_BTN, wxT("STR_DD_TRAIN_SELECT_NONE_BTN"), wxT("Select none") },
	{ STRING_ID::STR_DD_TRAIN_SELECT_TRAINABLE_BTN, wxT("STR_DD_TRAIN_SELECT_TRAINABLE_BTN"), wxT("Select trainable") },
	{ STRING_ID::STR_DD_TRAIN_FILE_STATUS_READY, wxT("STR_DD_TRAIN_FILE_STATUS_READY"), wxT("Ready") },
	{ STRING_ID::STR_DD_TRAIN_FILE_STATUS_BLOCKED_FMT, wxT("STR_DD_TRAIN_FILE_STATUS_BLOCKED_FMT"), wxT("insufficient coverage: %s") },
	{ STRING_ID::STR_DD_TRAIN_FILE_STATUS_NO_DATA, wxT("STR_DD_TRAIN_FILE_STATUS_NO_DATA"), wxT("no training data (untagged)") },
	{ STRING_ID::STR_DD_TRAIN_FILE_STATUS_NOT_SELECTED, wxT("STR_DD_TRAIN_FILE_STATUS_NOT_SELECTED"), wxT("not selected") },
	{ STRING_ID::STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_LABEL, wxT("STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_LABEL"), wxT("Allow ineligible files") },
	{ STRING_ID::STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_TOOLTIP, wxT("STR_DD_TRAIN_OVERRIDE_SAFEGUARDS_TOOLTIP"), wxT("For experienced users only. Allows selecting untagged files and files whose new tags lack enough examples in the batch. Excluded by default because they provide no useful labels or can weaken training.") },
	{ STRING_ID::STR_DD_TRAIN_SELECTED_SUMMARY_FMT, wxT("STR_DD_TRAIN_SELECTED_SUMMARY_FMT"), wxT("%d of %d pending file(s) selected; %d new tag(s) on selection will be synced before training.") },
	{ STRING_ID::STR_DD_TRAIN_NO_FILES_SELECTED, wxT("STR_DD_TRAIN_NO_FILES_SELECTED"), wxT("Select at least one file to train.") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_SECTION, wxT("STR_DD_TRAIN_OUTCOME_SECTION"), wxT("Training outcome") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_INTRO, wxT("STR_DD_TRAIN_OUTCOME_INTRO"), wxT("Based on your file selection, this run will:") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_SUMMARY_FMT, wxT("STR_DD_TRAIN_OUTCOME_SUMMARY_FMT"), wxT("%d new tag(s) added to tags.txt; %d existing tag(s) fine-tuned from %d selected file(s).") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_NONE, wxT("STR_DD_TRAIN_OUTCOME_NONE"), wxT("Select files above to preview which tags will be learned or updated.") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_EXPAND_NOTE, wxT("STR_DD_TRAIN_OUTCOME_EXPAND_NOTE"), wxT("New tags expand the model head automatically when tags.txt outgrows the current classifier.") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_NEW_LABEL, wxT("STR_DD_TRAIN_OUTCOME_NEW_LABEL"), wxT("New tags (added to tags.txt):") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_FINETUNE_LABEL, wxT("STR_DD_TRAIN_OUTCOME_FINETUNE_LABEL"), wxT("Existing tags (classifier fine-tuned):") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_TAG_ROW_FMT, wxT("STR_DD_TRAIN_OUTCOME_TAG_ROW_FMT"), wxT("%s — %d selected image(s)") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_NO_NEW, wxT("STR_DD_TRAIN_OUTCOME_NO_NEW"), wxT("No new tags on this selection.") },
	{ STRING_ID::STR_DD_TRAIN_OUTCOME_NO_FINETUNE, wxT("STR_DD_TRAIN_OUTCOME_NO_FINETUNE"), wxT("No existing tags on this selection.") },
	{ STRING_ID::STR_SETTINGS_TITLE, wxT("STR_SETTINGS_TITLE"), wxT("Settings") },
	{ STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE, wxT("STR_SETTINGS_CATEGORY_LANGUAGE"), wxT("Language") },
	{ STRING_ID::STR_SETTINGS_LANGUAGE_LABEL, wxT("STR_SETTINGS_LANGUAGE_LABEL"), wxT("Language:") },
	{ STRING_ID::STR_SETTINGS_RESTART_NOTE, wxT("STR_SETTINGS_RESTART_NOTE"), wxT("Language changes take effect after you restart the application.") },
	{ STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL, wxT("STR_SETTINGS_CATEGORY_AI_MODEL"), wxT("AI model") },
	{ STRING_ID::STR_SETTINGS_DD_SECTION, wxT("STR_SETTINGS_DD_SECTION"), wxT("DeepDanbooru") },
	{ STRING_ID::STR_SETTINGS_CLIP_SECTION, wxT("STR_SETTINGS_CLIP_SECTION"), wxT("CLIP") },
	{ STRING_ID::STR_SETTINGS_DD_ROOT_LABEL, wxT("STR_SETTINGS_DD_ROOT_LABEL"), wxT("DeepDanbooru root:") },
	{ STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL, wxT("STR_SETTINGS_DD_PROJECT_LABEL"), wxT("Project folder:") },
	{ STRING_ID::STR_SETTINGS_DD_PYTHON_LABEL, wxT("STR_SETTINGS_DD_PYTHON_LABEL"), wxT("Python executable:") },
	{ STRING_ID::STR_SETTINGS_DD_DATABASE_LABEL, wxT("STR_SETTINGS_DD_DATABASE_LABEL"), wxT("Training database:") },
	{ STRING_ID::STR_SETTINGS_DD_IMAGES_LABEL, wxT("STR_SETTINGS_DD_IMAGES_LABEL"), wxT("Training images folder:") },
	{ STRING_ID::STR_SETTINGS_DD_THRESHOLD_LABEL, wxT("STR_SETTINGS_DD_THRESHOLD_LABEL"), wxT("Default tag threshold:") },
	{ STRING_ID::STR_SETTINGS_DD_EXPANDED_THRESHOLD_LABEL, wxT("STR_SETTINGS_DD_EXPANDED_THRESHOLD_LABEL"), wxT("New tag threshold (post-expand):") },
	{ STRING_ID::STR_SETTINGS_DD_AUTO_ADD_LABEL, wxT("STR_SETTINGS_DD_AUTO_ADD_LABEL"), wxT("Auto-add all interrogation suggestions") },
	{ STRING_ID::STR_SETTINGS_DD_INTERROGATE_MODEL_LABEL, wxT("STR_SETTINGS_DD_INTERROGATE_MODEL_LABEL"), wxT("Interrogation model (from project.json):") },
	{ STRING_ID::STR_SETTINGS_DD_INTERROGATE_MODEL_TYPE_FMT, wxT("STR_SETTINGS_DD_INTERROGATE_MODEL_TYPE_FMT"), wxT("Type: %s") },
	{ STRING_ID::STR_SETTINGS_DD_INTERROGATE_MODEL_EXISTS, wxT("STR_SETTINGS_DD_INTERROGATE_MODEL_EXISTS"), wxT("(file found)") },
	{ STRING_ID::STR_SETTINGS_DD_INTERROGATE_MODEL_MISSING, wxT("STR_SETTINGS_DD_INTERROGATE_MODEL_MISSING"), wxT("(file not found — interrogation may fail)") },
	{ STRING_ID::STR_SETTINGS_DD_INTERROGATE_NO_PROJECT_JSON, wxT("STR_SETTINGS_DD_INTERROGATE_NO_PROJECT_JSON"), wxT("project.json not found; defaulting to type resnet_custom_v2") },
	{ STRING_ID::STR_SETTINGS_DD_INTERROGATE_UNCONFIGURED, wxT("STR_SETTINGS_DD_INTERROGATE_UNCONFIGURED"), wxT("Set DeepDanbooru root and project folder above.") },
	{ STRING_ID::STR_SETTINGS_DD_NOTE, wxT("STR_SETTINGS_DD_NOTE"), wxT("For personal training sets, set minimum_tag_count to 1 in project.json.") },
	{ STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_LABEL, wxT("STR_SETTINGS_INTERROGATE_BACKEND_LABEL"), wxT("Interrogation backend:") },
	{ STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_BOTH, wxT("STR_SETTINGS_INTERROGATE_BACKEND_BOTH"), wxT("Hybrid (Primary + CLIP)") },
	{ STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_DD, wxT("STR_SETTINGS_INTERROGATE_BACKEND_DD"), wxT("Primary only") },
	{ STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_CLIP, wxT("STR_SETTINGS_INTERROGATE_BACKEND_CLIP"), wxT("CLIP only") },
	{ STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_LABEL, wxT("STR_SETTINGS_PRIMARY_IMAGE_BACKEND_LABEL"), wxT("Primary image tagger:") },
	{ STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_WD, wxT("STR_SETTINGS_PRIMARY_IMAGE_BACKEND_WD"), wxT("WD-v3 (SmilingWolf)") },
	{ STRING_ID::STR_SETTINGS_PRIMARY_IMAGE_BACKEND_DD, wxT("STR_SETTINGS_PRIMARY_IMAGE_BACKEND_DD"), wxT("DeepDanbooru") },
	{ STRING_ID::STR_SETTINGS_CLIP_THRESHOLD_LABEL, wxT("STR_SETTINGS_CLIP_THRESHOLD_LABEL"), wxT("CLIP similarity threshold:") },
	{ STRING_ID::STR_SETTINGS_CLIP_SCRIPTS_LABEL, wxT("STR_SETTINGS_CLIP_SCRIPTS_LABEL"), wxT("CLIP scripts folder (optional):") },
	{ STRING_ID::STR_SETTINGS_CLIP_PROMOTE_COUNT_LABEL, wxT("STR_SETTINGS_CLIP_PROMOTE_COUNT_LABEL"), wxT("Promote CLIP tag after accepts:") },
	{ STRING_ID::STR_SETTINGS_CLIP_AUTO_PROMOTE_LABEL, wxT("STR_SETTINGS_CLIP_AUTO_PROMOTE_LABEL"), wxT("Auto-promote stable CLIP tags to Danbooru vocabulary") },
	{ STRING_ID::STR_SETTINGS_CLIP_INTERROGATE_DEBUG_LABEL, wxT("STR_SETTINGS_CLIP_INTERROGATE_DEBUG_LABEL"), wxT("Show CLIP scores below threshold in suggestion dialog") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_LABEL, wxT("STR_SETTINGS_AI_MODEL_STATUS_LABEL"), wxT("Model status and vocabulary:") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_LOADING, wxT("STR_SETTINGS_AI_MODEL_STATUS_LOADING"), wxT("Loading model status...") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_REFRESH_BTN, wxT("STR_SETTINGS_AI_MODEL_STATUS_REFRESH_BTN"), wxT("Refresh") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_SECTION_DD, wxT("STR_SETTINGS_AI_STATUS_SECTION_DD"), wxT("=== DeepDanbooru ===") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_SECTION_CLIP, wxT("STR_SETTINGS_AI_STATUS_SECTION_CLIP"), wxT("=== CLIP sidecar ===") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_SECTION_DIAG, wxT("STR_SETTINGS_AI_STATUS_SECTION_DIAG"), wxT("=== Diagnostics ===") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_FOUND, wxT("STR_SETTINGS_AI_STATUS_FOUND"), wxT(" (found)") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_MISSING, wxT("STR_SETTINGS_AI_STATUS_MISSING"), wxT(" (missing)") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_MODEL_FMT, wxT("STR_SETTINGS_AI_STATUS_MODEL_FMT"), wxT("Model: %s%s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_TAGS_TXT_FMT, wxT("STR_SETTINGS_AI_STATUS_TAGS_TXT_FMT"), wxT("tags.txt: %d tag(s)\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_BASELINE_LABEL, wxT("STR_SETTINGS_AI_STATUS_BASELINE_LABEL"), wxT("Baseline snapshot (tags.txt.model_backup): ") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_BASE_TAGS_FMT, wxT("STR_SETTINGS_AI_STATUS_BASE_TAGS_FMT"), wxT("%d base tag(s)\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_BASELINE_MISSING, wxT("STR_SETTINGS_AI_STATUS_BASELINE_MISSING"), wxT("missing\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_EXPANDED_COUNT_FMT, wxT("STR_SETTINGS_AI_STATUS_EXPANDED_COUNT_FMT"), wxT("Expanded/custom tags (in tags.txt, not in baseline): %d\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_EXPANDED_VOCAB, wxT("STR_SETTINGS_AI_STATUS_EXPANDED_VOCAB"), wxT("Expanded vocabulary:\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_LAST_TRAIN_FMT, wxT("STR_SETTINGS_AI_STATUS_LAST_TRAIN_FMT"), wxT("Last training mode: %s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_CATALOG_ONLY_FMT, wxT("STR_SETTINGS_AI_STATUS_CATALOG_ONLY_FMT"), wxT("Catalog-only tags (Taggin DB, not yet in tags.txt): %zu\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_BACKEND_FMT, wxT("STR_SETTINGS_AI_STATUS_BACKEND_FMT"), wxT("Backend: %s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_CLIP_MODEL_FMT, wxT("STR_SETTINGS_AI_STATUS_CLIP_MODEL_FMT"), wxT("Model: %s / %s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_FILTER_PROFILE_FMT, wxT("STR_SETTINGS_AI_STATUS_FILTER_PROFILE_FMT"), wxT("Filter profile: %s") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_PROFILE_DESC_FMT, wxT("STR_SETTINGS_AI_STATUS_PROFILE_DESC_FMT"), wxT(" — %s") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_FILTER_PARAMS_FMT, wxT("STR_SETTINGS_AI_STATUS_FILTER_PARAMS_FMT"), wxT("  prototype_floor=%g  relative_margin=%g  ambiguity_spread=%g\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_SCRIPT_FMT, wxT("STR_SETTINGS_AI_STATUS_SCRIPT_FMT"), wxT("Script: %s%s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_LORA_PATH_FMT, wxT("STR_SETTINGS_AI_STATUS_LORA_PATH_FMT"), wxT("LoRA adapter: %s%s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_LORA_LOADED, wxT("STR_SETTINGS_AI_STATUS_LORA_LOADED"), wxT(" (loaded on next CLIP run)") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_LORA_FILE_MISSING, wxT("STR_SETTINGS_AI_STATUS_LORA_FILE_MISSING"), wxT(" (path set, file missing)") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_LORA_NONE, wxT("STR_SETTINGS_AI_STATUS_LORA_NONE"), wxT("LoRA adapter: none (zero-shot OpenCLIP only)\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_CLIP_CANDIDATES_FMT, wxT("STR_SETTINGS_AI_STATUS_CLIP_CANDIDATES_FMT"), wxT("CLIP candidate tags (scored at interrogation): %d\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_MANUAL_PAIRS_FMT, wxT("STR_SETTINGS_AI_STATUS_MANUAL_PAIRS_FMT"), wxT("Manual-tag exemplar pairs (prototype matching): %d\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_EXEMPLARS_BY_TAG, wxT("STR_SETTINGS_AI_STATUS_EXEMPLARS_BY_TAG"), wxT("Exemplars by tag:\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_CLIP_VOCAB, wxT("STR_SETTINGS_AI_STATUS_CLIP_VOCAB"), wxT("CLIP vocabulary:\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_MORE_FMT, wxT("STR_SETTINGS_AI_STATUS_MORE_FMT"), wxT("  ... (%d more)\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_IMAGES_FMT, wxT("STR_SETTINGS_AI_STATUS_IMAGES_FMT"), wxT("%s (%d image(s))") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_ITEM_FMT, wxT("STR_SETTINGS_AI_STATUS_DIAG_ITEM_FMT"), wxT("- %s\n") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_MODEL_MISSING, wxT("STR_SETTINGS_AI_STATUS_DIAG_MODEL_MISSING"), wxT("DeepDanbooru model file not found — Danbooru interrogation will fail.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_NO_BACKUP, wxT("STR_SETTINGS_AI_STATUS_DIAG_NO_BACKUP"), wxT("No tags.txt.model_backup snapshot — expanded/custom tags cannot be detected until the first custom tag is synced for training.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_CLIP_EMPTY, wxT("STR_SETTINGS_AI_STATUS_DIAG_CLIP_EMPTY"), wxT("CLIP candidate tag list is empty — CLIP interrogation will return no suggestions.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_ADD_CUSTOM, wxT("STR_SETTINGS_AI_STATUS_DIAG_ADD_CUSTOM"), wxT("Add custom tags to your catalog or train DeepDanbooru with new tags to populate CLIP candidates.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_INTERROGATE_PY, wxT("STR_SETTINGS_AI_STATUS_DIAG_INTERROGATE_PY"), wxT("interrogate.py not found — rebuild the app or set the CLIP scripts folder.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_MANUAL_ACTIVE, wxT("STR_SETTINGS_AI_STATUS_DIAG_MANUAL_ACTIVE"), wxT("Manual-tag CLIP prototypes are active — interrogation compares against your tagged exemplar images.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_NO_EXEMPLARS, wxT("STR_SETTINGS_AI_STATUS_DIAG_NO_EXEMPLARS"), wxT("No manual exemplars yet — tag files with custom tags to teach CLIP from your examples.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_DD_ONLY, wxT("STR_SETTINGS_AI_STATUS_DIAG_DD_ONLY"), wxT("Interrogation backend is Danbooru only — CLIP is disabled.") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_TRAIN_HEAD_ONLY, wxT("STR_SETTINGS_AI_STATUS_TRAIN_HEAD_ONLY"), wxT("head-only (classifier layer, last completed train)") },
	{ STRING_ID::STR_SETTINGS_AI_STATUS_TRAIN_FULL_OR_UNKNOWN, wxT("STR_SETTINGS_AI_STATUS_TRAIN_FULL_OR_UNKNOWN"), wxT("full model fine-tune or unknown (last completed train was not head-only)") },
	{ STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_BTN, wxT("STR_SETTINGS_CLIP_TRAIN_LORA_BTN"), wxT("Train CLIP LoRA from feedback...") },
	{ STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_BUSY, wxT("STR_SETTINGS_CLIP_TRAIN_LORA_BUSY"), wxT("Training CLIP LoRA from feedback export...") },
	{ STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_OK, wxT("STR_SETTINGS_CLIP_TRAIN_LORA_OK"), wxT("CLIP LoRA training finished.") },
	{ STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_FAIL, wxT("STR_SETTINGS_CLIP_TRAIN_LORA_FAIL"), wxT("CLIP LoRA training failed.") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_RESET_BTN, wxT("STR_SETTINGS_AI_MODEL_RESET_BTN"), wxT("Reset model...") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_RESET_CONFIRM_FMT, wxT("STR_SETTINGS_AI_MODEL_RESET_CONFIRM_FMT"), wxT("Reset the DeepDanbooru model for project \"%s\"?\n\nThis will:\n- Remove the current model, checkpoints, and tags files\n- Clear all training images and blank the training database\n- Copy the baseline model and tags from \"%s\"\n- Clear the pending training queue\n\nThis cannot be undone.") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_RESET_CONFIRM_TITLE, wxT("STR_SETTINGS_AI_MODEL_RESET_CONFIRM_TITLE"), wxT("Reset AI model") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_RESET_OK, wxT("STR_SETTINGS_AI_MODEL_RESET_OK"), wxT("AI model reset to baseline.") },
	{ STRING_ID::STR_SETTINGS_AI_MODEL_RESET_FAIL_FMT, wxT("STR_SETTINGS_AI_MODEL_RESET_FAIL_FMT"), wxT("AI model reset failed: %s") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_DB_PATH, wxT("STR_SETTINGS_AI_RESET_ERR_DB_PATH"), wxT("Training database path is not configured.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_DB_CREATE_FMT, wxT("STR_SETTINGS_AI_RESET_ERR_DB_CREATE_FMT"), wxT("Failed to create training database at %s") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_DB_SCHEMA, wxT("STR_SETTINGS_AI_RESET_ERR_DB_SCHEMA"), wxT("Failed to initialize training database schema.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_ROOT_PROJECT, wxT("STR_SETTINGS_AI_RESET_ERR_ROOT_PROJECT"), wxT("DeepDanbooru root or project name is not configured.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_BASELINE_FOLDER_FMT, wxT("STR_SETTINGS_AI_RESET_ERR_BASELINE_FOLDER_FMT"), wxT("Baseline project folder not found: %s") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_BASELINE_MODEL_FMT, wxT("STR_SETTINGS_AI_RESET_ERR_BASELINE_MODEL_FMT"), wxT("Baseline model file not found: %s") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_BASELINE_TAGS_FMT, wxT("STR_SETTINGS_AI_RESET_ERR_BASELINE_TAGS_FMT"), wxT("Baseline tags.txt not found: %s") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_TEMP_DIR, wxT("STR_SETTINGS_AI_RESET_ERR_TEMP_DIR"), wxT("Failed to create temporary directory for baseline files.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_STAGE_MODEL_TAGS, wxT("STR_SETTINGS_AI_RESET_ERR_STAGE_MODEL_TAGS"), wxT("Failed to stage baseline model or tags for reset.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_STAGE_BACKUP, wxT("STR_SETTINGS_AI_RESET_ERR_STAGE_BACKUP"), wxT("Failed to stage baseline tags.txt.model_backup for reset.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_RESTORE_MODEL_TAGS, wxT("STR_SETTINGS_AI_RESET_ERR_RESTORE_MODEL_TAGS"), wxT("Failed to restore baseline model or tags.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_RESTORE_BACKUP, wxT("STR_SETTINGS_AI_RESET_ERR_RESTORE_BACKUP"), wxT("Failed to restore baseline tags.txt.model_backup.") },
	{ STRING_ID::STR_SETTINGS_AI_RESET_ERR_CLEAR_IMAGES_FMT, wxT("STR_SETTINGS_AI_RESET_ERR_CLEAR_IMAGES_FMT"), wxT("Failed to clear training images directory: %s") },
	{ STRING_ID::STR_CLIP_TRAIN_TITLE, wxT("STR_CLIP_TRAIN_TITLE"), wxT("Train CLIP LoRA") },
	{ STRING_ID::STR_CLIP_TRAIN_INTRO, wxT("STR_CLIP_TRAIN_INTRO"), wxT("Review the accepted feedback below. Training fine-tunes a CLIP LoRA adapter from your image-tag accept pairs.") },
	{ STRING_ID::STR_CLIP_TRAIN_PATHS_SECTION, wxT("STR_CLIP_TRAIN_PATHS_SECTION"), wxT("Environment") },
	{ STRING_ID::STR_CLIP_TRAIN_FEEDBACK_DB_LABEL, wxT("STR_CLIP_TRAIN_FEEDBACK_DB_LABEL"), wxT("Feedback database:") },
	{ STRING_ID::STR_CLIP_TRAIN_PYTHON_LABEL, wxT("STR_CLIP_TRAIN_PYTHON_LABEL"), wxT("Python executable:") },
	{ STRING_ID::STR_CLIP_TRAIN_SCRIPT_LABEL, wxT("STR_CLIP_TRAIN_SCRIPT_LABEL"), wxT("Training script:") },
	{ STRING_ID::STR_CLIP_TRAIN_OUTPUT_LABEL, wxT("STR_CLIP_TRAIN_OUTPUT_LABEL"), wxT("Output weights:") },
	{ STRING_ID::STR_CLIP_TRAIN_MODEL_LABEL, wxT("STR_CLIP_TRAIN_MODEL_LABEL"), wxT("CLIP model:") },
	{ STRING_ID::STR_CLIP_TRAIN_DATA_SECTION, wxT("STR_CLIP_TRAIN_DATA_SECTION"), wxT("Training data") },
	{ STRING_ID::STR_CLIP_TRAIN_SUMMARY_FMT, wxT("STR_CLIP_TRAIN_SUMMARY_FMT"), wxT("%d accepted image-tag pair(s) from %d image(s) across %d tag(s).") },
	{ STRING_ID::STR_CLIP_TRAIN_BLOCKED_FMT, wxT("STR_CLIP_TRAIN_BLOCKED_FMT"), wxT("Found %d accepted pair(s); at least %d with existing image files are required.") },
	{ STRING_ID::STR_CLIP_TRAIN_SCRIPT_MISSING, wxT("STR_CLIP_TRAIN_SCRIPT_MISSING"), wxT("train_lora.py was not found in the CLIP scripts folder.") },
	{ STRING_ID::STR_CLIP_TRAIN_SKIPPED_FMT, wxT("STR_CLIP_TRAIN_SKIPPED_FMT"), wxT("Excluded from training: %d rejected row(s), %d row(s) with missing image files.") },
	{ STRING_ID::STR_CLIP_TRAIN_PAIRS_LABEL, wxT("STR_CLIP_TRAIN_PAIRS_LABEL"), wxT("Training pairs:") },
	{ STRING_ID::STR_CLIP_TRAIN_TAGS_LABEL, wxT("STR_CLIP_TRAIN_TAGS_LABEL"), wxT("Tags:") },
	{ STRING_ID::STR_CLIP_TRAIN_NO_PAIRS, wxT("STR_CLIP_TRAIN_NO_PAIRS"), wxT("(no accepted pairs)") },
	{ STRING_ID::STR_CLIP_TRAIN_NO_TAGS, wxT("STR_CLIP_TRAIN_NO_TAGS"), wxT("(no tags)") },
	{ STRING_ID::STR_CLIP_TRAIN_PARAMS_SECTION, wxT("STR_CLIP_TRAIN_PARAMS_SECTION"), wxT("Training parameters") },
	{ STRING_ID::STR_CLIP_TRAIN_PARAMS_FMT, wxT("STR_CLIP_TRAIN_PARAMS_FMT"), wxT("Epochs: %d, learning rate: %.2g") },
	{ STRING_ID::STR_CLIP_TRAIN_STEPS_NOTE, wxT("STR_CLIP_TRAIN_STEPS_NOTE"), wxT("On start, feedback is exported to a temporary CSV and train_lora.py runs open_clip + peft LoRA training. The result is saved as clip_lora.pt in your project folder. This may take a while and the app will be busy until it finishes.") },
	{ STRING_ID::STR_CLIP_TRAIN_START_BTN, wxT("STR_CLIP_TRAIN_START_BTN"), wxT("Start training") },
	{ STRING_ID::STR_TAG_SUGGESTION_TITLE, wxT("STR_TAG_SUGGESTION_TITLE"), wxT("Suggested tags") },
	{ STRING_ID::STR_TAG_SUGGESTION_PROMPT, wxT("STR_TAG_SUGGESTION_PROMPT"), wxT("Select tags to add to this file:") },
	{ STRING_ID::STR_TAG_SUGGESTION_SELECT_ALL, wxT("STR_TAG_SUGGESTION_SELECT_ALL"), wxT("Select all") },
	{ STRING_ID::STR_TAG_SUGGESTION_SELECT_NONE, wxT("STR_TAG_SUGGESTION_SELECT_NONE"), wxT("Select none") },
	{ STRING_ID::STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER, wxT("STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER"), wxT("CLIP scored but not suggested (debug, not selectable):") },
	{ STRING_ID::STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER_FMT, wxT("STR_TAG_SUGGESTION_CLIP_DEBUG_HEADER_FMT"), wxT("CLIP scored but not suggested (pass ≥ %.2f; debug, not selectable):") },
	{ STRING_ID::STR_TAG_SUGGESTION_NEW_SECTION, wxT("STR_TAG_SUGGESTION_NEW_SECTION"), wxT("New suggestions (select to add):") },
	{ STRING_ID::STR_TAG_SUGGESTION_ON_FILE_SECTION, wxT("STR_TAG_SUGGESTION_ON_FILE_SECTION"), wxT("Already on file (confirmed on OK):") },
	{ STRING_ID::STR_TAG_SUGGESTION_NO_NEW, wxT("STR_TAG_SUGGESTION_NO_NEW"), wxT("(No new tags — model agrees with existing tags)") },
	{ STRING_ID::STR_TAG_SUGGESTION_NO_ON_FILE, wxT("STR_TAG_SUGGESTION_NO_ON_FILE"), wxT("(None)") },
	{ STRING_ID::STR_TAG_INTERROGATE_BUSY, wxT("STR_TAG_INTERROGATE_BUSY"), wxT("Analyzing image...") },
	{ STRING_ID::STR_TAG_INTERROGATE_NONE, wxT("STR_TAG_INTERROGATE_NONE"), wxT("No tag suggestions met the current threshold.") },
	{ STRING_ID::STR_LANG_ENGLISH, wxT("STR_LANG_ENGLISH"), wxT("English") },
	{ STRING_ID::STR_LANG_KOREAN, wxT("STR_LANG_KOREAN"), wxT("\ud55c\uad6d\uc5b4") },
	{ STRING_ID::STR_FILES_PANEL_TITLE, wxT("STR_FILES_PANEL_TITLE"), wxT("Files") },
	{ STRING_ID::STR_FILES_PANEL_PREV, wxT("STR_FILES_PANEL_PREV"), wxT("Prev") },
	{ STRING_ID::STR_FILES_PANEL_NEXT, wxT("STR_FILES_PANEL_NEXT"), wxT("Next") },
	{ STRING_ID::STR_FILES_PANEL_PAGE_PLACEHOLDER, wxT("STR_FILES_PANEL_PAGE_PLACEHOLDER"), wxT("-") },
	{ STRING_ID::STR_FILTER_ICON_TOOLTIP, wxT("STR_FILTER_ICON_TOOLTIP"), wxT("Filter") },
	{ STRING_ID::STR_THUMB_SIZE_SMALL_TOOLTIP, wxT("STR_THUMB_SIZE_SMALL_TOOLTIP"), wxT("Small thumbnails") },
	{ STRING_ID::STR_THUMB_SIZE_MEDIUM_TOOLTIP, wxT("STR_THUMB_SIZE_MEDIUM_TOOLTIP"), wxT("Medium thumbnails") },
	{ STRING_ID::STR_THUMB_SIZE_LARGE_TOOLTIP, wxT("STR_THUMB_SIZE_LARGE_TOOLTIP"), wxT("Large thumbnails") },
	{ STRING_ID::STR_MEDIA_KIND_OTHER, wxT("STR_MEDIA_KIND_OTHER"), wxT("Other") },
	{ STRING_ID::STR_MEDIA_KIND_FILTER_TOOLTIP, wxT("STR_MEDIA_KIND_FILTER_TOOLTIP"), wxT("Show only selected file types (none selected shows all)") },
	{ STRING_ID::STR_FILE_TAGS_PANEL_TITLE, wxT("STR_FILE_TAGS_PANEL_TITLE"), wxT("Tags") },
	{ STRING_ID::STR_FILE_ATTRS_PANEL_TITLE, wxT("STR_FILE_ATTRS_PANEL_TITLE"), wxT("Attributes") },
	{ STRING_ID::STR_FILE_ENTITIES_PANEL_TITLE, wxT("STR_FILE_ENTITIES_PANEL_TITLE"), wxT("Entities") },
	{ STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT, wxT("STR_FILE_INFO_ENTER_TAG_PROMPT"), wxT("Enter tag") },
	{ STRING_ID::STR_ATTR_ADD_TOOLTIP, wxT("STR_ATTR_ADD_TOOLTIP"), wxT("Create a new attribute") },
	{ STRING_ID::STR_ENTITY_ADD_TOOLTIP, wxT("STR_ENTITY_ADD_TOOLTIP"), wxT("Create a new entity") },
	{ STRING_ID::STR_ENTITY_DISPLAY_TAGS_FMT, wxT("STR_ENTITY_DISPLAY_TAGS_FMT"), wxT("%s - %zu tags") },
	{ STRING_ID::STR_ENTITY_ID_FMT, wxT("STR_ENTITY_ID_FMT"), wxT("%s #%lu") },
	{ STRING_ID::STR_TAG_ADD_TOOLTIP, wxT("STR_TAG_ADD_TOOLTIP"), wxT("Create a new tag") },
	{ STRING_ID::STR_TAG_REMOVE_FROM_FILE_TOOLTIP, wxT("STR_TAG_REMOVE_FROM_FILE_TOOLTIP"), wxT("Remove this tag from the file") },
	{ STRING_ID::STR_TAG_INTERROGATE_TOOLTIP, wxT("STR_TAG_INTERROGATE_TOOLTIP"), wxT("Suggest tags with AI model") },
	{ STRING_ID::STR_TAG_INTERROGATE_CHIP_LABEL, wxT("STR_TAG_INTERROGATE_CHIP_LABEL"), wxT("AI") },
	{ STRING_ID::STR_CONTEXT_INTERROGATE, wxT("STR_CONTEXT_INTERROGATE"), wxT("Interrogate image") },
	{ STRING_ID::STR_CONTEXT_OPEN_DEFAULT_APP, wxT("STR_CONTEXT_OPEN_DEFAULT_APP"), wxT("Open") },
	{ STRING_ID::STR_OPEN_MEDIA_BUTTON, wxT("STR_OPEN_MEDIA_BUTTON"), wxT("Open") },
	{ STRING_ID::STR_OPEN_MEDIA_FAILED, wxT("STR_OPEN_MEDIA_FAILED"), wxT("Could not open this file with the default app.") },
	{ STRING_ID::STR_MINI_PLAYER_EXPAND_TOOLTIP, wxT("STR_MINI_PLAYER_EXPAND_TOOLTIP"), wxT("Back to File Details") },
	{ STRING_ID::STR_MINI_PLAYER_CLOSE_TOOLTIP, wxT("STR_MINI_PLAYER_CLOSE_TOOLTIP"), wxT("Stop and close mini player") },
	{ STRING_ID::STR_MINI_PLAYER_TITLE_FALLBACK, wxT("STR_MINI_PLAYER_TITLE_FALLBACK"), wxT("Now playing") },
	{ STRING_ID::STR_AUDIO_DOCK_VOLUME_TOOLTIP, wxT("STR_AUDIO_DOCK_VOLUME_TOOLTIP"), wxT("Volume") },
	{ STRING_ID::STR_AUDIO_DOCK_SUBTITLE_FALLBACK, wxT("STR_AUDIO_DOCK_SUBTITLE_FALLBACK"), wxT("Audio") },
	{ STRING_ID::STR_INTERROGATE_UNSUPPORTED_MEDIA, wxT("STR_INTERROGATE_UNSUPPORTED_MEDIA"), wxT("No AI model supports this file type.") },
	{ STRING_ID::STR_ENTITY_CREATION_TITLE, wxT("STR_ENTITY_CREATION_TITLE"), wxT("Create Entity") },
	{ STRING_ID::STR_ENTITY_CREATION_NAME_LABEL, wxT("STR_ENTITY_CREATION_NAME_LABEL"), wxT("Name:") },
	{ STRING_ID::STR_ENTITY_CREATION_NAME_PLACEHOLDER, wxT("STR_ENTITY_CREATION_NAME_PLACEHOLDER"), wxT("Enter entity name...") },
	{ STRING_ID::STR_ENTITY_CREATION_TAGS_LABEL, wxT("STR_ENTITY_CREATION_TAGS_LABEL"), wxT("Tags:") },
	{ STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER, wxT("STR_ENTITY_CREATION_TAGS_PLACEHOLDER"), wxT("Enter Tags here") },
	{ STRING_ID::STR_ENTITY_CREATION_TAG_PLACEHOLDER, wxT("STR_ENTITY_CREATION_TAG_PLACEHOLDER"), wxT("Enter tag...") },
	{ STRING_ID::STR_ENTITY_CREATION_ATTRS_LABEL, wxT("STR_ENTITY_CREATION_ATTRS_LABEL"), wxT("Attributes:") },
	{ STRING_ID::STR_ENTITY_CREATION_ATTR_PLACEHOLDER, wxT("STR_ENTITY_CREATION_ATTR_PLACEHOLDER"), wxT("Search attribute...") },
	{ STRING_ID::STR_ENTITY_CREATION_CREATE_ATTR, wxT("STR_ENTITY_CREATION_CREATE_ATTR"), wxT("Create Attribute") },
	{ STRING_ID::STR_ENTITY_CREATION_EMPTY_NAME, wxT("STR_ENTITY_CREATION_EMPTY_NAME"), wxT("Enter an entity name before saving.") },
	{ STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED, wxT("STR_ENTITY_CREATION_SAVE_FAILED"), wxT("Failed to save the entity to the database.") },
	{ STRING_ID::STR_ENTITY_CREATION_SUBENTITIES_LABEL, wxT("STR_ENTITY_CREATION_SUBENTITIES_LABEL"), wxT("Sub-entities:") },
	{ STRING_ID::STR_ENTITY_CREATION_SUB_TITLE, wxT("STR_ENTITY_CREATION_SUB_TITLE"), wxT("Create Sub-entity") },
	{ STRING_ID::STR_TAG_CREATION_TITLE, wxT("STR_TAG_CREATION_TITLE"), wxT("Create Tag") },
	{ STRING_ID::STR_TAG_CREATION_ENTER_NEW_TAG, wxT("STR_TAG_CREATION_ENTER_NEW_TAG"), wxT("Enter new tag:") },
	{ STRING_ID::STR_TAG_CREATION_SUGGESTED_TAGS, wxT("STR_TAG_CREATION_SUGGESTED_TAGS"), wxT("Suggested Tags") },
	{ STRING_ID::STR_TAG_CREATION_INTERROGATE, wxT("STR_TAG_CREATION_INTERROGATE"), wxT("Interrogate") },
	{ STRING_ID::STR_TAG_CREATION_ADD_TAG, wxT("STR_TAG_CREATION_ADD_TAG"), wxT("Add Tag [->]") },
	{ STRING_ID::STR_TAG_CREATION_REMOVE_TAG, wxT("STR_TAG_CREATION_REMOVE_TAG"), wxT("Remove Tag [X]") },
	{ STRING_ID::STR_TAG_CREATION_EDIT_TAG, wxT("STR_TAG_CREATION_EDIT_TAG"), wxT("Edit Tag") },
	{ STRING_ID::STR_TAG_CREATION_ADD_ALL, wxT("STR_TAG_CREATION_ADD_ALL"), wxT("Add All") },
	{ STRING_ID::STR_TAG_CREATION_FILE_TAGS, wxT("STR_TAG_CREATION_FILE_TAGS"), wxT("File tags") },
	{ STRING_ID::STR_ATTR_CREATION_TITLE, wxT("STR_ATTR_CREATION_TITLE"), wxT("Create Attribute") },
	{ STRING_ID::STR_ATTR_CREATION_NAME_LABEL, wxT("STR_ATTR_CREATION_NAME_LABEL"), wxT("Name:") },
	{ STRING_ID::STR_ATTR_CREATION_NAME_PLACEHOLDER, wxT("STR_ATTR_CREATION_NAME_PLACEHOLDER"), wxT("Enter Attribute Name...") },
	{ STRING_ID::STR_ATTR_CREATION_VALUES_LABEL, wxT("STR_ATTR_CREATION_VALUES_LABEL"), wxT("Values:") },
	{ STRING_ID::STR_ATTR_CREATION_VALUE_PLACEHOLDER, wxT("STR_ATTR_CREATION_VALUE_PLACEHOLDER"), wxT("Enter value...") },
	{ STRING_ID::STR_ATTR_CREATION_ADD_VALUE_TOOLTIP, wxT("STR_ATTR_CREATION_ADD_VALUE_TOOLTIP"), wxT("Add another value") },
	{ STRING_ID::STR_DETAILS_MODIFY, wxT("STR_DETAILS_MODIFY"), wxT("Modify") },
	{ STRING_ID::STR_DETAILS_DELETE, wxT("STR_DETAILS_DELETE"), wxT("Delete") },
	{ STRING_ID::STR_TAG_DETAILS_LABEL_PREFIX, wxT("STR_TAG_DETAILS_LABEL_PREFIX"), wxT("Tag: ") },
	{ STRING_ID::STR_DETAIL_SECTION_TAGS, wxT("STR_DETAIL_SECTION_TAGS"), wxT("Tags") },
	{ STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES, wxT("STR_DETAIL_SECTION_ATTRIBUTES"), wxT("Attributes") },
	{ STRING_ID::STR_DETAIL_SECTION_ENTITIES, wxT("STR_DETAIL_SECTION_ENTITIES"), wxT("Entities") },
	{ STRING_ID::STR_DETAIL_SECTION_SUBENTITIES, wxT("STR_DETAIL_SECTION_SUBENTITIES"), wxT("Sub-entities") },
	{ STRING_ID::STR_DETAIL_SECTION_USED_BY, wxT("STR_DETAIL_SECTION_USED_BY"), wxT("Used by") },
	{ STRING_ID::STR_DETAIL_PATH_LABEL, wxT("STR_DETAIL_PATH_LABEL"), wxT("Path: ") },
	{ STRING_ID::STR_DETAIL_ID_LABEL, wxT("STR_DETAIL_ID_LABEL"), wxT("ID: ") },
	{ STRING_ID::STR_DETAIL_NO_TAGS, wxT("STR_DETAIL_NO_TAGS"), wxT("No tags") },
	{ STRING_ID::STR_DETAIL_NO_ATTRIBUTES, wxT("STR_DETAIL_NO_ATTRIBUTES"), wxT("No attributes") },
	{ STRING_ID::STR_DETAIL_NO_ENTITIES, wxT("STR_DETAIL_NO_ENTITIES"), wxT("No entities") },
	{ STRING_ID::STR_DETAIL_NOT_USED_YET, wxT("STR_DETAIL_NOT_USED_YET"), wxT("Not used yet") },
	{ STRING_ID::STR_DETAIL_SHOW_RAW, wxT("STR_DETAIL_SHOW_RAW"), wxT("Show raw JSON") },
	{ STRING_ID::STR_SEARCH_CLOSE, wxT("STR_SEARCH_CLOSE"), wxT("\u2715 Close Search") },
	{ STRING_ID::STR_SEARCH_DESCRIPTIVE, wxT("STR_SEARCH_DESCRIPTIVE"), wxT("Search files, tags, attributes...") },
	{ STRING_ID::STR_SEARCH_RESULT_FMT, wxT("STR_SEARCH_RESULT_FMT"), wxT("%s: %s") },
	{ STRING_ID::STR_SEARCH_RESULT_VIA_FMT, wxT("STR_SEARCH_RESULT_VIA_FMT"), wxT(" (%s: %s)") },
	{ STRING_ID::STR_SUGGEST_TAGS, wxT("STR_SUGGEST_TAGS"), wxT("Tags") },
	{ STRING_ID::STR_SUGGEST_ATTRIBUTES, wxT("STR_SUGGEST_ATTRIBUTES"), wxT("Attributes") },
	{ STRING_ID::STR_SUGGEST_ENTITIES, wxT("STR_SUGGEST_ENTITIES"), wxT("Entities") },
	{ STRING_ID::STR_SUGGEST_FILES, wxT("STR_SUGGEST_FILES"), wxT("Files") },
	{ STRING_ID::STR_LIBRARY_KIND_LABEL, wxT("STR_LIBRARY_KIND_LABEL"), wxT("Kind:") },
	{ STRING_ID::STR_LIBRARY_KIND_ALL, wxT("STR_LIBRARY_KIND_ALL"), wxT("All") },
	{ STRING_ID::STR_LIBRARY_KIND_TAGS, wxT("STR_LIBRARY_KIND_TAGS"), wxT("Tags") },
	{ STRING_ID::STR_LIBRARY_KIND_ATTRIBUTES, wxT("STR_LIBRARY_KIND_ATTRIBUTES"), wxT("Attributes") },
	{ STRING_ID::STR_LIBRARY_KIND_ENTITIES, wxT("STR_LIBRARY_KIND_ENTITIES"), wxT("Entities") },
	{ STRING_ID::STR_LIBRARY_KIND_FILES, wxT("STR_LIBRARY_KIND_FILES"), wxT("Files") },
	{ STRING_ID::STR_LIBRARY_SORT_LABEL, wxT("STR_LIBRARY_SORT_LABEL"), wxT("Sort:") },
	{ STRING_ID::STR_LIBRARY_SORT_NAME, wxT("STR_LIBRARY_SORT_NAME"), wxT("Name") },
	{ STRING_ID::STR_LIBRARY_SORT_DATE_ADDED, wxT("STR_LIBRARY_SORT_DATE_ADDED"), wxT("Date Added") },
	{ STRING_ID::STR_LIBRARY_SORT_ASC, wxT("STR_LIBRARY_SORT_ASC"), wxT("Asc \u25b2") },
	{ STRING_ID::STR_LIBRARY_SORT_DESC, wxT("STR_LIBRARY_SORT_DESC"), wxT("Desc \u25bc") },
	{ STRING_ID::STR_LIBRARY_FILTER_TOOLTIP, wxT("STR_LIBRARY_FILTER_TOOLTIP"), wxT("Filter the list") },
	{ STRING_ID::STR_LIBRARY_PREV, wxT("STR_LIBRARY_PREV"), wxT("\u25c0 Prev") },
	{ STRING_ID::STR_LIBRARY_NEXT, wxT("STR_LIBRARY_NEXT"), wxT("Next \u25b6") },
	{ STRING_ID::STR_LIBRARY_PAGE_DEFAULT, wxT("STR_LIBRARY_PAGE_DEFAULT"), wxT("Page 1 / 1") },
	{ STRING_ID::STR_LIBRARY_VIEW_DETAILS, wxT("STR_LIBRARY_VIEW_DETAILS"), wxT("View Details") },
	{ STRING_ID::STR_LIBRARY_EDIT, wxT("STR_LIBRARY_EDIT"), wxT("Edit...") },
	{ STRING_ID::STR_LIBRARY_DELETE, wxT("STR_LIBRARY_DELETE"), wxT("Delete...") },
	{ STRING_ID::STR_LIBRARY_SELECT_ITEM_FIRST, wxT("STR_LIBRARY_SELECT_ITEM_FIRST"), wxT("Select an item first.") },
	{ STRING_ID::STR_LIBRARY_PAGE_STATUS_FMT, wxT("STR_LIBRARY_PAGE_STATUS_FMT"), wxT("Page %u / %u  (%u items)") },
	{ STRING_ID::STR_LIBRARY_EDIT_NOT_IMPLEMENTED, wxT("STR_LIBRARY_EDIT_NOT_IMPLEMENTED"), wxT("Edit is not yet implemented - no changes were saved.") },
	{ STRING_ID::STR_LIBRARY_DELETE_CONFIRM_FMT, wxT("STR_LIBRARY_DELETE_CONFIRM_FMT"), wxT("Delete this %s?\n\n%s\n\nDeletion is not yet implemented - nothing will actually be removed.") },
	{ STRING_ID::STR_LIBRARY_DELETE_CONFIRM_TITLE, wxT("STR_LIBRARY_DELETE_CONFIRM_TITLE"), wxT("Confirm delete") },
	{ STRING_ID::STR_LIBRARY_DELETE_NOT_IMPLEMENTED, wxT("STR_LIBRARY_DELETE_NOT_IMPLEMENTED"), wxT("Delete is not yet implemented - nothing was removed.") },
	{ STRING_ID::STR_LIBRARY_DELETE_ALL, wxT("STR_LIBRARY_DELETE_ALL"), wxT("Delete All...") },
	{ STRING_ID::STR_LIBRARY_DELETE_ALL_CONFIRM, wxT("STR_LIBRARY_DELETE_ALL_CONFIRM"), wxT("Delete everything from the catalog?\n\nAll tags, attributes, entities, and files will be permanently removed from the database. This cannot be undone.") },
	{ STRING_ID::STR_LIBRARY_DELETE_ALL_CONFIRM_TITLE, wxT("STR_LIBRARY_DELETE_ALL_CONFIRM_TITLE"), wxT("Delete everything") },
	{ STRING_ID::STR_LIBRARY_DELETE_ALL_DONE, wxT("STR_LIBRARY_DELETE_ALL_DONE"), wxT("All catalog data has been deleted.") },
	{ STRING_ID::STR_LIBRARY_DELETE_ALL_FAILED, wxT("STR_LIBRARY_DELETE_ALL_FAILED"), wxT("Failed to delete all catalog data.") },
	{ STRING_ID::STR_LIBRARY_EDIT_TITLE_FMT, wxT("STR_LIBRARY_EDIT_TITLE_FMT"), wxT("Edit %s") },
	{ STRING_ID::STR_LIBRARY_EDIT_NAME, wxT("STR_LIBRARY_EDIT_NAME"), wxT("Name:") },
	{ STRING_ID::STR_LIBRARY_EDIT_DETAILS, wxT("STR_LIBRARY_EDIT_DETAILS"), wxT("Details:") },
	{ STRING_ID::STR_LIBRARY_EDIT_NOTE, wxT("STR_LIBRARY_EDIT_NOTE"), wxT("Note: saving is not yet implemented - changes will not be persisted.") },
	{ STRING_ID::STR_CATALOG_NO_FILE_SELECTED, wxT("STR_CATALOG_NO_FILE_SELECTED"), wxT("No file selected for deletion.") },
	{ STRING_ID::STR_CATALOG_REMOVE_FILE_CONFIRM_FMT, wxT("STR_CATALOG_REMOVE_FILE_CONFIRM_FMT"), wxT("Remove this file from the catalog?\n\n%s\n\nThe file row and all tag, attribute, and entity links for this file will be removed from the database. Existing tags, attributes, and entities are not deleted.") },
	{ STRING_ID::STR_CATALOG_REMOVE_FILES_CONFIRM_FMT, wxT("STR_CATALOG_REMOVE_FILES_CONFIRM_FMT"), wxT("Remove %u files from the catalog?\n\nThe file rows and all tag, attribute, and entity links for these files will be removed from the database. Existing tags, attributes, and entities are not deleted.") },
	{ STRING_ID::STR_CATALOG_REMOVE_FILE_TITLE, wxT("STR_CATALOG_REMOVE_FILE_TITLE"), wxT("Confirm remove file") },
	{ STRING_ID::STR_CATALOG_MULTI_SELECT_STATUS_FMT, wxT("STR_CATALOG_MULTI_SELECT_STATUS_FMT"), wxT("%u files selected") },
	{ STRING_ID::STR_TAG_ALREADY_ON_FILE, wxT("STR_TAG_ALREADY_ON_FILE"), wxT("That tag is already on this file.") },
	{ STRING_ID::STR_ATTR_ALREADY_ON_FILE, wxT("STR_ATTR_ALREADY_ON_FILE"), wxT("That attribute is already on this file.") },
	{ STRING_ID::STR_SELECT_TAG_TO_REMOVE, wxT("STR_SELECT_TAG_TO_REMOVE"), wxT("Select a tag in the list to remove it.") },
	{ STRING_ID::STR_SELECT_ATTR_TO_REMOVE, wxT("STR_SELECT_ATTR_TO_REMOVE"), wxT("Select an attribute in the list to remove it.") },
	{ STRING_ID::STR_SELECT_ENTITY_TO_REMOVE, wxT("STR_SELECT_ENTITY_TO_REMOVE"), wxT("Select an entity in the list to remove it.") },
	{ STRING_ID::STR_TAG_CREATE_FAILED_FMT, wxT("STR_TAG_CREATE_FAILED_FMT"), wxT("Failed to create tag for value: %s") },
	{ STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD, wxT("STR_TAG_NO_SELECTED_FILE_ADD"), wxT("There is no selected file - cannot add a tag to a non-existent file.") },
	{ STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE, wxT("STR_TAG_NO_SELECTED_FILE_INTERROGATE"), wxT("There is no selected file - cannot interrogate a non-existent file.") },
	{ STRING_ID::STR_TAG_NO_MULTI_FILE_INTERROGATE, wxT("STR_TAG_NO_MULTI_FILE_INTERROGATE"), wxT("Select exactly one file to interrogate.") },
	{ STRING_ID::STR_TAG_NO_SELECTED_FILE_REMOVE, wxT("STR_TAG_NO_SELECTED_FILE_REMOVE"), wxT("There is no selected file - cannot remove a tag.") },
	{ STRING_ID::STR_TAG_SELECTION_OUT_OF_RANGE, wxT("STR_TAG_SELECTION_OUT_OF_RANGE"), wxT("Tag selection is out of range.") },
	{ STRING_ID::STR_TAG_NULL_AT_INDEX, wxT("STR_TAG_NULL_AT_INDEX"), wxT("Tag is NULL at the selected index.") },
	{ STRING_ID::STR_TAG_REMOVE_DB_FAILED, wxT("STR_TAG_REMOVE_DB_FAILED"), wxT("The tag was removed from the file in memory, but removing it from the database failed.") },
};

std::map<STRING_ID, wxString> BuildBuiltinEnglish()
{
	std::map<STRING_ID, wxString> translations;
	for (const StringEntry& entry : kStringTable)
	{
		translations[entry.id] = entry.english;
	}
	return translations;
}

std::map<wxString, STRING_ID> BuildKeyLookup()
{
	std::map<wxString, STRING_ID> lookup;
	for (const StringEntry& entry : kStringTable)
	{
		lookup[entry.key] = entry.id;
	}
	return lookup;
}

wxString UnescapeTranslationValue(const wxString& sRaw)
{
	wxString out;
	out.reserve(sRaw.length());
	for (size_t i = 0; i < sRaw.length(); ++i)
	{
		if (sRaw[i] == wxT('\\') && i + 1 < sRaw.length())
		{
			const wxChar next = sRaw[i + 1];
			if (next == wxT('n'))
			{
				out += wxT('\n');
				++i;
			}
			else if (next == wxT('t'))
			{
				out += wxT('\t');
				++i;
			}
			else if (next == wxT('\\'))
			{
				out += wxT('\\');
				++i;
			}
			else
			{
				out += sRaw[i];
			}
		}
		else
		{
			out += sRaw[i];
		}
	}
	return out;
}

void OverlayTranslationFile(std::map<STRING_ID, wxString>& translations, const wxString& sFilePath)
{
	if (!wxFileExists(sFilePath))
	{
		LOGWARN("Localization: translation file not found: %s", sFilePath.ToStdString().c_str());
		return;
	}

	wxXmlDocument doc;
	if (!doc.Load(sFilePath))
	{
		LOGWARN("Localization: failed to parse translation file: %s", sFilePath.ToStdString().c_str());
		return;
	}

	wxXmlNode* pRoot = doc.GetRoot();
	if ((NULL == pRoot) || (pRoot->GetName() != wxT("translations")))
	{
		LOGWARN("Localization: invalid root in translation file: %s", sFilePath.ToStdString().c_str());
		return;
	}

	static const std::map<wxString, STRING_ID> keyLookup = BuildKeyLookup();

	for (wxXmlNode* pChild = pRoot->GetChildren(); NULL != pChild; pChild = pChild->GetNext())
	{
		if (pChild->GetName() != wxT("string"))
		{
			continue;
		}

		const wxString sKey = pChild->GetAttribute(wxT("key"));
		const std::map<wxString, STRING_ID>::const_iterator keyIt = keyLookup.find(sKey);
		if (keyIt == keyLookup.end())
		{
			LOGWARN(
				"Localization: unknown string key in %s: %s",
				sFilePath.ToStdString().c_str(),
				sKey.ToStdString().c_str());
			continue;
		}

		translations[keyIt->second] = UnescapeTranslationValue(pChild->GetNodeContent());
	}
}

wxString LanguageToFileName(Language lang)
{
	switch (lang)
	{
	case Language::English:
		return wxT("lang/English.xml");
	case Language::Korean:
		return wxT("lang/Korean.xml");
	}
	return wxT("lang/English.xml");
}

} /* anonymous namespace */

Localization& Localization::instance()
{
	static Localization s;
	return s;
}

Localization::Localization()
	: m_kCurrentLanguage(Language::English),
	  m_nNextListenerId(1)
{
}

void Localization::Init()
{
	LOGDBG("Entry");
	EnsureTranslationsLoaded(Language::English);
	Load();
}

void Localization::Load()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		LOCALIZATION_CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);

	config.SetPath(LOCALIZATION_CONFIG_GROUP);
	wxString sLanguage;
	if (config.Read(LOCALIZATION_CONFIG_KEY, &sLanguage, wxT("english")))
	{
		m_kCurrentLanguage = LanguageFromConfigString(sLanguage);
	}
	else
	{
		m_kCurrentLanguage = Language::English;
	}

	EnsureTranslationsLoaded(m_kCurrentLanguage);
}

void Localization::Save()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		LOCALIZATION_CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);

	config.SetPath(LOCALIZATION_CONFIG_GROUP);
	config.Write(LOCALIZATION_CONFIG_KEY, LanguageToConfigString(m_kCurrentLanguage));
	config.Flush();
}

Language Localization::CurrentLanguage() const
{
	return m_kCurrentLanguage;
}

void Localization::SetLanguage(Language lang)
{
	EnsureTranslationsLoaded(lang);
	if (m_kCurrentLanguage == lang)
	{
		return;
	}
	m_kCurrentLanguage = lang;
	NotifyLanguageChanged();
}

LanguageListenerId Localization::AddLanguageChangedListener(LanguageChangedListener fn)
{
	const LanguageListenerId id = m_nNextListenerId++;
	m_Listeners[id] = std::move(fn);
	return id;
}

void Localization::RemoveLanguageChangedListener(LanguageListenerId id)
{
	m_Listeners.erase(id);
}

void Localization::NotifyLanguageChanged()
{
	/* Copy listeners so a callback that registers/unregisters cannot
	   invalidate the iterator mid-flight. */
	const std::map<LanguageListenerId, LanguageChangedListener> listeners = m_Listeners;
	for (std::map<LanguageListenerId, LanguageChangedListener>::const_iterator it =
		     listeners.begin();
	     it != listeners.end();
	     ++it)
	{
		if (it->second)
		{
			it->second();
		}
	}
}

std::vector<Language> Localization::AvailableLanguages() const
{
	return std::vector<Language>{ Language::English, Language::Korean };
}

wxString Localization::LanguageDisplayName(Language lang) const
{
	switch (lang)
	{
	case Language::English:
		return GetString(STRING_ID::STR_LANG_ENGLISH);
	case Language::Korean:
		return GetString(STRING_ID::STR_LANG_KOREAN);
	}
	return wxEmptyString;
}

Language Localization::LanguageFromConfigString(const wxString& sValue)
{
	if (sValue.CmpNoCase(wxT("english")) == 0)
	{
		return Language::English;
	}
	if (sValue.CmpNoCase(wxT("korean")) == 0)
	{
		return Language::Korean;
	}
	return Language::English;
}

wxString Localization::LanguageToConfigString(Language lang)
{
	switch (lang)
	{
	case Language::English:
		return wxT("english");
	case Language::Korean:
		return wxT("korean");
	}
	return wxT("english");
}

void Localization::EnsureTranslationsLoaded(Language lang)
{
	if (m_Translations.find(lang) != m_Translations.end())
	{
		return;
	}

	m_Translations[lang] = LoadTranslationFile(LanguageToFileName(lang));
	LOGDBG("Loaded translations for language %s", LanguageToConfigString(lang).ToStdString().c_str());
}

std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)
{
	std::map<STRING_ID, wxString> translations = BuildBuiltinEnglish();
	OverlayTranslationFile(translations, sFilePath);
	return translations;
}

wxString Localization::GetString(STRING_ID kStringId) const
{
	const std::map<Language, std::map<STRING_ID, wxString>>::const_iterator langIt =
		m_Translations.find(m_kCurrentLanguage);
	if (langIt == m_Translations.end())
	{
		return wxString::Format(wxT("<str %d>"), static_cast<int>(kStringId));
	}

	const std::map<STRING_ID, wxString>::const_iterator strIt =
		langIt->second.find(kStringId);
	if (strIt == langIt->second.end())
	{
		return wxString::Format(wxT("<str %d>"), static_cast<int>(kStringId));
	}

	return strIt->second;
}

wxString Localization::GetDefaultString(STRING_ID kStringId) const
{
	wxString sResult = wxString::Format(wxT("<str %d>"), static_cast<int>(kStringId));

	for (const StringEntry& entry : kStringTable)
	{
		if (entry.id == kStringId)
		{
			sResult = entry.english;
			break;
		}
	}

	return sResult;
}

wxString Localization::GetStringByKey(const wxString& sKey) const
{
	static const std::map<wxString, STRING_ID> keyLookup = BuildKeyLookup();

	wxString sResult = sKey;
	const std::map<wxString, STRING_ID>::const_iterator keyIt = keyLookup.find(sKey);
	if (keyIt != keyLookup.end())
	{
		sResult = GetString(keyIt->second);
	}
	return sResult;
}
