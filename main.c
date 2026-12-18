#include "editorial.h"
#include <stdlib.h>

int main(void)
{
    static Database db;
    init_database(&db);
    int ok = load_database(&db);
    if (ok)
        ok = run_menu(&db);
    else
        fputs("Не удалось прочитать базу articles.txt. Проверьте файл.\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
