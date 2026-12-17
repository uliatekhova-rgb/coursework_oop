#include "AppConfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>

#ifndef PHONEBOOK_DEFAULT_STORAGE
#define PHONEBOOK_DEFAULT_STORAGE "file"
#endif

namespace pbgui {

std::optional<StorageType> AppConfig::parseType(const QString& text) {
    const QString t = text.trimmed().toLower();
    if (t == QLatin1String("file")) return StorageType::File;
    if (t == QLatin1String("postgres") || t == QLatin1String("postgresql") || t == QLatin1String("db"))
        return StorageType::Postgres;
    return std::nullopt;
}

QString AppConfig::typeName(StorageType type) {
    return type == StorageType::File ? QStringLiteral("file") : QStringLiteral("postgres");
}

std::optional<AppConfig> AppConfig::load(const QString& configPath, const QString& storageOverride,
                                         const QString& fileOverride, QString* error) {
    AppConfig cfg;

    // 3. значение по умолчанию, заданное при сборке
    if (auto t = parseType(QString::fromLatin1(PHONEBOOK_DEFAULT_STORAGE))) cfg.type = *t;

    // 2. config.ini
    QString path = configPath;
    if (path.isEmpty()) {
        const QStringList candidates = {QDir::current().filePath(QStringLiteral("config.ini")),
                                        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("config.ini"))};
        for (const QString& c : candidates) {
            if (QFileInfo::exists(c)) {
                path = c;
                break;
            }
        }
    } else if (!QFileInfo::exists(path)) {
        if (error) *error = QStringLiteral("Файл настроек не найден: %1").arg(path);
        return std::nullopt;
    }

    if (!path.isEmpty()) {
        QSettings s(path, QSettings::IniFormat);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        s.setIniCodec("UTF-8");  // в Qt 6 INI-файлы читаются как UTF-8 по умолчанию
#endif
        cfg.configPathUsed = path;

        const QString type = s.value(QStringLiteral("storage/type")).toString();
        if (!type.isEmpty()) {
            auto t = parseType(type);
            if (!t) {
                if (error) *error = QStringLiteral("config.ini: неизвестный тип хранилища «%1» (нужно file или postgres)").arg(type);
                return std::nullopt;
            }
            cfg.type = *t;
        }
        cfg.filePath = s.value(QStringLiteral("storage/file"), cfg.filePath).toString();
        cfg.pg.host = s.value(QStringLiteral("postgres/host"), cfg.pg.host).toString();
        cfg.pg.port = s.value(QStringLiteral("postgres/port"), cfg.pg.port).toInt();
        cfg.pg.database = s.value(QStringLiteral("postgres/database"), cfg.pg.database).toString();
        cfg.pg.user = s.value(QStringLiteral("postgres/user"), cfg.pg.user).toString();
        cfg.pg.password = s.value(QStringLiteral("postgres/password"), cfg.pg.password).toString();
    }

    // 1. аргументы командной строки
    if (!storageOverride.isEmpty()) {
        auto t = parseType(storageOverride);
        if (!t) {
            if (error) *error = QStringLiteral("--storage: неизвестное значение «%1» (нужно file или postgres)").arg(storageOverride);
            return std::nullopt;
        }
        cfg.type = *t;
    }
    if (!fileOverride.isEmpty()) cfg.filePath = fileOverride;

    return cfg;
}

QString AppConfig::describe() const {
    if (type == StorageType::File) return QStringLiteral("Хранилище: файл %1").arg(filePath);
    return QStringLiteral("Хранилище: PostgreSQL %1@%2:%3/%4").arg(pg.user, pg.host).arg(pg.port).arg(pg.database);
}

}  // namespace pbgui
