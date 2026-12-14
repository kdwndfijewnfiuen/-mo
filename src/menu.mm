#import <UIKit/UIKit.h>
#include "patch.h"
#include "icon_b64.h"

static NSData *MenuIconData(void) {
  NSString *b64 = [NSString stringWithUTF8String:kMenuIconPNGBase64];
  return [[NSData alloc] initWithBase64EncodedString:b64 options:0];
}

@interface YwpModMenu : NSObject
+ (void)install;
@end

@interface YwpModPanel : UIView
@end

@implementation YwpModPanel
- (instancetype)initWithFrame:(CGRect)frame {
  self = [super initWithFrame:frame];
  if (!self) return nil;
  self.backgroundColor = [[UIColor blackColor] colorWithAlphaComponent:0.9];
  self.layer.cornerRadius = 14;
  self.clipsToBounds = YES;

  UILabel *title = [[UILabel alloc] initWithFrame:CGRectMake(12, 8, frame.size.width - 60, 28)];
  title.text = @"YWP Mod";
  title.textColor = UIColor.whiteColor;
  title.font = [UIFont systemFontOfSize:15 weight:UIFontWeightSemibold];
  [self addSubview:title];

  UIButton *closeBtn = [UIButton buttonWithType:UIButtonTypeSystem];
  closeBtn.frame = CGRectMake(frame.size.width - 44, 6, 36, 32);
  [closeBtn setTitle:@"X" forState:UIControlStateNormal];
  [closeBtn setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
  [closeBtn addTarget:self action:@selector(onClose) forControlEvents:UIControlEventTouchUpInside];
  [self addSubview:closeBtn];

  UIScrollView *scroll = [[UIScrollView alloc] initWithFrame:CGRectMake(0, 40, frame.size.width, frame.size.height - 40)];
  [self addSubview:scroll];

  struct Item { const char *key; const char *label; };
  const struct Item items[] = {
    {"speed3", "3x Speed"},
    {"onepan", "One Hit"},
    {"invincible", "Invincible"},
    {"skill", "Instant Skill"},
    {"fever", "Instant Fever"},
    {"bonus", "Bonus Ball"},
    {"nodrop", "No Yokai Drop"},
    {"straight", "Stage Straight"},
    {"result_skip", "Result Skip"},
  };
  CGFloat y = 4;
  for (size_t i = 0; i < sizeof(items)/sizeof(items[0]); i++) {
    UIView *row = [[UIView alloc] initWithFrame:CGRectMake(0, y, frame.size.width, 44)];
    UILabel *lb = [[UILabel alloc] initWithFrame:CGRectMake(14, 0, frame.size.width - 80, 44)];
    lb.text = [NSString stringWithUTF8String:items[i].label];
    lb.textColor = UIColor.whiteColor;
    lb.font = [UIFont systemFontOfSize:14];
    [row addSubview:lb];
    UISwitch *sw = [[UISwitch alloc] initWithFrame:CGRectZero];
    sw.center = CGPointMake(frame.size.width - 40, 22);
    sw.accessibilityIdentifier = [NSString stringWithUTF8String:items[i].key];
    [sw addTarget:self action:@selector(onToggle:) forControlEvents:UIControlEventValueChanged];
    [row addSubview:sw];
    [scroll addSubview:row];
    y += 44;
  }
  scroll.contentSize = CGSizeMake(frame.size.width, y + 12);
  return self;
}
- (void)onToggle:(UISwitch *)sw {
  const char *key = sw.accessibilityIdentifier.UTF8String;
  bool ok = ywp_apply_named(key, sw.isOn);
  if (!ok && sw.isOn) sw.on = NO;
}
- (void)onClose { self.hidden = YES; }
@end

@implementation YwpModMenu
+ (void)install {
  UIWindow *win = nil;
  if (@available(iOS 13.0, *)) {
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
      if (scene.activationState != UISceneActivationStateForegroundActive) continue;
      if (![scene isKindOfClass:[UIWindowScene class]]) continue;
      for (UIWindow *w in ((UIWindowScene *)scene).windows) {
        if (w.isKeyWindow) { win = w; break; }
      }
      if (!win) win = ((UIWindowScene *)scene).windows.firstObject;
      if (win) break;
    }
  }
  if (!win) {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    win = UIApplication.sharedApplication.keyWindow;
#pragma clang diagnostic pop
  }
  if (!win) return;

  ywp_patch_init();

  UIImage *icon = [UIImage imageWithData:MenuIconData()];
  UIButton *fab = [UIButton buttonWithType:UIButtonTypeCustom];
  fab.frame = CGRectMake(12, 120, 56, 56);
  fab.layer.cornerRadius = 28;
  fab.clipsToBounds = YES;
  fab.backgroundColor = [[UIColor blackColor] colorWithAlphaComponent:0.35];
  if (icon) {
    [fab setImage:icon forState:UIControlStateNormal];
    fab.imageView.contentMode = UIViewContentModeScaleAspectFill;
    fab.contentHorizontalAlignment = UIControlContentHorizontalAlignmentFill;
    fab.contentVerticalAlignment = UIControlContentVerticalAlignmentFill;
  } else {
    [fab setTitle:@"M" forState:UIControlStateNormal];
    [fab setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
  }
  fab.tag = 94002;

  YwpModPanel *panel = [[YwpModPanel alloc] initWithFrame:CGRectMake(16, 180, 280, 400)];
  panel.hidden = YES;
  panel.tag = 94001;

  [fab addTarget:self action:@selector(onFab:) forControlEvents:UIControlEventTouchUpInside];
  UIPanGestureRecognizer *pan = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(onPan:)];
  [fab addGestureRecognizer:pan];

  [win addSubview:panel];
  [win addSubview:fab];
}
+ (void)onFab:(UIButton *)sender {
  UIView *panel = [sender.superview viewWithTag:94001];
  if (panel) panel.hidden = !panel.hidden;
}
+ (void)onPan:(UIPanGestureRecognizer *)pan {
  UIView *v = pan.view;
  CGPoint t = [pan translationInView:v.superview];
  v.center = CGPointMake(v.center.x + t.x, v.center.y + t.y);
  [pan setTranslation:CGPointZero inView:v.superview];
}
@end

__attribute__((constructor))
static void ywp_mod_entry(void) {
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(4 * NSEC_PER_SEC)),
                 dispatch_get_main_queue(), ^{ [YwpModMenu install]; });
}
