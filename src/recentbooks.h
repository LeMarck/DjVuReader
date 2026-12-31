#pragma once
#include <QtCore>

class Reader;
#ifdef Q_OS_MACOS
#include <QMenu>
#endif

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
class RecentBooks : public QObject {
public:
    explicit RecentBooks(Reader &reader);
#ifdef Q_OS_MACOS
    const QMenu &dockMenu() const { return menu; }
#endif

private:
    void refresh();
    Reader &reader;
#ifdef Q_OS_MACOS
    QStringList shown;
    QMenu menu;
#endif
};
#endif
