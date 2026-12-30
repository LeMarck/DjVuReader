#import <AppKit/AppKit.h>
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
- (void)checkUpdates:(id)sender {
    if (window)
        QMetaObject::invokeMethod(window, "requestUpdateCheck");
}
@end

void installApplicationMenu(QQuickWindow *window) {
    NSMenu *menu = NSApp.mainMenu.itemArray.firstObject.submenu;
    if (!menu)
        return;
    [menu insertItem:[[ReaderApplicationItem alloc] initWithTitle:@"О программе DjVu Reader"
                                                           window:window
                                                         selector:@selector(aboutReader:)]
             atIndex:0];
    [menu insertItem:[[ReaderApplicationItem alloc] initWithTitle:@"Проверить обновления…"
                                                           window:window
                                                         selector:@selector(checkUpdates:)]
             atIndex:1];
    [menu insertItem:[NSMenuItem separatorItem] atIndex:2];
}
