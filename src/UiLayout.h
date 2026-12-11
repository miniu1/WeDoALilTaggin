#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

/* Shared wxSizer margins, padding, and layout dimensions referenced by
   multiple translation units (dialogs, forms, detail views, panels). */

#define UI_LABEL_TIGHT_BOTTOM_PX            2
#define UI_FILE_PANEL_INNER_MARGIN_PX       3
#define UI_FORM_INPUT_BUTTON_GAP_PX         4
#define UI_LABEL_BOTTOM_MARGIN_PX           4
#define UI_PANEL_MARGIN_PX                  4
#define UI_FORM_COMPACT_MARGIN_PX            5
#define UI_DETAIL_VIEW_MARGIN_PX             5
#define UI_SECTION_SPACING_PX               6
#define UI_LIBRARY_ACTIONS_GAP_PX           6
#define UI_FORM_MARGIN_PX                   8
#define UI_LIST_COLUMN_GAP_PX               8
#define UI_IMAGE_ERROR_TEXT_INSET_PX        8
#define UI_DIALOG_MARGIN_PX                 10
#define UI_STATIC_BOX_INSET_PX              10
#define UI_DETAIL_VIEW_SCROLL_RATE_PX       10
#define UI_FORM_SECTION_GAP_PX              12
#define UI_IMAGE_PADDING_PX                 16
#define UI_FORM_ICON_SIZE_PX                16
#define UI_CHIP_CLOSE_SIZE_PX               18
#define UI_WRAP_CLIENT_INSET_PX             24
#define UI_TOOLBAR_ICON_SIZE_PX             24
#define UI_MIN_DIALOG_SIZE_PX               200
#define UI_TEXT_WRAP_MIN_WIDTH_PX           200
#define UI_SEARCH_SUGGESTION_LIST_HEIGHT_PX 80
#define UI_SEARCH_SUGGEST_MAX_RESULTS       8
#define UI_CHIP_CORNER_RADIUS_PX            9
#define UI_TOOLBAR_BTN_CORNER_RADIUS_PX     3

/* Inline add-chip (details + pill that expands into a text field). */
#define UI_INLINE_CHIP_PAD_H_PX             9
#define UI_INLINE_CHIP_PAD_V_PX             4
#define UI_INLINE_CHIP_MIN_CHARS            3
#define UI_INLINE_CHIP_GROW_EXTRA_CHARS     1

/* Frame sidebar chrome: fixed width from English nav labels; font is
   default GUI point size * NUM/DEN (1.5x). Horizontal pad is measured as
   this many 'M' characters on each side of the widest label. */
#define UI_SIDEBAR_NAV_FONT_SCALE_NUM       3
#define UI_SIDEBAR_NAV_FONT_SCALE_DEN       2
#define UI_SIDEBAR_LABEL_PAD_CHARS          2

/* Media placeholder tiles (no thumbnail image): glyph edge is this fraction
   of the tile's shorter side; caption sits below with the gap / inset. */
#define UI_PLACEHOLDER_GLYPH_RATIO          0.45
#define UI_PLACEHOLDER_CAPTION_GAP_PX       6
#define UI_PLACEHOLDER_INSET_PX             8
#define UI_THUMB_SELECTION_PEN_WIDTH_PX     3

/* Toggle chips (e.g. FilesPanel media-kind filter): text / icon padding. */
#define UI_TOGGLE_CHIP_PAD_X_PX             8
#define UI_TOGGLE_CHIP_PAD_Y_PX             3
#define UI_TOGGLE_CHIP_ICON_GAP_PX          4
#define UI_TOGGLE_CHIP_GAP_PX               4

/* File Details temporal timeline under video preview. */
#define UI_TEMPORAL_TIMELINE_HEIGHT_PX      56
#define UI_TEMPORAL_TIMELINE_LANE_H_PX       10
#define UI_TEMPORAL_TIMELINE_LANE_GAP_PX      2
#define UI_TEMPORAL_TIMELINE_PAD_PX           6
#define UI_TAG_SPAN_POPUP_WIDTH_PX         220
#define UI_TAG_SPAN_POPUP_MINI_H_PX         36
#define UI_TAG_SPAN_POPUP_PAD_PX             8
#define UI_TAG_SPAN_POPUP_GAP_PX             4

/* Floating background mini player (picture-in-picture overlay on main frame). */
#define UI_MINI_PLAYER_WIDTH_PX            320
#define UI_MINI_PLAYER_VIDEO_HEIGHT_PX     220
#define UI_MINI_PLAYER_AUDIO_HEIGHT_PX     180
#define UI_MINI_PLAYER_MARGIN_PX            16
#define UI_MINI_PLAYER_TITLE_BAR_H_PX       28

/* Docked audio now-playing bar (full-width under body, above status bar). */
#define UI_AUDIO_DOCK_HEIGHT_PX             72
#define UI_AUDIO_DOCK_ART_SIZE_PX           48
#define UI_AUDIO_DOCK_META_MIN_WIDTH_PX    160
#define UI_AUDIO_DOCK_MEDIA_CTRL_H_PX       36
#define UI_AUDIO_DOCK_VOLUME_RANGE_MAX     100

/* Catalog thumbnail corner badge for non-image media kinds. */
#define UI_THUMB_KIND_BADGE_SIZE_PX         18
#define UI_THUMB_KIND_BADGE_MARGIN_PX        4
#define UI_THUMB_KIND_BADGE_PAD_PX          3
#define UI_THUMB_KIND_BADGE_BG_ALPHA      180

/* Embedded media player seek scrubber. */
#define UI_MEDIA_SCRUBBER_HEIGHT_PX         28
#define UI_MEDIA_SCRUBBER_TIMER_MS         250
#define UI_MEDIA_SCRUBBER_RANGE_MAX       1000
#define UI_MEDIA_TIME_LABEL_MIN_WIDTH_PX    48

#endif
