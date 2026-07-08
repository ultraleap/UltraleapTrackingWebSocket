#include "server.h"

#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __APPLE__
#import <Cocoa/Cocoa.h>

@interface AppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation AppDelegate
- (void)applicationWillTerminate:(NSNotification*)aNotification {
  stop_server();
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender {
  stop_server();
  return NSTerminateNow;
}
@end

namespace {
// A background thread for our server loop
void *server_thread(void * /*arg*/) {
  start_server();
  return nullptr;
}
}  // namespace

int main(int /*argc*/, const char * /*argv*/[]) {
  // Redirect stdout and stderr to the log file (as the old launcher script did)
  const char* home = getenv("HOME");
  if (home) {
    char log_path[1024];
    snprintf(log_path, sizeof(log_path), "%s/Library/Logs/UltraleapTrackingWebSocket.log", home);
    freopen(log_path, "w", stdout);
    freopen(log_path, "w", stderr);
    // Disable buffering for immediate logging
    setbuf(stdout, nullptr);
    setbuf(stderr, nullptr);
  }

  // Start the server in a background thread
  pthread_t thread_id;
  pthread_create(&thread_id, nullptr, server_thread, nullptr);

  // Initialize the Cocoa application
  [NSApplication sharedApplication];
  AppDelegate* delegate = [[AppDelegate alloc] init];
  [NSApp setDelegate:delegate];

  // Programmatically create the main menu so Cmd-Q works
  NSMenu* mainMenu = [[NSMenu alloc] init];
  NSMenuItem* appMenuItem = [[NSMenuItem alloc] init];
  [mainMenu addItem:appMenuItem];
  [NSApp setMainMenu:mainMenu];

  NSMenu* appMenu = [[NSMenu alloc] init];
  NSMenuItem* quitMenuItem = [[NSMenuItem alloc] initWithTitle:@"Quit Ultraleap Tracking Websocket"
                                                        action:@selector(terminate:)
                                                 keyEquivalent:@"q"];
  [appMenu addItem:quitMenuItem];
  [appMenuItem setSubmenu:appMenu];

  // Run the main event loop
  [NSApp run];

  stop_server();
  pthread_join(thread_id, nullptr);

  return 0;
}
#else
namespace {
void handle_signal(int sig) { stop_server(); }
}  // namespace

int main(void) {
  // Handle signals for graceful shutdown
  signal(SIGTERM, handle_signal);
  signal(SIGINT, handle_signal);

  return start_server();
}
#endif