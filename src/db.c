#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sqlite3.h>

#include "config.h"
#include "db.h"

int db_perform_backup(char *err, size_t err_size) {
    FILE *src = fopen(DATABASE_PATH, "rb");
    if (src == NULL) {
        snprintf(err, err_size, "failed to open source file (%s)", strerror(errno));
        return -1;
    }

    FILE *dest = fopen(DATABASE_BACKUP_PATH, "wb");
    if (dest == NULL) {
        snprintf(err, err_size, "failed to open destination (%s)", strerror(errno));
        fclose(src);
        return -1;
    }

    char buffer[4096];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, 4096, src)) > 0) {
        if (fwrite(buffer, 1, bytes_read, dest) != bytes_read) {
            snprintf(err, err_size, "failed to write to destination (%s)", strerror(errno));
            fclose(src);
            fclose(dest);
            return -1;
        }
    }

    if (ferror(src)) {
        snprintf(err, err_size, "error while reading source file (%s)", strerror(errno));
        fclose(src);
        fclose(dest);
        return -1;
    }

    fclose(src);

    if (fclose(dest) != 0) {
        snprintf(err, err_size, "error while closing destination file (%s)", strerror(errno));
        return -1;
    }

    return 0;
}

int db_set_title_visibility(char *title_id, int visible, char *err, size_t err_size) {
    if (title_id == NULL || err == NULL || err_size == 0) {
        return -1;
    }

    if (visible != 0 && visible != 1) {
        snprintf(err, err_size, "title visibility must be 0 or 1, got %d", visible);
        return -1;
    }

    sqlite3 *db = NULL;
    sqlite3_stmt *table_stmt = NULL;
    sqlite3_stmt *update_stmt = NULL;
    int res;

    err[0] = '\0';

    res = sqlite3_open_v2(
        DATABASE_PATH, &db,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX,
        NULL
    );

    if (res != SQLITE_OK) {
        if (db) {
            snprintf(err, err_size, "failed to open app.db (%s)", sqlite3_errmsg(db));
            sqlite3_close_v2(db);
            return -1;
        }

        snprintf(err, err_size, "failed to open app.db (err %d)", res);
        return -1;
    }

    sqlite3_busy_timeout(db, 5000);
    res = sqlite3_exec(db, "BEGIN IMMEDIATE", NULL, NULL, NULL);

    if (res != SQLITE_OK) {
        snprintf(err, err_size, "failed to begin transaction (%s)", sqlite3_errmsg(db));
        sqlite3_close_v2(db);
        return -1;
    }

    res = sqlite3_prepare_v2(db,
        "SELECT name FROM sqlite_master "
        "WHERE type = 'table' AND name GLOB 'tbl_iconinfo_*' "
        "ORDER BY name",
        -1, &table_stmt, NULL
    );

    if (res != SQLITE_OK) {
        snprintf(err, err_size, "failed to prepare initial select query (%s)", sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
        sqlite3_close_v2(db);
        return -1;
    }

    while ((res = sqlite3_step(table_stmt)) == SQLITE_ROW) {
        const unsigned char *table_name = sqlite3_column_text(table_stmt, 0);
        char *query = NULL;

        if (!table_name) {
            continue;
        }

        query = sqlite3_mprintf(
            "UPDATE \"%w\" SET \"visible\" = %d WHERE \"titleId\" = '%s' AND \"visible\" != %d",
            table_name, visible, title_id, visible
        );
        
        if (!query) {
            snprintf(err, err_size, "failed to allocate update query for %s on %s", title_id, table_name);
            sqlite3_finalize(table_stmt);
            sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            sqlite3_close_v2(db);
            return -1;
        }

        res = sqlite3_prepare_v2(db, query, -1, &update_stmt, NULL);
        sqlite3_free(query);

        if (res != SQLITE_OK) {
            snprintf(err, err_size, "failed to prepare visibility update query for %s on %s (%s)", title_id, table_name, sqlite3_errmsg(db));
            sqlite3_finalize(table_stmt);
            sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            sqlite3_close_v2(db);
            return -1;
        }

        res = sqlite3_step(update_stmt);
        sqlite3_finalize(update_stmt);
        update_stmt = NULL;

        if (res != SQLITE_DONE) {
            snprintf(err, err_size, "failed to update visibility for %s on %s (%s)", title_id, table_name, sqlite3_errmsg(db));
            sqlite3_finalize(table_stmt);
            sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            sqlite3_close_v2(db);
            return -1;
        }
    }

    if (res != SQLITE_DONE) {
        snprintf(err, err_size, "failed to iterate through icon info tables (%s)", sqlite3_errmsg(db));
        sqlite3_finalize(table_stmt);
        sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
        sqlite3_close_v2(db);
        return -1;
    }

    sqlite3_finalize(table_stmt);
    res = sqlite3_exec(db, "COMMIT", NULL, NULL, NULL);
    
    if (res != SQLITE_OK) {
        snprintf(err, err_size, "failed to commit changes: %s", sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
        sqlite3_close_v2(db);
        return -1;
    }

    int success = 0;

    if (sqlite3_changes(db) <= 0) {
        snprintf(err, err_size, "no entries were updated for %s", title_id);
        success = -1;
    }

    sqlite3_close_v2(db);
    return success;
}
