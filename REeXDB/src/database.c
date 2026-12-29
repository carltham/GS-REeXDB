/* The part of REeXDB that speaks to SQLite.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later WITH eCos-exception-2.0
 */
#include "database.h"

#include <limits.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* REeX knows ints, not pointers: a pointer is known by its place in a list. */
typedef struct {
    void **items;
    int size;
} list;

static list databases, statements;

static int keep(list *l, void *item) {
    int i = 0;
    while (i < l->size && l->items[i]) i++;
    if (i == l->size) {
        void **more = realloc(l->items, (size_t)(l->size + 1) * sizeof *more);
        if (!more) return -1;
        l->items = more;
        l->size++;
    }
    l->items[i] = item;
    return i;
}

static void *at(const list *l, int i) { return i >= 0 && i < l->size ? l->items[i] : NULL; }

static int failed(const char *what) {
    fprintf(stderr, "Database: %s\n", what ? what : "failed");
    return -1;
}

static char *copy(const uint8_t *text, int size) {
    char *s = malloc((size_t)size + 1);
    if (s) {
        memcpy(s, text, (size_t)size);
        s[size] = 0;
    }
    return s;
}

int reexdb_open(const uint8_t *path, int size) {
    sqlite3 *db = NULL;
    char *name = copy(path, size);
    if (!name) return failed("out of memory");
    int result = sqlite3_open_v2(name, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    free(name);
    if (result == SQLITE_OK) {
        sqlite3_busy_timeout(db, 2000);
        result = sqlite3_exec(db, "pragma foreign_keys = on", NULL, NULL, NULL);
    }
    int i = result == SQLITE_OK ? keep(&databases, db) : -1;
    if (i < 0) {
        failed(db ? sqlite3_errmsg(db) : NULL);
        sqlite3_close(db);
    }
    return i;
}

int reexdb_close(int database) {
    sqlite3 *db = at(&databases, database);
    if (!db) return -1;
    sqlite3_close_v2(db);
    databases.items[database] = NULL;
    return 0;
}

int reexdb_prepare(int database, const uint8_t *sql, int size) {
    sqlite3 *db = at(&databases, database);
    sqlite3_stmt *st = NULL;
    if (!db) return failed("it is not open");
    if (sqlite3_prepare_v2(db, (const char *)sql, size, &st, NULL) != SQLITE_OK) return failed(sqlite3_errmsg(db));
    int i = st ? keep(&statements, st) : -1;
    if (i < 0) {
        sqlite3_finalize(st);
        return failed("an empty question, or out of memory");
    }
    return i;
}

/* The place of ":name" in the statement; 0 if it is not there. */
static int place(sqlite3_stmt *st, const uint8_t *name, int size) {
    for (int i = st ? sqlite3_bind_parameter_count(st) : 0; i > 0; i--) {
        const char *there = sqlite3_bind_parameter_name(st, i);
        if (there && strlen(there) == (size_t)size + 1 && !memcmp(there + 1, name, (size_t)size)) return i;
    }
    failed("a value was given that the question does not ask for");
    return 0;
}

int reexdb_give_text(int statement, const uint8_t *name, int name_size, const uint8_t *value, int size) {
    sqlite3_stmt *st = at(&statements, statement);
    int i = place(st, name, name_size);
    if (!i) return -1;
    return sqlite3_bind_text(st, i, size ? (const char *)value : "", size, SQLITE_TRANSIENT) == SQLITE_OK ? 0 : -1;
}

int reexdb_give_number(int statement, const uint8_t *name, int name_size, int value) {
    sqlite3_stmt *st = at(&statements, statement);
    int i = place(st, name, name_size);
    if (!i) return -1;
    return sqlite3_bind_int(st, i, value) == SQLITE_OK ? 0 : -1;
}

int reexdb_step(int statement) {
    sqlite3_stmt *st = at(&statements, statement);
    if (!st) return failed("the question is finished");
    int result = sqlite3_step(st);
    if (result == SQLITE_ROW) return 1;
    if (result == SQLITE_DONE) return 0;
    return failed(sqlite3_errmsg(sqlite3_db_handle(st)));
}

int reexdb_column(int statement, const uint8_t *name, int name_size) {
    sqlite3_stmt *st = at(&statements, statement);
    for (int i = st ? sqlite3_column_count(st) - 1 : -1; i >= 0; i--) {
        const char *there = sqlite3_column_name(st, i);
        if (there && strlen(there) == (size_t)name_size && !sqlite3_strnicmp(there, (const char *)name, name_size)) return i;
    }
    return failed("the answer has no such column");
}

int reexdb_size(int statement, int column) {
    sqlite3_stmt *st = at(&statements, statement);
    if (!st || column < 0) return 0;
    sqlite3_column_text(st, column); /* as text first, so that the size is the text's */
    return sqlite3_column_bytes(st, column);
}

int reexdb_text(int statement, int column, uint8_t *out, int size) {
    sqlite3_stmt *st = at(&statements, statement);
    const unsigned char *text = st && column >= 0 ? sqlite3_column_text(st, column) : NULL;
    if (!text || size > sqlite3_column_bytes(st, column)) return -1;
    memcpy(out, text, (size_t)size);
    return 0;
}

int reexdb_number(int statement, int column) {
    sqlite3_stmt *st = at(&statements, statement);
    return st && column >= 0 ? sqlite3_column_int(st, column) : 0;
}

int reexdb_finish(int statement) {
    sqlite3_stmt *st = at(&statements, statement);
    if (!st) return -1;
    sqlite3_finalize(st);
    statements.items[statement] = NULL;
    return 0;
}

int reexdb_last_id(int database) {
    sqlite3 *db = at(&databases, database);
    sqlite3_int64 id = db ? sqlite3_last_insert_rowid(db) : 0;
    return id > 0 && id <= INT_MAX ? (int)id : failed("the id is too large");
}
