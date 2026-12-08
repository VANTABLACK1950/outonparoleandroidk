param(
    [switch]$Release
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $Root

Write-Host "=== Out on Parole - Android APK Builder ===" -ForegroundColor Cyan

# 1. Locate Android SDK
if (-not $env:ANDROID_HOME) {
    if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_HOME = $env:ANDROID_SDK_ROOT }
    elseif (Test-Path "$env:LOCALAPPDATA\Android\Sdk") { $env:ANDROID_HOME = "$env:LOCALAPPDATA\Android\Sdk" }
}
if (-not $env:ANDROID_HOME -or -not (Test-Path $env:ANDROID_HOME)) {
    throw "Android SDK not found. Install Android Studio (with NDK & CMake) or set `$env:ANDROID_HOME."
}
Write-Host "Using ANDROID_HOME: $env:ANDROID_HOME"

# 2. Fetch raylib if missing
if (-not (Test-Path "raw/raylib/src/raylib.h")) {
    Write-Host "Cloning raylib into raw/raylib..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Force -Path "raw" | Out-Null
    git clone --depth 1 https://github.com/raysan5/raylib.git raw/raylib
}

# 3. Generate build/sfx.c, build/game_icon.c, and build/assets.c
New-Item -ItemType Directory -Force -Path "build" | Out-Null
if (-not (Test-Path "build/sfx.c")) {
    Write-Host "Generating build/sfx.c..." -ForegroundColor Yellow
    python tools/pack_sfx.py
}
if (-not (Test-Path "build/game_icon.c")) {
    Write-Host "Generating build/game_icon.c..." -ForegroundColor Yellow
    python tools/icon.py assets/icon.svg build/game_icon.c
}
if (-not (Test-Path "build/assets.c")) {
    if (-not (Test-Path "outonparole.wasm")) {
        Write-Host "Downloading outonparole.wasm to extract 3D assets..." -ForegroundColor Yellow
        Invoke-WebRequest -Uri "https://outonparole-web.vercel.app/outonparole.wasm" -OutFile "outonparole.wasm"
    }
    Write-Host "Generating build/assets.c..." -ForegroundColor Yellow
    python tools/pack.py --from-web-wasm outonparole.wasm
}

# 4. Build APK via Gradle
Set-Location "$Root\android"
$task = if ($Release) { "assembleRelease" } else { "assembleDebug" }
$sub  = if ($Release) { "release" } else { "debug" }

if (Test-Path ".\gradlew.bat") {
    & .\gradlew.bat $task
} elseif (Get-Command gradle -ErrorAction SilentlyContinue) {
    gradle wrapper
    & .\gradlew.bat $task
} else {
    throw "Neither android\gradlew.bat nor global 'gradle' found. Install Gradle or open android\ once in Android Studio."
}

# 5. Copy output APK to dist/
Set-Location $Root
New-Item -ItemType Directory -Force -Path "dist" | Out-Null
$apk = Get-ChildItem "android\app\build\outputs\apk\$sub\*.apk" | Select-Object -First 1
if (-not $apk) { throw "Build finished but no APK was found." }
$outApk = "dist\OutOnParole-android-$sub.apk"
Copy-Item $apk.FullName $outApk -Force
Write-Host "`nSUCCESS! APK created at: $outApk" -ForegroundColor Green
Write-Host "Install on connected phone: adb install -r $outApk"
