/* What database.reex calls in database.c. Give it to gcc with -include.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later WITH eCos-exception-2.0
 */
#ifndef REEXDB_H
#define REEXDB_H

#include <stdint.h>

/* Databases and statements are known by a number of 0 or more; -1 is a failure,
 * and its reason is written to standard error. REeX calls only what returns an int. */
int reexdb_open(const uint8_t *path, int size);
int reexdb_close(int database);
int reexdb_prepare(int database, const uint8_t *sql, int size);
int reexdb_give_text(int statement, const uint8_t *name, int name_size, const uint8_t *value, int size);
int reexdb_give_number(int statement, const uint8_t *name, int name_size, int value);
int reexdb_step(int statement); /* 1: a row, 0: no more, -1: failed */
int reexdb_column(int statement, const uint8_t *name, int name_size);
int reexdb_size(int statement, int column);
int reexdb_text(int statement, int column, uint8_t *out, int size);
int reexdb_number(int statement, int column);
int reexdb_finish(int statement);
int reexdb_last_id(int database);

#endif
