#ifndef BUFFER_SIZES_H
#define BUFFER_SIZES_H

/* Fixed-size stack buffers for formatted paths, subprocess I/O, and log lines. */

#define CLIP_SUBPROCESS_READ_BUF_SIZE  4096
#define CLIP_OUTPUT_LINE_BUF_SIZE      1024
#define CLIP_TRAIN_MODEL_PATH_BUF_SIZE 256
#define DD_SUBPROCESS_READ_BUF_SIZE    4096
#define WD_SUBPROCESS_READ_BUF_SIZE    4096
#define DD_TRAIN_NOTE_BUF_SIZE         256
#define DD_FEEDBACK_LINE_BUF_SIZE      512
#define DD_PREVIEW_LINE_BUF_SIZE       768
#define TAG_SUGGEST_LINE_BUF_SIZE      320

#endif
