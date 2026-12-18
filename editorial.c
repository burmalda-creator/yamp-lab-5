#include "editorial.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <string.h>

/* В начале все узлы входят в список свободных мест. */
void init_database(Database *db)
{
    db->head = NULL;
    db->tail = NULL;
    db->count = 0;
    db->first_free = &db->nodes[0];
    for (size_t i = 0; i + 1 < MAX_ARTICLES; i++)
        db->nodes[i].next = &db->nodes[i + 1];
    db->nodes[MAX_ARTICLES - 1].next = NULL;
}

Node *node_at(Database *db, size_t position)
{
    Node *node = db->head;
    for (size_t i = 0; node && i < position; i++)
        node = node->next;
    return node;
}

int append_article(Database *db, const Article *article)
{
    Node *node = db->first_free;
    if (!node)
        return 0;
    db->first_free = node->next;
    node->article = *article;
    node->next = NULL;
    if (db->tail)
        db->tail->next = node;
    else
        db->head = node;
    db->tail = node;
    db->count++;
    return 1;
}

void remove_article(Database *db, size_t index)
{
    if (index >= db->count)
        return;
    Node *previous = NULL;
    Node *node = db->head;
    if (index > 0) {
        previous = node_at(db, index - 1);
        node = previous->next;
        previous->next = node->next;
    } else {
        db->head = node->next;
    }
    if (node == db->tail)
        db->tail = previous;

    /* Возвращаем удалённый узел в список свободных мест. */
    node->next = db->first_free;
    db->first_free = node;
    db->count--;
}

int load_database(Database *db)
{
    FILE *file = fopen(DATABASE_FILE, "r");
    if (!file)
        return errno == ENOENT;
    Article a;
    int status;
    while ((status = read_line(file, a.title, FIELD_SIZE)) == 1) {
        if (db->count == MAX_ARTICLES) {
            fprintf(stderr, "В файле больше %d статей.\n", MAX_ARTICLES);
            status = -1;
            break;
        }
        if (!a.title[0] || read_line(file, a.author, FIELD_SIZE) != 1 || !a.author[0]
            || read_line(file, a.journal, FIELD_SIZE) != 1 || !a.journal[0]
            || read_line(file, a.section, FIELD_SIZE) != 1 || !a.section[0]
            || !append_article(db, &a)) {
            status = -1;
            break;
        }
    }
    int ok = status == 0 && !ferror(file);
    fclose(file);
    return ok;
}

int save_database(const Database *db)
{
    const char *temporary = DATABASE_FILE ".tmp";
    FILE *file = fopen(temporary, "w");
    if (!file)
        return 0;
    int ok = 1;
    for (const Node *node = db->head; node; node = node->next) {
        const Article *a = &node->article;
        if (fprintf(file, "%s\n%s\n%s\n%s\n", a->title, a->author,
                    a->journal, a->section) < 0) {
            ok = 0;
            break;
        }
    }
    if (fclose(file) != 0)
        ok = 0;
    if (ok) {
        ok = rename(temporary, DATABASE_FILE) == 0;
    }
    if (!ok)
        remove(temporary);
    return ok;
}

int read_line(FILE *stream, char *out, size_t size)
{
    size_t used = 0;
    int ch, invalid = 0;
    while ((ch = fgetc(stream)) != EOF && ch != '\n') {
        if (ch == '\0' || used == size - 1)
            invalid = 1;
        else
            out[used++] = (char)ch;
    }
    if (invalid || ferror(stream))
        return -1;
    if (ch == EOF && used == 0)
        return 0;
    while (used && isspace((unsigned char)out[used - 1]))
        used--;
    out[used] = '\0';
    size_t first = 0;
    while (first < used && isspace((unsigned char)out[first]))
        first++;
    memmove(out, out + first, used - first + 1);
    return 1;
}

int ask_text(const char *prompt, char *out, int allow_empty)
{
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        int status = read_line(stdin, out, FIELD_SIZE);
        if (!status || ferror(stdin))
            return 0;
        if (status == 1 && (allow_empty || out[0]))
            return 1;
        puts("Проверьте ввод. Длина поля — до 255 байт.");
    }
}

int ask_number(const char *prompt, size_t low, size_t high, size_t *out)
{
    char line[FIELD_SIZE];
    while (ask_text(prompt, line, 0)) {
        char *end;
        errno = 0;
        uintmax_t value = strtoumax(line, &end, 10);
        if (isdigit((unsigned char)line[0]) && *end == '\0' && !errno
            && value >= low && value <= high) {
            *out = (size_t)value;
            return 1;
        }
        printf("Введите целое число от %zu до %zu.\n", low, high);
    }
    return 0;
}

void show_article(const Article *a, size_t number)
{
    printf("[%zu] %s\n    Автор: %s\n    Журнал: %s\n    Рубрика: %s\n",
           number, a->title, a->author, a->journal, a->section);
}

void show_all(const Database *db)
{
    if (!db->count)
        puts("База статей пуста.");
    size_t number = 0;
    for (const Node *node = db->head; node; node = node->next)
        show_article(&node->article, ++number);
}

int enter_article(Article *a)
{
    return ask_text("Название статьи: ", a->title, 0)
        && ask_text("Автор: ", a->author, 0)
        && ask_text("Журнал: ", a->journal, 0)
        && ask_text("Рубрика: ", a->section, 0);
}

void search_articles(const Database *db)
{
    char journal[FIELD_SIZE], author[FIELD_SIZE];
    puts("Введите фрагмент с учётом регистра. Enter пропускает поле.");
    if (!ask_text("Журнал: ", journal, 1) || !ask_text("Автор: ", author, 1))
        return;
    if (!journal[0] && !author[0]) {
        puts("Для поиска заполните хотя бы одно поле.");
        return;
    }
    size_t found = 0;
    size_t number = 0;
    for (const Node *node = db->head; node; node = node->next) {
        number++;
        const Article *a = &node->article;
        if (strstr(a->journal, journal) && strstr(a->author, author)) {
            show_article(a, number);
            found++;
        }
    }
    printf("Найдено статей: %zu\n", found);
}

int run_menu(Database *db)
{
    size_t action, number;
    int changed = 0;
    puts("Редакция журналов");
    for (;;) {
        puts("\n1. Показать все статьи\n2. Найти статьи\n3. Добавить статью"
             "\n4. Редактировать статью\n5. Удалить статью\n0. Сохранить и выйти");
        if (!ask_number("Ваш выбор: ", 0, 5, &action) || action == 0)
            break;
        if (action == 1) {
            show_all(db);
        } else if (action == 3) {
            if (db->count == MAX_ARTICLES) {
                printf("База заполнена: максимум %d статей.\n", MAX_ARTICLES);
                continue;
            }
            Article article;
            if (!enter_article(&article))
                break;
            if (append_article(db, &article)) {
                puts("Статья добавлена.");
                changed = 1;
            } else {
                puts("Нет свободной ячейки.");
            }
        } else if (!db->count) {
            puts("База статей пуста.");
        } else if (action == 2) {
            search_articles(db);
        } else {
            show_all(db);
            if (!ask_number("Номер статьи (0 — отмена): ", 0, db->count, &number))
                break;
            if (!number)
                continue;
            if (action == 4) {
                Article replacement;
                puts("Введите обновлённые данные статьи.");
                if (!enter_article(&replacement))
                    break;
                node_at(db, number - 1)->article = replacement;
                puts("Статья изменена.");
            } else {
                remove_article(db, number - 1);
                puts("Статья удалена.");
            }
            changed = 1;
        }
    }
    if (changed && !save_database(db)) {
        fputs("Ошибка сохранения articles.txt.\n", stderr);
        return 0;
    }
    if (changed)
        puts("Изменения сохранены в articles.txt.");
    return 1;
}
