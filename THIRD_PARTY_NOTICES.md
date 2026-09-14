# Сторонние компоненты

## SQLite 3.46.1

В `third_party/sqlite/` включена исходная amalgamation SQLite 3.46.1:
`sqlite3.c`, `sqlite3.h`, `sqlite3ext.h`. Файлы библиотеки сохранены без изменений.
Версия фиксирована для воспроизводимой сборки учебного проекта; это не заявление
об использовании последней версии SQLite.

- Источник: https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip
- Официальный сайт: https://www.sqlite.org/
- Условия распространения: [Public Domain](https://www.sqlite.org/copyright.html).

SQLite компилируется из C отдельной статической библиотекой. Установка SQLite
на машине пользователя и подключение к серверу не требуются.
