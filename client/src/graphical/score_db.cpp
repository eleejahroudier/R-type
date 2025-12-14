#include "score_db.hpp"
#include <sqlite3.h>
#include <iostream>
#include <cstdlib>

static void ensure_table_exists(sqlite3* db)
{
    const char *create_table =
        "CREATE TABLE IF NOT EXISTS best_score ("
        " id INTEGER PRIMARY KEY CHECK (id = 1),"
        " score INTEGER"
        ");";
    char *err = nullptr;
    if (sqlite3_exec(db, create_table, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[db] create table error: " << (err ? err : "unknown") << std::endl;
        sqlite3_free(err);
    }
    const char *init_row = "INSERT OR IGNORE INTO best_score (id, score) VALUES (1, 0);";
    if (sqlite3_exec(db, init_row, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[db] init row error: " << (err ? err : "unknown") << std::endl;
        sqlite3_free(err);
    }
}


static int score_select_callback(void* data, int argc, char** argv, char** /*colNames*/)
{
    if (argc > 0 && argv[0] && data) {
        int *out = static_cast<int*>(data);
        *out = std::atoi(argv[0]);
    }
    return 0;
}

int db_get_best_score(const char* dbPath)
{
    sqlite3* db = nullptr;
    if (sqlite3_open(dbPath, &db) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return 0;
    }
    ensure_table_exists(db);

    int best = 0;
    const char *q = "SELECT score FROM best_score WHERE id = 1 LIMIT 1;";
    char *err = nullptr;

    if (sqlite3_exec(db, q, score_select_callback, &best, &err) != SQLITE_OK) {

        sqlite3_free(err);
    }
    sqlite3_close(db);
    return best;
}

bool db_update_best_score_if_better(const char* dbPath, int score)
{
    sqlite3* db = nullptr;
    if (sqlite3_open(dbPath, &db) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return false;
    }
    ensure_table_exists(db);
    int best = db_get_best_score(dbPath);
    if (score <= best) {
        sqlite3_close(db);
        return true; 
    }

    char sql[128];
    int n = snprintf(sql, sizeof(sql), "UPDATE best_score SET score = %d WHERE id = 1;", score);
    if (n <= 0 || n >= (int)sizeof(sql)) {
        sqlite3_close(db);
        return false;
    }
    char *err = nullptr;
    bool ok = true;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        ok = false;
        sqlite3_free(err);
    }
    sqlite3_close(db);
    return ok;
}

