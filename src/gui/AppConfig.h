#pragma once

#include <optional>

#include <QString>

namespace pbgui {

enum class StorageType { File, Postgres };

struct PostgresParams {
    QString host = QStringLiteral("localhost");
    int port = 5432;
    QString database = QStringLiteral("phonebook");
    QString user = QStringLiteral("postgres");
    QString password;  // пусто — libpq возьмёт PGPASSWORD или ~/.pgpass
};

// Настройки приложения. Где хранить контакты, определяется (по убыванию приоритета):
//   1. аргументом командной строки --storage=file|postgres  (функция main),
//   2. файлом config.ini, раздел [storage], ключ type,
//   3. значением, заданным при сборке: -DPHONEBOOK_DEFAULT_STORAGE=file|postgres.
struct AppConfig {
    StorageType type = StorageType::File;
    QString filePath = QStringLiteral("contacts.tsv");
    PostgresParams pg;
    QString configPathUsed;  // пусто, если config.ini не найден

    static std::optional<StorageType> parseType(const QString& text);
    static QString typeName(StorageType type);

    // configPath пустой — ищем config.ini в текущем каталоге, затем рядом с программой.
    // storageOverride / fileOverride — значения из командной строки (могут быть пустыми).
    // При неверных значениях возвращает std::nullopt и заполняет error.
    static std::optional<AppConfig> load(const QString& configPath, const QString& storageOverride,
                                         const QString& fileOverride, QString* error);

    // Короткое описание для строки состояния.
    QString describe() const;
};

}  // namespace pbgui
