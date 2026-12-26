#import <Cocoa/Cocoa.h>

#import "AppDelegate.h"

int main() {
    @autoreleasepool {
        NSApplication *application = NSApplication.sharedApplication;
        // NSApplication keeps its delegate weakly, so this variable owns it until the app ends.
        AppDelegate *delegate = [[AppDelegate alloc] init];
        application.delegate = delegate;
        [application run];
    }
    return 0;
}
