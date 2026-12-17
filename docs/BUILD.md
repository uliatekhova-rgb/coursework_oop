# Сборка и запуск

## Требования

- CMake ≥ 3.16, компилятор C++17 (GCC, Clang или MSVC).
- Для задачи 1 (консоль) Qt **не нужен**.

## Задача 1: консольное приложение

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/phonebook_tests            # автотесты ядра
./build/phonebook_cli contacts.tsv # запуск; путь к файлу необязателен
```

Данные хранятся в текстовом файле (по умолчанию `contacts.tsv`): первая строка — заголовок `#phonebook v1`, дальше один контакт на строку, поля через табуляцию.

Меню: список, добавить, изменить, удалить, сортировка по полю, поиск по нескольким полям (контакт должен подходить под все введённые условия, регистр не учитывается).

## Задача 2: графический интерфейс Qt и PostgreSQL

Нужны Qt 6 (Widgets, Sql; подойдёт и Qt 5.15) и драйвер QPSQL.

```bash
# Ubuntu / Debian
sudo apt install qt6-base-dev libqt6sql6-psql postgresql

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/phonebook_gui
```

Если Qt не найден, CMake пропускает GUI, а консольная версия и тесты собираются как раньше.

### Выбор хранилища: файл или база данных

Приоритет (от высшего к низшему):

1. Аргумент командной строки (функция `main`): `--storage=file` или `--storage=postgres`, дополнительно `--file=путь`, `--config=путь`.
2. Файл `config.ini` (в текущем каталоге или рядом с программой), образец — `config.example.ini`.
3. Значение, заданное при сборке: `cmake -DPHONEBOOK_DEFAULT_STORAGE=postgres ...` (по умолчанию `file`).

Примеры:

```bash
./build/phonebook_gui                                  # как задано в config.ini / при сборке
./build/phonebook_gui --storage=file --file=mine.tsv   # файл
./build/phonebook_gui --storage=postgres               # база данных
```

### Подготовка PostgreSQL

```bash
sudo -u postgres createdb phonebook
# в config.ini: [postgres] host, port, database, user, password
```

Таблицы `contacts` и `phones` создаются приложением при первом подключении (схема — `docs/schema.sql`).
Пароль можно не писать в `config.ini`: тогда используется переменная `PGPASSWORD` или `~/.pgpass`.

### Тесты

```bash
./build/phonebook_tests                      # ядро
QT_QPA_PLATFORM=offscreen ./build/phonebook_gui_tests   # Qt-часть (без дисплея)

# с проверкой реальной БД (ВНИМАНИЕ: тест очищает таблицы указанной базы — используйте отдельную тестовую БД)
PB_TEST_PG_HOST=127.0.0.1 PB_TEST_PG_DB=phonebook_test PB_TEST_PG_USER=postgres PB_TEST_PG_PASSWORD=... \
QT_QPA_PLATFORM=offscreen ./build/phonebook_gui_tests
```
