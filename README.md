# SkyLyrics — Spotify/Lyrics Overlay for Minecraft Bedrock (Android)

<div align="center">

![SkyLyrics Logo](icon.png)

**Display Spotify lyrics as an overlay in Minecraft Bedrock Edition on Android via LeviLauncher**

[![License: Apache 2.0](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)
[![Android](https://img.shields.io/badge/Android-9.0%2B-green?logo=android)](https://www.android.com/)
[![Architecture](https://img.shields.io/badge/Arch-ARM64%20%7C%20ARM32-orange)](https://developer.android.com/ndk/abis)

</div>

---

## Features

- 🎵 **Real-time Spotify lyrics** — Display synchronized lyrics from your Spotify playback
- 🎨 **Fully customizable overlay** — Position, scale, colors, background, animation
- 🔐 **Secure Spotify OAuth** — PKCE authorization code flow, tokens stored locally
- 📱 **Native Android mod** — Built with Preloader SDK for LeviLauncher
- ⚙️ **In-game Mod Menu** — Configure everything without leaving Minecraft
- 🔄 **Multiple lyrics sources** — Spotify (official), lrclib.net (community), fallback search
- 🔔 **Toast notifications** — Track changes, connection status, errors

---

## Prerequisites

### For Building
- **Android Studio** (or command-line tools) with:
  - Android SDK Platform **API 28** (Android 9.0)
  - **NDK 28.2.13676358** (or compatible)
- **CMake 3.22+**, **Ninja**
- **JDK 21+** (for config generator)
- **Git**, **PowerShell 7** (Windows) or **Bash** (Linux/macOS)

### For Running
- Android device with **ARM64 (v8a)** or **ARM32 (v7a)**
- **Android 9.0+**
- **Minecraft Bedrock 1.21+** from Google Play (licensed)
- **LeviLauncher for Android** installed

---

## Quick Start (Using Pre-built Release)

1. Download latest `.levipack` from [Releases](https://github.com/thevoidvo-lab/Wop/releases)
2. Copy to your phone's **Download** folder
3. Open **LeviLauncher** → **Mods** → **Add Mod** → select the `.levipack`
4. Enable **SkyLyrics** in the mod list
5. Open **Mod Menu** → **SkyLyrics** → Enter your **Spotify Client ID** & **Client Secret**
6. Tap **Connect to Spotify** → copy the URL → open in browser → authorize
7. Copy the callback URL (`skylyrics://callback?code=...`) back to the mod
8. Play music on Spotify → launch Minecraft → enjoy lyrics!

---

## Building from Source

### 1. Clone & Setup

```bash
git clone https://github.com/thevoidvo-lab/Wop.git
cd Wop
```

### 2. Configure Android SDK/NDK

**Windows (PowerShell):**
```powershell
$env:ANDROID_HOME = "C:/Users/<you>/AppData/Local/Android/Sdk"
```

**Linux/macOS (Bash):**
```bash
export ANDROID_HOME="$HOME/Android/Sdk"
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/28.2.13676358"
```

### 3. Build

**Windows:**
```powershell
.\scripts\package.ps1 -Abi arm64-v8a
```

**Linux/macOS:**
```bash
chmod +x scripts/package.sh
./scripts/package.sh arm64-v8a
```

Output: `build-arm64-v8a/sky_lyrics-0.1.0-arm64-v8a.levipack`

### 4. Build for Both Architectures

```powershell
.\scripts\package.ps1 -Abi all
# or
./scripts/package.sh all
```

---

## Spotify Developer Setup

1. Go to [Spotify Developer Dashboard](https://developer.spotify.com/dashboard/)
2. Create a new App
3. Set **Redirect URI** to: `skylyrics://callback`
4. Copy **Client ID** and **Client Secret** into SkyLyrics Mod Menu

> **Important:** Keep your Client Secret private! Never share it or commit it to public repos.

---

## Configuration

All settings are accessible via **LeviLauncher → Mods → SkyLyrics → Mod Menu**:

| Setting | Description |
|---------|-------------|
| **Enabled** | Master toggle |
| **Client ID / Secret** | Spotify App credentials |
| **Connect to Spotify** | Start OAuth flow |
| **Show Lyrics** | Toggle overlay |
| **Horizontal/Vertical Position** | 0.0–1.0 screen coordinates |
| **Text Scale** | Size multiplier (0.5–3.0) |
| **Max Lines** | Visible lines at once (1–10) |
| **Text/Highlight/Background Color** | ARGB color pickers |
| **Show Background** | Semi-transparent backdrop |
| **Scroll Animation** | Smooth line transitions |
| **Update Interval** | Track check frequency (3–30s) |
| **Auto Reconnect** | Refresh tokens automatically |
| **Show Notifications** | Toast messages |
| **Disconnect Spotify** | Clear auth tokens |

---

## Architecture

```
sky_lyrics/
├── CMakeLists.txt          # Build configuration
├── manifest.json.in        # Mod manifest template
├── icon.png                # Mod icon
├── README.md               # This file
├── LICENSE                 # Apache License 2.0
├── scripts/
│   ├── package.ps1         # Windows build script
│   └── package.sh          # Linux/macOS build script
├── src/
│   ├── main.cpp            # Entry point (PL_REGISTER_MOD)
│   ├── config_generator.cpp# Host tool for config.json/schema
│   └── mod/
│       ├── Config.h/.cpp       # Typed config + schema
│       ├── SkyLyricsMod.h/.cpp # Main mod class (lifecycle, Mod Menu, worker)
│       ├── LyricsFetcher.h/.cpp# Multi-source lyrics fetching
│       ├── LyricsOverlay.h/.cpp# Render hook + text layout
│       ├── JniMediaSession.h/.cpp# JNI bridge for Android media
│       ├── TcpServer.h/.cpp   # TCP server for app communication
│       └── HttpClient.h/.cpp   # HTTPS client (cpp-httplib + OpenSSL)
├── config/
│   ├── config.json         # Default config (generated)
│   └── config.schema.json  # JSON Schema for Mod Menu (generated)
└── .github/workflows/build.yml # CI/CD
```

---

## Troubleshooting

| Issue | Solution |
|-------|----------|
| "Not authenticated" | Check Client ID/Secret, re-run Connect flow |
| Lyrics not syncing | Try different source (lrclib), check track has synced lyrics |
| Overlay not showing | Verify `display.enabled`, check render hook installed |
| Build fails: NDK not found | Set `ANDROID_NDK_HOME` or `ANDROID_HOME` |
| Token refresh fails | Disconnect & reconnect in Mod Menu |
| "No track playing" | Start playback on Spotify app first |

---

## License

Apache License 2.0 — see [LICENSE](LICENSE)

---

## Credits

- **LeviMC** — LeviLauncher & Preloader SDK
- **LiteLDev** — preloader-android, mod template
- **Spotify** — Web API
- **lrclib.net** — Community lyrics database
- **cpp-httplib** — HTTP client
- **nlohmann/json**, **fmt**, **magic_enum**, **Boost.PFR** — C++ libraries

---

## Support

- **Issues**: [GitHub Issues](https://github.com/thevoidvo-lab/Wop/issues)
- **LeviLauncher Docs**: https://levimc.org/LeviLauncher/
- **Modding Guide**: https://levimc.org/tutorials/develop/first-android-mod/

---

<div align="center">
Made with ❤️ for the Minecraft Bedrock modding community
</div>