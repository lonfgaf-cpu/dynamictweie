ARCHS = arm64
TARGET = iphone:clang:14.5:12.0
include $(THEOS)/makefiles/common.mk
TWEAK_NAME = DynaFake
DynaFake_FILES = DynaFake.m
DynaFake_CFLAGS = -fobjc-arc -DW12_M_DYNA -Wno-error
DynaFake_FRAMEWORKS = Foundation UIKit QuartzCore CoreGraphics
include $(THEOS_MAKE_PATH)/tweak.mk
after-install::
	install.exec "killall -9 SpringBoard MobileTimer VoiceMemos Maps || true"
