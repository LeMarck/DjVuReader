#import <AppKit/AppKit.h>
#include "reader.h"
#include <QPointer>
#include <QQuickWindow>

// Qt Quick creates the native menu bar but does not expose an application-menu role.
@interface ReaderApplicationItem : NSMenuItem {
    QPointer<QQuickWindow> window;
}
- (instancetype)initWithTitle:(NSString *)title window:(QQuickWindow *)owner selector:(SEL)selector;
@end

@implementation ReaderApplicationItem
- (instancetype)initWithTitle:(NSString *)title window:(QQuickWindow *)owner selector:(SEL)selector {
    self = [super initWithTitle:title action:selector keyEquivalent:@""];
    if (self) {
        window = owner;
        self.target = self;
    }
    return self;
}
- (BOOL)validateMenuItem:(NSMenuItem *)item {
    return window && window->property("applicationMenuEnabled").toBool();
}
- (void)aboutReader:(id)sender {
    if (window)
        QMetaObject::invokeMethod(window, "aboutReader");
}
- (void)showSettings:(id)sender {
    if (window)
        QMetaObject::invokeMethod(window, "showSettings");
}
- (void)checkUpdates:(id)sender {
    if (window)
        QMetaObject::invokeMethod(window, "requestUpdateCheck");
}
@end

void installApplicationMenu(QQuickWindow *window, Reader &reader) {
    NSMenu *menu = NSApp.mainMenu.itemArray.firstObject.submenu;
    if (!menu)
        return;
    auto add = [menu, window](SEL action, NSInteger index) {
        auto item = [[ReaderApplicationItem alloc] initWithTitle:@"" window:window selector:action];
        [menu insertItem:item atIndex:index];
        return item;
    };
    auto about = add(@selector(aboutReader:), 0);
    auto updates = add(@selector(checkUpdates:), 1);
    [menu insertItem:[NSMenuItem separatorItem] atIndex:2];
    auto settings = add(@selector(showSettings:), 3);
    settings.keyEquivalent = @",";
    settings.keyEquivalentModifierMask = NSEventModifierFlagCommand;
    [menu insertItem:[NSMenuItem separatorItem] atIndex:4];
    auto translate = [about, updates, settings] {
        about.title = QCoreApplication::translate("Reader", "О программе DjVu Reader").toNSString();
        updates.title = QCoreApplication::translate("Reader", "Проверить обновления…").toNSString();
        settings.title = QCoreApplication::translate("Reader", "Настройки…").toNSString();
    };
    QObject::connect(&reader, &Reader::languageChanged, window, translate);
    translate();
}
