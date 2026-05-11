#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include "mainwindow.h"
#include "driver.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("QRV");

    QTranslator translator;
    for (const QString &locale : QLocale::system().uiLanguages()) {
        const QString baseName = "QRV_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    
    MainWindow w;
    w.show();
    return a.exec();
}
