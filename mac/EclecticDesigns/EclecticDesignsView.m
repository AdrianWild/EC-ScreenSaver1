// Eclectic Designs screensaver — macOS
// A ScreenSaverView that shows the WebGL screensaver page (index.html, bundled in Resources)
// in a WKWebView. The page animates itself; this view just hosts it.
#import <ScreenSaver/ScreenSaver.h>
#import <WebKit/WebKit.h>

// A web view that never takes the mouse or keyboard, so any input still wakes the Mac.
@interface EDWebView : WKWebView
@end

@implementation EDWebView
- (NSView *)hitTest:(NSPoint)point { return nil; }
- (BOOL)acceptsFirstResponder { return NO; }
@end

@interface EclecticDesignsView : ScreenSaverView
@end

@implementation EclecticDesignsView {
  EDWebView *_web;
}

- (instancetype)initWithFrame:(NSRect)frame isPreview:(BOOL)isPreview {
  self = [super initWithFrame:frame isPreview:isPreview];
  if (self) {
    [self setAnimationTimeInterval:1.0];
    self.wantsLayer = YES;
    self.layer.backgroundColor = NSColor.blackColor.CGColor;

    WKWebViewConfiguration *config = [[WKWebViewConfiguration alloc] init];
    config.suppressesIncrementalRendering = YES;
    _web = [[EDWebView alloc] initWithFrame:self.bounds configuration:config];
    _web.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    @try { [_web setValue:@NO forKey:@"drawsBackground"]; } @catch (NSException *e) {}   // no white flash
    [self addSubview:_web];

    NSBundle *bundle = [NSBundle bundleForClass:[self class]];
    NSURL *page = [bundle URLForResource:@"index" withExtension:@"html"];
    if (page) {
      [_web loadFileURL:page allowingReadAccessToURL:[page URLByDeletingLastPathComponent]];
    }
  }
  return self;
}

- (void)drawRect:(NSRect)rect {
  [[NSColor blackColor] setFill];
  NSRectFill(rect);
}

- (void)animateOneFrame {}
- (BOOL)hasConfigureSheet { return NO; }
- (NSWindow *)configureSheet { return nil; }

@end
