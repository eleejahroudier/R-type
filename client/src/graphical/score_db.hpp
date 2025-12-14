#pragma once

// Very small, simple helpers to store a single best score in sqlite.
// Use db_get_best_score(path) and db_update_best_score_if_better(path, score).

int db_get_best_score(const char* dbPath);
bool db_update_best_score_if_better(const char* dbPath, int score);

