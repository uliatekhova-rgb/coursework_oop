#include "StorageFactory.h"

#include "FileContactStorage.h"
#include "PostgresContactStorage.h"

namespace pbgui {

std::unique_ptr<pb::IContactStorage> createStorage(const AppConfig& config) {
    switch (config.type) {
        case StorageType::Postgres:
            return std::make_unique<PostgresContactStorage>(config.pg);
        case StorageType::File:
            break;
    }
    return std::make_unique<pb::FileContactStorage>(config.filePath.toUtf8().toStdString());
}

}  // namespace pbgui
