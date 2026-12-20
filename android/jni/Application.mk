# Application.mk — ndk-build configuration for Bullet Survival

APP_PLATFORM := android-21
APP_ABI := arm64-v8a armeabi-v7a
APP_STL := c++_static
APP_OPTIM := release
APP_CFLAGS := -DPLATFORM_ANDROID -DGRAPHICS_API_OPENGL_ES2
