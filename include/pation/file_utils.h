#ifndef PATION_FILE_UTILS_H
#define PATION_FILE_UTILS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool pt_copy_file_utf8(const char *source_path, const char *destination_path);

#ifdef __cplusplus
}
#endif

#endif
