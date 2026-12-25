#include "reader.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
int main(int argc,char **argv){
    QGuiApplication app(argc,argv);
    app.setOrganizationName("OpenReader");
    app.setApplicationName("DjVuReader");
    app.setApplicationDisplayName("DjVu Reader");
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
