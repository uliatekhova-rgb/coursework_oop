#pragma once

#include <memory>

#include "AppConfig.h"
#include "IContactStorage.h"

namespace pbgui {

// Создаёт хранилище, выбранное в настройках: файл или PostgreSQL.
std::unique_ptr<pb::IContactStorage> createStorage(const AppConfig& config);

}  // namespace pbgui
