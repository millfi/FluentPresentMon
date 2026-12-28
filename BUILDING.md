# Building PresentMon

## Install Build Tool Dependencies

- Visual Studio 2026 18.7 or newer with Desktop development with C++, Windows SDK 10.0.26100, and C++ test tools. The native WinUI package references require this toolchain; the current validated installation is Visual Studio 2026 18.9.

- Windows App SDK build prerequisites are restored through the native project's PackageReference entries.

- [vcpkg](https://github.com/microsoft/vcpkg)

- [CMake](https://cmake.org)

- [winapp CLI](https://github.com/microsoft/WinAppCli) (`winget install Microsoft.winappcli --source winget`) and the x64 retail VCLibs Desktop framework (for MSIX packaging).

### Building only PresentData or the console

Both `PresentData\PresentData.vcxproj` and `PresentMon\ConsoleApplication.sln` build CommonUtilities. Enable vcpkg MSBuild integration and restore the repository manifest (`vcpkg.json`) for `x64-windows-static`, including Boost and cereal. Build Release or Debug for x64. You can skip WinUI restore, test data, packaging tools and signing for these targets.

## Install Source Dependencies

Run the repository bootstrap script:

```powershell
> cd PresentMonRepoDir
> .\bootstrap.ps1
```

The bootstrap script:

- Pulls the pinned auxiliary test data.
- Restores NuGet packages for the unpackaged native WinUI 3 application.

Use `-SkipAuxiliaryData` when the ETL regression data is not needed. See [auxiliary test data](Tests/auxdata.md) for the full regression fixtures.

The capture application uses WinUI 3. Its bundled presets and blocklist are in `IntelPresentMon\AppWinUICpp\Assets`; the native kernel stages these assets alongside the executable.

## Building PresentMon

To build and test the capture components before packaging, run:

```powershell
> .\Tools\build-capture-app.ps1 -Configuration Debug -RunNativeTests
```

This discovers Visual Studio and its bundled vcpkg (or uses `VCPKG_ROOT`), restores the pinned native dependencies and the native WinUI package references, builds the WinUI application, capture kernel, service, and middleware, then builds and runs the native unit tests. Dependency build files stay under `build\vcpkg-cache` and `vcpkg_installed`; vcpkg may also use its standard user registry and binary caches. Use `-SkipRestore` on subsequent builds. `-VisualStudioPath`, `-VcpkgRoot`, and `-PlatformToolset` select explicit tool installations. The native UI requires the v145 toolset from Visual Studio 2026. No global vcpkg integration is required by this script.

`-RunNativeTests` also builds `PresentMonAPI2Tests` and runs the
`UiProcessGuardTests` class plus `RealtimeTrackProcessTest`. The UI guards
verify foregrounding an existing minimized UI, replacing an existing UI, and
the corresponding concurrent-launch cases. The realtime test requires the
staged service and a PresentBench frame source. Broader service and API
integration scenarios in that project are not selected by the capture helper.
It then builds and runs the native overlay smoke host. That host starts
PresentBench and a staged `--svc-as-child` kernel with generated control-pipe,
shared-memory, ETW, UI-mutex, log, and UI-data names. It pushes the Basic
preset and requires a visible kernel-owned overlay for five seconds without
touching installed-service state or user preferences.

**Change from Intel PresentMon.** This fork distributes a Windows 11 x64 MSIX. The installer helper builds unsigned native outputs, updates the kernel manifest in the package layout and uses the supplied PFX to sign the kernel and package. For a signed development build, run the following commands with `winapp` CLI installed.

```powershell
> winapp cert generate --manifest IntelPresentMon\PMInstaller\Package.appxmanifest --output build\devcert.pfx
> winapp cert install build\devcert.pfx   # run once as Administrator
> .\Tools\build-installer.ps1 -CertPath build\devcert.pfx
```

To build and validate a local unsigned Release MSIX without certificate setup, run:

```powershell
> .\Tools\build-installer.ps1 -UnsignedRelease
```

The helper builds the capture application, console and SDK loader, then builds an isolated framework-dependent UI and packages/validates the MSIX via `winapp` CLI. `build\Release\MSIX\latest-package.txt` points to the most recent successful package. Use `-SkipRestore` after restore, `-SkipBuild` to repackage existing Release outputs, and `-RunNativeTests` for the capture tests. On Windows 11, the unsigned package uses the Windows unsigned publisher namespace and can be installed for local testing with `Add-AppxPackage -AllowUnsigned` from an administrator PowerShell; its package identity is intentionally different from a signed build. See [MSIX deployment](IntelPresentMon/PMInstaller/README.md) for signing, offline installation, and size accounting.

The installer uses Microsoft-signed Windows App SDK and VCLibs framework packages shared with other MSIX apps. DirectML and ONNX Runtime are not in the PresentMon package; they remain in Microsoft's standard framework. `Dependencies\x64` provides the original signed dependencies for offline installation.

When building native solution projects directly, configure vcpkg MSBuild integration. `Reflector` is a native refresh tool for the checked-in reflection header. Use `Tools\build-installer.ps1` for the MSIX distribution.

Restore the native WinUI project first with `bootstrap.ps1`. Normal UI builds remain unpackaged and self-contained under `build\Debug\ui` or `build\Release\ui`. The complete development `ui` directory must stay next to `PresentMon.exe`. MSIX builds use `/p:PresentMonMsix=true`, separate intermediates and `build\Release\msix-ui`; these binaries require package registration and the declared frameworks. Neither deployment requires .NET. Overlay shaders, presets and blocklists are staged by `KernelProcess`.

To iterate on the UI alone:

```powershell
> .\Tools\build-ui-cpp.ps1 -Configuration Debug
```

Pass `-RunTests` to `build-ui-cpp.ps1` to run native core and protocol checks, backdrop smoke, and shell smoke checks. When directly building `KernelProcess.vcxproj`, `/p:SkipNativeGuiBuild=true` skips its WinUI build dependency. Use this only when the UI output is already staged or when testing headless commands.

## Run the Debug build without installing it

You can test the GUI alongside an installed copy of Fluent PresentMon. The Debug build stores its settings in `build\Debug\PreviewData` and runs the service temporarily as a child process.

After building the Debug capture application, open PowerShell as administrator in the repository root and run the following commands.

```powershell
$id = "FpmPreview" + [guid]::NewGuid().ToString('N').Substring(0,10)

New-Item -ItemType Directory -Force .\build\Debug\PreviewData\logs | Out-Null

Start-Process -Verb RunAs `
    -FilePath "$PWD\build\Debug\PresentMon.exe" `
    -WorkingDirectory "$PWD\build\Debug" `
    -ArgumentList @(
        "--svc-as-child"
        "--control-pipe \\.\pipe\$id"
        "--shm-name-prefix Global\$id"
        "--etw-session-name $id"
        "--ui-mutex-name $id"
        "--ui-data-directory `"$PWD\build\Debug\PreviewData`""
        "--log-folder `"$PWD\build\Debug\PreviewData\logs`""
        "--middleware-dll-path `"$PWD\build\Debug\PresentMonAPI2.dll`""
    )
```

## Install and run the MSIX

For a signed MSIX, open Windows PowerShell 5.1 as administrator in the folder containing the package listed in `build\Release\MSIX\latest-package.txt` and run the installer.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1
```

Windows registers `FluentPresentMonService` when installing the MSIX and removes it when uninstalling the package. See [update and removal instructions](IntelPresentMon/PMInstaller/README.md). From a regular PowerShell prompt, check service status, launch the GUI or display CLI help.

```powershell
Get-Service FluentPresentMonService
fluent-presentmon.exe
fluent-presentmon-console.exe --help
```

## Troubleshooting

- If you are seeing vcpkg errors when updating to a new version of PresentMon (e.g., "error: while checking out baseline from commit...") then try updating your vcpkg checkout.

- Make sure vcpkg is using the same Visual Studio installation as the solution build. If needed, set `VCPKG_VISUAL_STUDIO_PATH` before running vcpkg.


- If `PresentMon.exe` reports "A referral was returned from the server", check the signature and trusted installation location of the uiAccess kernel. For a self-signed MSIX, verify that the target machine trusts the package signing certificate.

- Add the development user to the Performance Log Users group to run from the IDE, run tests, etc. without launching the IDE as administrator.
