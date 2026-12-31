// Island12.inc - pause / cancel controls, paused media dots, voice memo, maps, call buttons, screen-record stop.
// All glyphs are drawn here by hand (no system / Apple icon images).

static void W12ClkPublish(int kind, BOOL running, double msValue);
static void W12ClkLabels(UIView *v, NSMutableArray *out, int d);
static double W12ParseClock(NSString *t, BOOL *hasFrac);

#define W12_N_CLK   "com.wave12.clockstate"
#define W12_N_MEMO  "com.wave12.memostate"
#define W12_N_MAPS  "com.wave12.mapsstate"
#define W12_N_CCMD  "com.wave12.cmd.clock"      // state: 1 stopwatch toggle, 2 stopwatch cancel, 3 timer toggle, 4 timer cancel
#define W12_N_MCMD  "com.wave12.cmd.memo"       // state: 1 pause / resume, 2 done
#define W12_N_ACK   "com.wave12.cmd.ack"

static uint64_t W12NGet(const char *n) { int t = 0; uint64_t v = 0; if (notify_register_check(n, &t) == NOTIFY_STATUS_OK) { notify_get_state(t, &v); notify_cancel(t); } return v; }
static void W12NSet(const char *n, uint64_t v) {
    static NSMutableDictionary *tok; if (!tok) tok = [NSMutableDictionary dictionary];
    NSString *k = @(n); NSNumber *t = tok[k];
    if (!t) { int x = 0; notify_register_check(n, &x); t = @(x); tok[k] = t; }          // keep the registration alive so the state survives
    notify_set_state(t.intValue, v); notify_post(n);
}
static double W12NowMs(void) { return [[NSDate date] timeIntervalSince1970] * 1000.0; }

// MARK: glyphs
static UIBezierPath *W12XPath(CGFloat s) {
    UIBezierPath *l = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(-s / 2, -s * 0.085, s, s * 0.17) cornerRadius:s * 0.085];
    [l applyTransform:CGAffineTransformMakeRotation(M_PI_4)];
    UIBezierPath *r = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(-s / 2, -s * 0.085, s, s * 0.17) cornerRadius:s * 0.085];
    [r applyTransform:CGAffineTransformMakeRotation(-M_PI_4)];
    [l appendPath:r]; return l;
}
static UIBezierPath *W12StopPath(CGFloat s) { return [UIBezierPath bezierPathWithRoundedRect:CGRectMake(0, 0, s, s) cornerRadius:s * 0.24]; }
static UIBezierPath *W12CheckPath(CGFloat s) {
    UIBezierPath *p = [UIBezierPath bezierPath];
    [p moveToPoint:CGPointMake(0, s * 0.45)]; [p addLineToPoint:CGPointMake(s * 0.18, s * 0.27)]; [p addLineToPoint:CGPointMake(s * 0.37, s * 0.46)];
    [p addLineToPoint:CGPointMake(s * 0.82, 0)]; [p addLineToPoint:CGPointMake(s, s * 0.18)]; [p addLineToPoint:CGPointMake(s * 0.37, s * 0.82)];
    [p closePath]; return p;
}
// turn arrow on a 22 x 22 grid: 0 straight, -1 left, 1 right, 2 U-turn
static CAShapeLayer *W12ArrowLayer(int dir, UIColor *c) {
    CAShapeLayer *l = [CAShapeLayer layer]; l.fillColor = nil; l.strokeColor = c.CGColor; l.lineWidth = 2.6; l.lineCap = kCALineCapRound; l.lineJoin = kCALineJoinRound;
    l.frame = CGRectMake(0, 0, 22, 22);
    UIBezierPath *p = [UIBezierPath bezierPath];
    if (dir == 0) {
        [p moveToPoint:CGPointMake(11, 19)]; [p addLineToPoint:CGPointMake(11, 4)];
        [p moveToPoint:CGPointMake(6, 9)]; [p addLineToPoint:CGPointMake(11, 4)]; [p addLineToPoint:CGPointMake(16, 9)];
    } else if (dir == 2) {
        [p moveToPoint:CGPointMake(16, 19)]; [p addLineToPoint:CGPointMake(16, 9)];
        [p addArcWithCenter:CGPointMake(11, 9) radius:5 startAngle:0 endAngle:M_PI clockwise:NO]; [p addLineToPoint:CGPointMake(6, 15)];
        [p moveToPoint:CGPointMake(2.5, 11.5)]; [p addLineToPoint:CGPointMake(6, 15)]; [p addLineToPoint:CGPointMake(9.5, 11.5)];
    } else {
        [p moveToPoint:CGPointMake(6, 19)]; [p addLineToPoint:CGPointMake(6, 12)];
        [p addQuadCurveToPoint:CGPointMake(10, 8) controlPoint:CGPointMake(6, 8)]; [p addLineToPoint:CGPointMake(18, 8)];
        [p moveToPoint:CGPointMake(14, 4)]; [p addLineToPoint:CGPointMake(18, 8)]; [p addLineToPoint:CGPointMake(14, 12)];
        if (dir < 0) [p applyTransform:CGAffineTransformMake(-1, 0, 0, 1, 22, 0)];
    }
    l.path = p.CGPath; return l;
}
static CALayer *W12MicLayer(UIColor *c) {
    CALayer *h = [CALayer layer]; h.frame = CGRectMake(0, 0, 22, 22);
    CAShapeLayer *a = [CAShapeLayer layer]; a.fillColor = c.CGColor; a.path = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(7.4, 1, 7.2, 13) cornerRadius:3.6].CGPath;
    CAShapeLayer *b = [CAShapeLayer layer]; b.fillColor = nil; b.strokeColor = c.CGColor; b.lineWidth = 2; b.lineCap = kCALineCapRound;
    UIBezierPath *p = [UIBezierPath bezierPath]; [p addArcWithCenter:CGPointMake(11, 10) radius:6.6 startAngle:0 endAngle:M_PI clockwise:YES];
    [p moveToPoint:CGPointMake(11, 16.6)]; [p addLineToPoint:CGPointMake(11, 20.6)]; [p moveToPoint:CGPointMake(7.4, 20.6)]; [p addLineToPoint:CGPointMake(14.6, 20.6)];
    b.path = p.CGPath; [h addSublayer:a]; [h addSublayer:b]; return h;
}

// MARK: SpringBoard side helpers
static BOOL W12AppRunning(NSString *bid) {
    id ac = W12Call(NSClassFromString(@"SBApplicationController"), @selector(sharedInstance));
    SEL s = NSSelectorFromString(@"applicationWithBundleIdentifier:");
    if (![ac respondsToSelector:s]) return YES;
    id app = ((id (*)(id, SEL, id))objc_msgSend)(ac, s, bid);
    if (!app) return NO;
    if (![app respondsToSelector:NSSelectorFromString(@"processState")]) return YES;
    return W12Call(app, NSSelectorFromString(@"processState")) != nil;
}
// wake a suspended app for a few seconds so that it can handle our command
static void W12Wake(NSString *bid) {
    dlopen("/System/Library/PrivateFrameworks/AssertionServices.framework/AssertionServices", RTLD_LAZY);
    Class c = NSClassFromString(@"BKSProcessAssertion");
    SEL s = NSSelectorFromString(@"initWithBundleIdentifier:flags:reason:name:withHandler:");
    if (!c || ![c instancesRespondToSelector:s]) return;
    id a = ((id (*)(id, SEL, id, unsigned, unsigned, id, id))objc_msgSend)([c alloc], s, bid, 0xF, 7, @"w12.island", nil);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ W12Call(a, NSSelectorFromString(@"invalidate")); });
}
static void W12Open(NSString *bid) {
    UIApplication *app = [UIApplication sharedApplication]; SEL s = NSSelectorFromString(@"launchApplicationWithIdentifier:suspended:");
    if ([app respondsToSelector:s]) ((BOOL (*)(id, SEL, id, BOOL))objc_msgSend)(app, s, bid, NO);
}
// send a command; if the app does not confirm, restore the old state and open the app
static void W12Send(const char *cmd, uint64_t code, NSString *bid, void (^fail)(void)) {
    if (!W12AppRunning(bid)) { if (fail) fail(); W12Open(bid); return; }
    W12Wake(bid);
    uint64_t before = W12NGet(W12_N_ACK);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.3 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{ W12NSet(cmd, code); });
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.6 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        if (W12NGet(W12_N_ACK) == before) { W12_LOG(@"island: %@ did not confirm command %llu", bid, code); if (fail) fail(); W12Open(bid); } });
}
static BOOL W12ClockPaused(int kind) { uint64_t v = W12NGet(W12_N_CLK); return (int)((v >> 44) & 7) == kind && !((v >> 43) & 1) && (v & ((1ULL << 41) - 1)) > 50; }
// kind: island kind 1 = timer, 2 = stopwatch
static void W12ClockToggle(int kind, NSDate *timerFire) {
    uint64_t old = W12NGet(W12_N_CLK); int ck = kind == 2 ? 1 : 2;
    BOOL run = !W12ClockPaused(ck); double ms = (double)(old & ((1ULL << 41) - 1)), now = W12NowMs();
    if (run) {
        if (ck == 1) W12ClkPublish(1, NO, now - ms);
        else W12ClkPublish(2, NO, timerFire ? timerFire.timeIntervalSinceNow * 1000.0 : ms - now);
    } else W12ClkPublish(ck, YES, ck == 1 ? now - ms : now + ms);
    W12Send(W12_N_CCMD, ck == 1 ? 1 : 3, @"com.apple.mobiletimer", ^{ W12NSet(W12_N_CLK, old); });
}
static void W12ClockCancel(int kind) {
    uint64_t old = W12NGet(W12_N_CLK);
    W12ClkPublish(0, NO, 0);
    W12Send(W12_N_CCMD, kind == 2 ? 2 : 4, @"com.apple.mobiletimer", ^{ W12NSet(W12_N_CLK, old); });
}

// MARK: call
static id W12ActiveCall(void) {
    id cc = W12Call(NSClassFromString(@"TUCallCenter"), @selector(sharedInstance));
    NSArray *calls = W12Call(cc, @selector(currentCalls));
    return [calls isKindOfClass:[NSArray class]] ? calls.firstObject : nil;
}
static BOOL W12Flag(id o, NSString *sel) { SEL s = NSSelectorFromString(sel); return [o respondsToSelector:s] && ((BOOL (*)(id, SEL))objc_msgSend)(o, s); }
static NSString *W12CallBid(id c) {
    id b = W12Call(W12Call(c, NSSelectorFromString(@"provider")), @selector(bundleIdentifier));
    NSString *s = [b isKindOfClass:[NSString class]] ? b : @"";
    if ([s.lowercaseString containsString:@"facetime"]) return @"com.apple.facetime";
    if (!s.length || [s hasPrefix:@"com.apple."]) return W12Flag(c, @"isVideo") ? @"com.apple.facetime" : @"com.apple.mobilephone";
    return s;                                       // CallKit apps (Zalo, Messenger, ...)
}
static void W12CallSet(NSString *sel, BOOL on) {
    id c = W12ActiveCall(); SEL s = NSSelectorFromString(sel);
    if ([c respondsToSelector:s]) ((void (*)(id, SEL, BOOL))objc_msgSend)(c, s, on); else W12_LOG(@"island: call has no %@", sel);
}
static void W12ToggleMic(void) { W12CallSet(@"setUplinkMuted:", !W12Flag(W12ActiveCall(), @"isUplinkMuted")); }
static BOOL W12ToggleCam(void) {                    // NO = this call has no video switch here
    id c = W12ActiveCall();
    if (!W12Flag(c, @"isVideo") || ![c respondsToSelector:NSSelectorFromString(@"setIsSendingVideo:")]) return NO;
    W12CallSet(@"setIsSendingVideo:", !W12Flag(c, @"isSendingVideo")); return YES;
}
static void W12DrawToggle(UIView *b, BOOL mic, BOOL off) {
    for (CALayer *l in [b.layer.sublayers copy]) [l removeFromSuperlayer];
    UIColor *fg = off ? [UIColor blackColor] : [UIColor whiteColor];
    b.backgroundColor = off ? [UIColor whiteColor] : [UIColor colorWithWhite:0.17 alpha:1];
    CALayer *g;
    if (mic) g = W12MicLayer(fg);
    else {
        CAShapeLayer *v = [CAShapeLayer layer]; v.fillColor = fg.CGColor; v.frame = CGRectMake(0, 0, 22, 22);
        UIBezierPath *p = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(0.5, 5, 14, 12) cornerRadius:2.6];
        [p moveToPoint:CGPointMake(16, 9.5)]; [p addLineToPoint:CGPointMake(21.5, 6)]; [p addLineToPoint:CGPointMake(21.5, 16)]; [p addLineToPoint:CGPointMake(16, 12.5)]; [p closePath];
        v.path = p.CGPath; g = v;
    }
    g.position = CGPointMake(b.bounds.size.width / 2, b.bounds.size.height / 2); [b.layer addSublayer:g];
    if (off) {
        CAShapeLayer *s = [CAShapeLayer layer]; s.strokeColor = fg.CGColor; s.lineWidth = 2.4; s.lineCap = kCALineCapRound; s.frame = CGRectMake(0, 0, 22, 22);
        UIBezierPath *p = [UIBezierPath bezierPath]; [p moveToPoint:CGPointMake(2, 1)]; [p addLineToPoint:CGPointMake(20, 21)]; s.path = p.CGPath;
        s.position = g.position; [b.layer addSublayer:s];
    }
}

// MARK: in-app agents (Clock, Voice Memos, Maps)
static NSString *W12CtlText(UIView *v, int d) {
    if ([v isKindOfClass:[UIButton class]] && ((UIButton *)v).currentTitle.length) return ((UIButton *)v).currentTitle;
    if ([v isKindOfClass:[UILabel class]]) return ((UILabel *)v).text;
    if (v.accessibilityLabel.length) return v.accessibilityLabel;
    if (d < 4) for (UIView *s in v.subviews) { NSString *t = W12CtlText(s, d + 1); if (t.length) return t; }
    return nil;
}
static void W12Controls(UIView *v, NSMutableArray *out, int d) {
    if (v.hidden || v.alpha < 0.05 || d > 16) return;
    if ([v isKindOfClass:[UIControl class]]) [out addObject:v];
    for (UIView *s in v.subviews) W12Controls(s, out, d + 1);
}
static NSArray *W12AllControls(void) {
    NSMutableArray *a = [NSMutableArray array];
    for (UIWindow *w in [UIApplication sharedApplication].windows) W12Controls(w, a, 0);
    return a;
}
static BOOL W12Is(UIView *c, NSArray *names) {
    NSString *t = [[W12CtlText(c, 0) lowercaseString] stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    return t && [names containsObject:t];
}
static UIControl *W12Find(NSArray *controls, NSArray *names) { for (UIControl *c in controls) if (W12Is(c, names)) return c; return nil; }
static void W12Tap(UIControl *c) { [c sendActionsForControlEvents:UIControlEventTouchUpInside]; }
static void W12Ack(void) { static uint64_t n; W12NSet(W12_N_ACK, (uint64_t)(W12NowMs()) * 16 + (++n & 15)); }

#define W12_T_START  @[@"bắt đầu", @"start"]
#define W12_T_STOP   @[@"dừng", @"stop"]
#define W12_T_PAUSE  @[@"tạm dừng", @"pause"]
#define W12_T_RESUME @[@"tiếp tục", @"resume"]
#define W12_T_CANCEL @[@"hủy", @"huỷ", @"cancel"]
#define W12_T_RESET  @[@"đặt lại", @"reset"]

static __weak UIControl *gSwMain, *gSwSide, *gTmMain, *gTmCancel;
static void W12ClockAgentScan(UILabel *bigSw, UILabel *bigTm) {
    NSArray *cs = W12AllControls();
    uint64_t v = W12NGet(W12_N_CLK); int ck = (int)((v >> 44) & 7); BOOL run = (v >> 43) & 1;
    if (bigSw) {
        UIControl *m = W12Find(cs, [W12_T_START arrayByAddingObjectsFromArray:W12_T_STOP]), *s = W12Find(cs, [W12_T_RESET arrayByAddingObjectsFromArray:@[@"vòng", @"lap"]]);
        if (m) gSwMain = m; if (s) gSwSide = s;
        BOOL f; double e = W12ParseClock(bigSw.text, &f);
        if (ck == 1 && !run && e < 0.05) W12ClkPublish(0, NO, 0);
    } else {
        UIControl *m = W12Find(cs, [[W12_T_PAUSE arrayByAddingObjectsFromArray:W12_T_RESUME] arrayByAddingObjectsFromArray:W12_T_START]), *x = W12Find(cs, W12_T_CANCEL);
        if (x) { if (m) gTmMain = m; gTmCancel = x; }
        if (ck == 2 && !run && x && !x.enabled) W12ClkPublish(0, NO, 0);      // cancelled inside the app
    }
}
static void W12ClockAgentInit(void) {
    static int tok;
    notify_register_dispatch(W12_N_CCMD, &tok, dispatch_get_main_queue(), ^(int t) {
        uint64_t code = 0; notify_get_state(t, &code);
        UIControl *m = code <= 2 ? gSwMain : gTmMain;
        if (code == 1 && m) { W12Tap(m); W12Ack(); }
        else if (code == 2 && m) {
            if (W12Is(m, W12_T_STOP)) W12Tap(m);
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.25 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{ if (gSwSide) W12Tap(gSwSide); });
            W12Ack();
        } else if (code == 3 && m) { W12Tap(m); W12Ack(); }
        else if (code == 4 && gTmCancel) { W12Tap(gTmCancel); W12Ack(); }
    });
}

static void W12MemoAgentInit(void) {
    static int tok;
    static double startMs, elapsedMs; static int state;
    void (^scan)(void) = ^{
        NSArray *cs = W12AllControls();
        BOOL done = W12Find(cs, @[@"xong", @"done"]) != nil;
        BOOL pausing = W12Find(cs, W12_T_PAUSE) != nil, resuming = W12Find(cs, W12_T_RESUME) != nil;
        BOOL stopRec = W12Find(cs, @[@"dừng ghi âm", @"stop recording", @"dừng ghi", @"stop"]) != nil;
        int s = state;
        if (done && resuming) s = 2; else if ((done && pausing) || stopRec) s = 1; else if (!done && !stopRec) s = 0;
        double now = W12NowMs();
        if (s == state) return;
        if (s == 1) startMs = now - (state == 2 ? elapsedMs : 0);
        if (s == 2) elapsedMs = state == 1 ? now - startMs : 0;
        state = s;
        W12NSet(W12_N_MEMO, ((uint64_t)s << 44) | (uint64_t)(s == 1 ? startMs : (s == 2 ? elapsedMs : 0)));
    };
    NSTimer *t = [NSTimer timerWithTimeInterval:0.4 repeats:YES block:^(NSTimer *x) { @try { scan(); } @catch (NSException *e) { } }];
    [[NSRunLoop mainRunLoop] addTimer:t forMode:NSRunLoopCommonModes];
    notify_register_dispatch(W12_N_MCMD, &tok, dispatch_get_main_queue(), ^(int tk) {
        uint64_t code = 0; notify_get_state(tk, &code);
        NSArray *cs = W12AllControls();
        UIControl *c = W12Find(cs, code == 2 ? @[@"xong", @"done"] : (state == 2 ? W12_T_RESUME : W12_T_PAUSE));
        if (c) { W12Tap(c); W12Ack(); scan(); }
    });
}

// Maps: experimental. Reads the guidance banner: distance + instruction, only while an "End" button exists.
// state = direction (3 bits at 40) | distance in tenths (20 bits) | unit (2 bits at 20), 0 = not navigating
static void W12MapsAgentInit(void) {
    static BOOL nav; static CFTimeInterval seenEnd;
    NSTimer *t = [NSTimer timerWithTimeInterval:1.0 repeats:YES block:^(NSTimer *x) {
        @try {
            if ([UIApplication sharedApplication].applicationState == UIApplicationStateBackground && !nav) return;
            static NSRegularExpression *re;
            if (!re) re = [NSRegularExpression regularExpressionWithPattern:@"^\\s*(\\d+(?:[.,]\\d+)?)\\s*(m|km|ft|mi|dặm)\\s*$" options:NSRegularExpressionCaseInsensitive error:nil];
            if (W12Find(W12AllControls(), @[@"kết thúc", @"end", @"end route", @"kết thúc lộ trình"])) seenEnd = CACurrentMediaTime();
            NSMutableArray *ls = [NSMutableArray array];
            for (UIWindow *w in [UIApplication sharedApplication].windows) W12ClkLabels(w, ls, 0);
            UILabel *dist = nil; NSTextCheckingResult *dm = nil;
            for (UILabel *l in ls) {
                NSTextCheckingResult *m = [re firstMatchInString:l.text options:0 range:NSMakeRange(0, l.text.length)];
                if (m && [l convertRect:l.bounds toView:nil].origin.y < 220 && (!dist || l.font.pointSize > dist.font.pointSize)) { dist = l; dm = m; }
            }
            BOOL ended = [UIApplication sharedApplication].applicationState == UIApplicationStateActive && CACurrentMediaTime() - seenEnd > 15;
            if (!dist || ended) { if (nav) { nav = NO; W12NSet(W12_N_MAPS, 0); } return; }
            if (!seenEnd) return;
            NSString *ins = @"";
            for (UILabel *l in ls) if (l != dist && [l isDescendantOfView:dist.superview]) ins = [ins stringByAppendingFormat:@" %@", l.text.lowercaseString];
            int dir = 1;                                                    // 1 straight, 2 left, 3 right, 4 U-turn
            if ([ins containsString:@"quay đầu"] || [ins containsString:@"u-turn"]) dir = 4;
            else if ([ins containsString:@"trái"] || [ins containsString:@"left"]) dir = 2;
            else if ([ins containsString:@"phải"] || [ins containsString:@"right"]) dir = 3;
            double val = [[[dist.text substringWithRange:[dm rangeAtIndex:1]] stringByReplacingOccurrencesOfString:@"," withString:@"."] doubleValue];
            NSString *u = [dist.text substringWithRange:[dm rangeAtIndex:2]].lowercaseString;
            int ui = [u isEqualToString:@"m"] ? 0 : ([u isEqualToString:@"km"] ? 1 : ([u isEqualToString:@"ft"] ? 2 : 3));
            nav = YES;
            W12NSet(W12_N_MAPS, ((uint64_t)dir << 40) | ((uint64_t)llround(val * 10) << 2) | (uint64_t)ui);
        } @catch (NSException *e) { }
    }];
    [[NSRunLoop mainRunLoop] addTimer:t forMode:NSRunLoopCommonModes];
}

// MARK: screen recording: stop (iOS itself saves the movie to Photos)
static void W12StopRecording(void) {
    dlopen("/System/Library/Frameworks/ReplayKit.framework/ReplayKit", RTLD_LAZY);
    id r = W12Call(NSClassFromString(@"RPScreenRecorder"), @selector(sharedRecorder));
    BOOL sent = NO;
    for (NSString *n in @[@"stopSystemRecording:", @"stopSystemRecordingWithHandler:"]) {
        SEL s = NSSelectorFromString(n);
        if ([r respondsToSelector:s]) { ((void (*)(id, SEL, id))objc_msgSend)(r, s, ^(NSError *e) { if (e) W12_LOG(@"island: stop recording error %@", e); }); sent = YES; break; }
    }
    // still recording afterwards: write the method names to the log so the right one can be picked
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        if (sent && ![UIScreen mainScreen].isCaptured) return;
        unsigned n = 0; Method *m = class_copyMethodList(object_getClass(r), &n);
        NSMutableString *o = [NSMutableString stringWithFormat:@"island: stop recording failed (sent=%d), %@:", sent, object_getClass(r)];
        for (unsigned i = 0; i < n; i++) [o appendFormat:@" %@", NSStringFromSelector(method_getName(m[i]))];
        free(m); W12_LOG(@"%@", o);
    });
}
