#pragma once

#include <strings.h>

// int is_title_visible(char *title_id, int *visible, char *err, size_t err_size);

int db_perform_backup(char *err, size_t err_size);

int db_set_title_visibility(char *title_id, int visible, char *err, size_t err_size);