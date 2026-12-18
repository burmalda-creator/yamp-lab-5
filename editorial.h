#ifndef EDITORIAL_H
#define EDITORIAL_H

#include <stddef.h>
#include <stdio.h>

#define MAX_ARTICLES 100
#define FIELD_SIZE 256
#define DATABASE_FILE "articles.txt"

typedef struct {
    char title[FIELD_SIZE];
    char author[FIELD_SIZE];
    char journal[FIELD_SIZE];
    char section[FIELD_SIZE];
} Article;

typedef struct Node {
    Article article;
    struct Node *next;
} Node;

typedef struct {
    Node nodes[MAX_ARTICLES];
    Node *head;
    Node *tail;
    Node *first_free;
    size_t count;
} Database;

void init_database(Database *db);
Node *node_at(Database *db, size_t position);
int append_article(Database *db, const Article *article);
void remove_article(Database *db, size_t index);
int load_database(Database *db);
int save_database(const Database *db);
/* 1 — строка прочитана, 0 — конец файла, -1 — неверная строка. */
int read_line(FILE *stream, char *out, size_t size);
int ask_text(const char *prompt, char *out, int allow_empty);
int ask_number(const char *prompt, size_t low, size_t high, size_t *out);
void show_article(const Article *article, size_t number);
void show_all(const Database *db);
void search_articles(const Database *db);
int enter_article(Article *article);
int run_menu(Database *db);

#endif
