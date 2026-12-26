#import "AppDelegate.h"

@interface AppDelegate ()
@property(nonatomic, strong) NSWindow *window;
@end

@implementation AppDelegate

- (void)applicationWillFinishLaunching:(NSNotification *)notification {
    NSApp.mainMenu = [self makeMainMenu];
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification {
    self.window = [self makeWindow];
    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activate];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender {
    return YES;
}

- (BOOL)applicationSupportsSecureRestorableState:(NSApplication *)application {
    return YES;
}

- (NSWindow *)makeWindow {
    NSWindowStyleMask style =
        NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 720, 640)
                                                   styleMask:style
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    // ARC owns the window, so closing it must not release it a second time.
    window.releasedWhenClosed = NO;
    window.title = @"RouteReady";
    window.contentMinSize = NSMakeSize(480, 480);
    return window;
}

- (NSMenu *)makeMainMenu {
    NSMenu *applicationMenu = [[NSMenu alloc] init];
    [applicationMenu addItemWithTitle:@"About RouteReady" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [applicationMenu addItem:NSMenuItem.separatorItem];
    [applicationMenu addItemWithTitle:@"Hide RouteReady" action:@selector(hide:) keyEquivalent:@"h"];
    [applicationMenu addItemWithTitle:@"Quit RouteReady" action:@selector(terminate:) keyEquivalent:@"q"];

    NSMenu *windowMenu = [[NSMenu alloc] initWithTitle:@"Window"];
    [windowMenu addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"];
    [windowMenu addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    NSApp.windowsMenu = windowMenu;

    NSMenu *mainMenu = [[NSMenu alloc] init];
    for (NSMenu *menu in @[ applicationMenu, windowMenu ]) {
        NSMenuItem *item = [[NSMenuItem alloc] init];
        item.submenu = menu;
        [mainMenu addItem:item];
    }
    return mainMenu;
}

@end
