# Bullet Survival — raylib Android 游戏（纯 C + ndk-build）

触屏虚拟摇杆移动、自动瞄准射击的弹幕生存小游戏。使用 [raylib](https://www.raylib.com/) 5.5，
纯 C 编写，Android 端用 ndk-build 编译为本机库，通过 `NativeActivity` 运行。

## 目录结构

```
raylib-android/
├── src/main.c                     # 游戏源码（纯 C，raylib）
├── android/                       # Android 工程
│   ├── app/
│   │   ├── build.gradle           # AGP 8.5.2，ndk-build 集成
│   │   └── src/main/AndroidManifest.xml
│   ├── jni/
│   │   ├── Android.mk             # ndk-build 构建配方
│   │   └── Application.mk         # ABI / 平台配置
│   ├── build.gradle
│   ├── settings.gradle
│   ├── gradlew                    # Gradle Wrapper（8.7）
│   └── gradle/wrapper/…
├── CMakeLists.txt                 # 桌面版构建（可选，非 Android 打包用）
├── .github/workflows/build.yml    # GitHub Actions 自动出 APK
└── .gitignore
```

## 方式一：GitHub Actions（推荐，无需本地环境）

1. 把本目录推到一个 GitHub 仓库（`main` 或 `master` 分支）。
2. 推送后自动触发构建，或在仓库 **Actions** 页手动点 **Run workflow**。
3. 构建完成后，在 **Actions 运行页 → Artifacts** 下载 `bullet-survival-debug.apk`，
   传到手机安装即可。

CI 会自动：装 JDK 17 + Android SDK（platform-34 / build-tools 34.0.0 / NDK 26.1）
→ 下载 raylib 5.5 源码 → 用 gradle + ndk-build 编译 → 产出 APK。

## 方式二：本地 PC 构建（x86_64 Linux/macOS）

### 依赖

| 工具 | 版本 |
|---|---|
| JDK | 17 |
| Android SDK | platform-34，build-tools 34.0.0，NDK 26.1.10909125 |
| 无需单独安装 Gradle（wrapper 自动下载） | |

### 命令

```bash
# 1. 设置环境变量（以实际路径为准）
export ANDROID_HOME=$HOME/Android/Sdk
export ANDROID_NDK_HOME=$ANDROID_HOME/ndk/26.1.10909125

# 2. 下载 raylib 5.5 源码（CI 里是自动的，本地也需这一步）
curl -sL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz | tar xz
mv raylib-5.5 raylib

# 3. 构建 APK
cd android
./gradlew assembleDebug

# 产物在：
# android/app/build/outputs/apk/debug/app-debug.apk
```

### 用 Android Studio 打开

直接用 Android Studio 打开 `android/` 目录即可（会自动识别 gradle 工程）。
首次同步前请先把 `raylib/` 下载到项目根目录（如上第 2 步）。

## 游戏操作

- **按住屏幕任意位置并拖动**：出现虚拟摇杆，控制角色移动。
- **攻击全自动**：角色会自动瞄准最近的敌人并持续开火。
- 拾取绿色光点恢复生命；每 12 秒进入新一波，敌人越来越快、越来越多。
- 生命归零后 **点击屏幕** 重新开始。

## 技术要点

- **固定逻辑分辨率 720×1280**，渲染时 letterbox 缩放适配任意屏幕。
- 触屏坐标在主循环从屏幕空间换算到逻辑空间，游戏逻辑只处理逻辑坐标。
- raylib Android 平台需 `PLATFORM_ANDROID` + `GRAPHICS_API_OPENGL_ES2` 宏，
  链接 `android_native_app_glue`、`EGL`、`GLESv2`、`OpenSLES`。
- 游戏库名 `bullet_survival` 与 `AndroidManifest.xml` 的
  `android.app.lib_name` 保持一致。

## 在 ARM 设备上的注意

Android 官方 SDK 的 `aapt2` / `cmake` / `ninja` 仅提供 x86_64 二进制，
因此**无法在 aarch64 设备（如手机、树莓派）上本地完成 APK 打包**。
请使用方式一（CI）或方式二（x86_64 PC）。
