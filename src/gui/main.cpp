// Телефонный справочник с графическим интерфейсом Qt (задача 2).
//
// Выбор хранилища (по убыванию приоритета):
//   --storage=file|postgres  ->  config.ini ([storage] type=...)  ->  -DPHONEBOOK_DEFAULT_STORAGE при сборке.

#include <memory>

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>

#include "AppConfig.h"
#include "ContactBook.h"
#include "MainWindow.h"
#include "StorageFactory.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("phonebook"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Телефонный справочник"));
    parser.addHelpOption();
    parser.addOption({QStringLiteral("storage"), QStringLiteral("Где хранить контакты: file или postgres."), QStringLiteral("type")});
    parser.addOption({QStringLiteral("file"), QStringLiteral("Путь к файлу контактов (для --storage=file)."), QStringLiteral("path")});
    parser.addOption({QStringLiteral("config"), QStringLiteral("Путь к config.ini."), QStringLiteral("path")});
    parser.process(app);

    QString error;
    const auto config = pbgui::AppConfig::load(parser.value(QStringLiteral("config")), parser.value(QStringLiteral("storage")),
                                               parser.value(QStringLiteral("file")), &error);
    if (!config) {
        QMessageBox::critical(nullptr, QStringLiteral("Ошибка настроек"), error);
        return 2;
    }

    pb::ContactBook book(pbgui::createStorage(*config));
    try {
        book.load();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, QStringLiteral("Не удалось загрузить контакты"), QString::fromUtf8(e.what()));
        return 1;
    }

    pbgui::MainWindow window(&book, config->describe());
    window.show();
    return app.exec();
}
