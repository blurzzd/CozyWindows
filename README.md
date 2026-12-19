# CozyWindows

A native Windows desktop overlay with snow you can pick up, a rather territorial yeti, a nightly snowplough, and weather that can follow a city. This independent implementation uses the supplied 39-second recording, the requested behavior, and the [public CozyMac showcase](https://cozymac.app/) as visual references.

![Winter Toys rendered by the in-app drawing code](docs/winter.png)

## Run

Open **dist\x64\CozyWindows.exe** on a Windows PC with an Intel or AMD processor, or **dist\arm64\CozyWindows.exe** on Windows on Arm. Each executable includes the artwork and the C++ runtime. The target minimum is Windows 10 version 1903. Only x64 has been run here.

The first window opens without activating itself. Click the cabin in the Windows notification area, including its overflow menu, for the compact menu. Click its heading to return to Home. Either mouse button opens the menu. Closing the panel leaves effects running. Choose **Quit CozyWindows** to exit. You can also launch a second copy to reopen Home.

- **Alt + drag** along a drift to gather snow. Release over a ledge. Drop two more balls on top to make a snowman. Drag it gently to move it or flick it apart. Tap the yeti three times to send it up its rope.
- **Winter Toys** includes a one-click snowman demo, manual plough run, pointer-driven plough, snowball fight, fire, lights, Santa, ice, burial, icicles and drawing. With Snowblower enabled, hold **Shift** and sweep. While frozen, move the pointer to scrape, then double-click to thaw.
- **Esc** puts away interactive tools and clears an active rescue. **Ctrl + Alt + W** pauses or resumes effects. **Ctrl + Alt + P** sends the plough. Change the pause key or disable both shortcuts in Settings.
- **Tab**, arrow keys, **Enter**, **Space**, and **Esc** navigate the panel. Left and right adjust a focused slider. The panel exposes named controls through MSAA and uses a standard Windows text field for city names.
- Snow grows deeper during inactivity. After ten minutes of idle snowfall, a snow day covers the display. Input starts a five-lane rescue. The scheduled plough defaults to 22:00 local time. Click the hour and minute buttons to adjust it in five-minute steps.
- **Focus** mutes the sound and calms movement. Keep Awake runs until toggled off or the app quits. System notification state, supported Windows focus sessions, Remote Desktop, foreground full-screen apps, battery saver and reduced motion affect automatic behavior.
- **Weather** uses a manual choice by default. Choose a city to request the first matching place from [Open-Meteo geocoding](https://open-meteo.com/en/docs/geocoding-api) and its [current weather](https://open-meteo.com/en/docs). It refreshes every 20 minutes. The city name and rounded coordinates go to Open-Meteo only when enabled. Selecting a manual scene stops following. Leaves, petals, fireflies and meteors are seasonal manual effects.
- **Follow the beat** reads the peak meter for the default output device. Audio samples are neither recorded nor sent anywhere. The volume envelope drives lights. It does not analyze a song's tempo.
- **Christmas folders** writes Windows folder icon metadata only after you click Decorate. It handles direct folders under your own Desktop. Restore originals before moving a decorated folder elsewhere or removing the app. A conflict leaves the user's changes and backup intact.
- **Wallpapers** includes ten official gallery previews at their actual published sizes. For a licensed high-resolution copy, place a JPEG named exactly like the scene under %APPDATA%\CozyWindows\Wallpapers, for example Cabin Light.jpg. The browser labels the local file and uses it when you click **Set as wallpaper**. The thumbnail remains the embedded preview. Choose all displays, span, or a particular display. Setting the wallpaper changes Windows personalization until you change it again.

## Data and removal

Portable settings live in %APPDATA%\CozyWindows\preferences.ini. Art contains materialized ICO and wallpaper resources. Backups contains the original folder metadata and the last applied version, indexed by folder identity. The app skips linked folders and refuses to overwrite an externally edited desktop.ini during restoration. If a folder moved outside Desktop, return it there before restoring. Do not remove the Art or Backups directories while folder themes are applied.

For portable startup, Settings writes an optional CozyWindows entry under the current user's Run key. The packaged build opens Windows Startup Apps to manage the registered task. Packaged Windows storage can redirect app data. To remove the portable version, restore icons, disable startup, quit, and remove the executable. Preferences remain available for reuse.

## Build from source

Use PowerShell 7, an x64 Visual Studio 2022 or newer Build Tools installation with Desktop development with C++, a recent C++20 MSVC toolset and Windows SDK 10.0.26100 including C++/WinRT and packaging tools. Add the MSVC ARM64 cross compiler and libraries for Arm builds. The project is a single translation unit with modules in src. No network download, Rust, Node or .NET desktop runtime is required to run it.

~~~powershell
Set-Location E:\chrismas
.\scripts\build.ps1 -Arch x64 -Test -Msix
.\scripts\build.ps1 -Arch arm64 -Msix
~~~

The build script locates Visual Studio using vswhere, creates native resources from assets, compiles with /MT, and optionally validates the package with MakeAppx. The output directories are dist\x64, dist\arm64 and dist. A build with -Msix creates unsigned packages unless COZY_SIGN_THUMBPRINT is set to an available code signing certificate whose subject matches the manifest publisher. Change package\AppxManifest.xml to your publisher identity for distribution. A release certificate and entitlement provider are separate deployment inputs.

For local package testing only, after building both architectures run **.\scripts\sign-development.ps1** once. It signs both packages using a temporary self-signed development key, exports its public certificate and removes its private key file. The script makes no system trust changes. Each invocation generates a new identity. Windows must already trust the signer to install a package. The standalone EXE is the simplest way to evaluate this build.

## Verification

Run the following from the project directory. Self-test writes a report and PNG proofs under build. Smoke and idle tests briefly show snow and a small green marker on each actual display, with sound, startup, settings writes and tray registration disabled. The drag test moves a temporary Settings window and verifies its snow position throughout the move. The weather test deliberately queries Budapest. None of these commands applies a wallpaper or personal folder theme.

~~~powershell
foreach ($mode in '--self-test','--drag-test','--smoke','--idle-test','--weather-test') {
  $p = Start-Process -FilePath "$PWD\dist\x64\CozyWindows.exe" -ArgumentList $mode -WindowStyle Hidden -PassThru -Wait
  if ($p.ExitCode) { throw "$mode failed with code $($p.ExitCode)" }
}
Get-Content build\tests.txt,build\drag.txt,build\smoke.txt,build\idle.txt,build\weather.txt
~~~

See [the manual checks](docs/CHECKLIST.md) and [the asset guide](docs/ASSETS.md). The preview above is a controlled scene painted by the native renderer with effects combined for inspection. It does not show a user's desktop.

## Release status

Treat this build as a working preview. The clip was filmed externally and has a music track. The original sprite rigs, isolated effects audio, source physics and ten full-resolution wallpapers were unavailable. Timing, sound design and interactions are independently implemented. The shortcuts, top hat and red scarf follow the written specification where it differs from the green snowman outfit in the footage. The license provider currently returns an unlocked local entitlement.

Pixel-level agreement, Arm runtime behavior, installation on a clean Windows 10 system, long-duration battery life, exclusive full-screen games, screen readers and third-party capture apps need device testing. The full-screen and focus rules use the states Windows exposes. Capture exclusion depends on the capture method. The system audio response uses peak levels. The release also needs distribution rights for the included public art, a trusted signer and a review of the weather provider's deployment terms.

