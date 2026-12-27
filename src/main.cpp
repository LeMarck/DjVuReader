#include "reader.h"
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
int main(int argc,char **argv){
    QGuiApplication app(argc,argv);
    app.setOrganizationName("OpenReader");
    app.setApplicationName("DjVuReader");
    app.setApplicationVersion(READER_VERSION);
    app.setApplicationDisplayName("DjVu Reader");
#if defined(Q_OS_LINUX)
    app.setDesktopFileName("org.openreader.djvu");
#endif
#if !defined(Q_OS_MACOS)
    app.setWindowIcon(QIcon(":/icons/DjVuReader.png"));
#endif
    QQuickStyle::setStyle("Basic");
    auto pages=new Pages;
    Reader reader(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),pages);
    QQmlApplicationEngine engine;
    engine.addImageProvider("pages",pages);
    engine.setInitialProperties({{"reader",QVariant::fromValue(&reader)}});
    engine.loadFromModule("Book","Main");
    if(engine.rootObjects().isEmpty()) return 1;
    if(argc>1 && QFileInfo::exists(app.arguments()[1]))
        reader.open(QUrl::fromLocalFile(QFileInfo(app.arguments()[1]).absoluteFilePath()));
    else reader.resume();
    return app.exec();
}
