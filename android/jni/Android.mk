# Android.mk — builds libbullet_survival.so for the Bullet Survival game
# Standard raylib Android build recipe; glue sources vendored locally.

LOCAL_PATH := $(call my-dir)

# ---------------------------------------------------------------------------
# 1) android_native_app_glue — vendored static lib (avoids NDK 26 import bug)
# ---------------------------------------------------------------------------
include $(CLEAR_VARS)

LOCAL_MODULE := native_app_glue_local
LOCAL_SRC_FILES := android_native_app_glue.c
LOCAL_EXPORT_C_INCLUDES := $(LOCAL_PATH)
LOCAL_EXPORT_LDLIBS := -llog -landroid

include $(BUILD_STATIC_LIBRARY)

# ---------------------------------------------------------------------------
# 2) raylib — static library, Android platform
# ---------------------------------------------------------------------------
include $(CLEAR_VARS)

LOCAL_MODULE := raylib
LOCAL_SRC_FILES := \
    ../../raylib/src/rcore.c \
    ../../raylib/src/rshapes.c \
    ../../raylib/src/rtextures.c \
    ../../raylib/src/rtext.c \
    ../../raylib/src/rmodels.c \
    ../../raylib/src/utils.c \
    ../../raylib/src/raudio.c

LOCAL_C_INCLUDES := \
    ../../raylib/src

LOCAL_EXPORT_C_INCLUDES := ../../raylib/src

# Android platform + OpenGL ES 2.0
LOCAL_CFLAGS := -DPLATFORM_ANDROID -DGRAPHICS_API_OPENGL_ES2 -std=gnu99 -ffast-math -O3
LOCAL_CFLAGS += -Wall -Wno-missing-braces -Wno-unused-parameter

LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv2 -lOpenSLES -lm

include $(BUILD_STATIC_LIBRARY)

# ---------------------------------------------------------------------------
# 3) the game itself → libbullet_survival.so
# ---------------------------------------------------------------------------
include $(CLEAR_VARS)

LOCAL_MODULE := bullet_survival
LOCAL_SRC_FILES := ../../src/main.c

LOCAL_C_INCLUDES := \
    $(LOCAL_PATH) \
    ../../raylib/src \
    ../../src

LOCAL_CFLAGS := -DPLATFORM_ANDROID -DGRAPHICS_API_OPENGL_ES2 -std=gnu99 -O2

LOCAL_STATIC_LIBRARIES := raylib native_app_glue_local
LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv2 -lOpenSLES -lm
# Force-keep the JNI entry point exported by the glue (may be gc'd otherwise)
LOCAL_LDFLAGS := -Wl,--undefined=ANativeActivity_onCreate

include $(BUILD_SHARED_LIBRARY)
