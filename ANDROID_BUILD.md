# Building Out on Parole (.apk)

## Option A: Free Cloud Build via GitHub Actions (No Local SDK Needed)
1. Create a new repository on GitHub and upload/push the contents of this folder.
2. Open the **Actions** tab → **Build Android APK** (it runs automatically on push, or click **Run workflow**).
3. Download **`OutOnParole-android-debug`** from the workflow **Artifacts** section.

## Option B: Local Build from CMD or PowerShell (Windows)
1. Install **Java 17+**, **Git**, **Python 3** (with `numpy`), **Gradle**, and **Android SDK** (with **NDK** and **CMake 3.22.1**).
2. Open **PowerShell** or **CMD** in this folder and run:
   - PowerShell: `.\build-apk.ps1`
   - CMD: `build-apk.bat`
3. Output APK: `dist\OutOnParole-android-debug.apk` (pass `-Release` for a release build).
