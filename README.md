# Fluent PresentMon

Fluent PresentMon measures game FPS and frame times on Windows, displays an overlay, and records CSV data. It builds on Intel PresentMon and can also measure output FPS after external frame generation by tools such as Lossless Scaling. Such tools output generated frames to their own windows, so this fork also tracks a process covering the game.

[日本語の説明](README.ja.md) · [Build](BUILDING.md) · [Install](IntelPresentMon/PMInstaller/README.md) · [Report an issue](https://github.com/millfi/FluentPresentMon/issues)

## Changes from Intel PresentMon

This fork uses [Intel PresentMon at the common ancestor](https://github.com/GameTechDev/PresentMon/tree/f57eb474371c635ff2be620c04ca47400ca1b81a) as the comparison point for the changes described here.

- The capture application replaces Intel's CEF control panel with native WinUI 3.
- Turn on **Automatic targeting** in **Overview** to have the app reassess the target process every five seconds.
- The overlay can track a second process covering the game to estimate output rates after external frame generation. See [how the overlay selects the output](README-CaptureApplication.md#external-frame-generation).
- A Windows 11 x64 MSIX replaces the WiX installer and includes the GUI, console, service and SDK. The service uses its own ETW session. The standalone console keeps Intel's default session name.
- The capture fixes in this fork prevent missing or zero values during Lossless Scaling DXGI and Windows Graphics Capture sessions, correct an NVIDIA display timestamp offset of about 430 seconds, and skip missing display intervals in dynamic FPS statistics instead of averaging them as zero milliseconds.
- The overlay z-order also adapts to the capture method. Settings let you choose the overlay GPU priority and switch the interface between Japanese and English.

## Installation and launch

Place a signed Windows 11 x64 MSIX, `Dependencies`, and `Install.ps1` from the [releases](https://github.com/millfi/FluentPresentMon/releases) or your own build in the same folder. Follow the [MSIX installation instructions](IntelPresentMon/PMInstaller/README.md) and run the following from Windows PowerShell 5.1 as administrator. See [BUILDING.md](BUILDING.md) for building the package.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1
```

After installation, launch Fluent PresentMon from the Start menu or a normal PowerShell window.

```powershell
fluent-presentmon.exe
```

The MSIX GUI uses a LocalSystem service for collection. Live console capture requires elevation or membership in Performance Log Users. See [User access denied](#user-access-denied) for the group setup.

## Target blocklist

The target blocklist excludes listed executables from the application selector and automatic targeting. The **Target blocklist** setting on the **Capture** page enables the filter and is on by default.

To use a custom blocklist, create `%LOCALAPPDATA%\FluentPresentMon\TargetBlockList.txt` and list one executable name per line, including the `.exe` extension. The following is an example.

```text
dwm.exe
chrome.exe
```

The custom file replaces the bundled blocklist. Include every executable you want to exclude, including entries from the [bundled list](IntelPresentMon/AppWinUICpp/Assets/BlockLists/TargetBlockList.txt) that you want to keep. When the custom file is absent, the bundled list is used. Restart Fluent PresentMon after creating or editing the file. Disabling the filter allows blocked applications to appear again.

## Viewing output after external frame generation

Select the game as the target and cover it with a tool such as Lossless Scaling. The overlay can show the covering process's output FPS. The application cannot directly detect whether frame generation is enabled, so the values can also appear when only scaling is active or another application covers the game.

The application prefers DXGI output. If no DXGI swap chain has appeared after three seconds of tracking, another swap chain can qualify. It displays `-` when no valid value is available and retains the previous value for about one second across brief gaps for the same process. Turn off **FPS after frame generation** in **Overlay** settings if you do not need it. See [output selection](README-CaptureApplication.md#external-frame-generation) for details.

Search for `FG` in the custom overlay editor to select these metrics.

| Metric | Meaning |
|---|---|
| FG FPS-Presents | FPS presented by the frame generation tool |
| FG FPS-Display | FPS actually displayed on screen |
| FG FrameTime-Presents | Interval between presented frames |
| FG FrameTime-Display | Interval between displayed frames |
| FG Ms Until Displayed | Time from presentation to display |

These values combine original and generated frames.

### What cannot be measured

Lossless Scaling output does not identify generated frames separately, and the game's click latency does not include generation and display waiting time. This behavior has been tested with Lossless Scaling.

## Recording CSV data with the console

The MSIX also includes the console, which can record without an overlay or while one is visible. This example captures the game and Lossless Scaling for 60 seconds.

```powershell
fluent-presentmon-console.exe --process_name Game.exe --process_name LosslessScaling.exe --output_file log.csv --timed 60 --terminate_after_timed --session_name FluentGameCapture
```

Values displayed during capture disappear when the console exits. The recording remains in the file specified by `--output_file`.

When capturing Lossless Scaling, a mixture of `DXGI` and `Other` in `PresentRuntime` can indicate WGC capture. `Other` includes runtimes outside DXGI and D3D9, so the column alone cannot establish the capture method.

Combining `--no_track_gpu --no_track_display --track_pc_latency` adds a data value without a corresponding header. Keep display tracking enabled when recording PC latency. See the [console documentation](README-ConsoleApplication.md) for options and CSV columns.

## Settings

| Setting | Location | Effect |
|---|---|---|
| High GPU priority | Overlay | Helps the overlay update under high GPU load without changing measurement accuracy. |
| FPS after frame generation | Overlay | Displays FPS after external frame generation. |
| Display language | Other | Selects Japanese, English, or the system default. |

GPU priority applies to `PresentMon.exe`, which draws the overlay. The console does not change GPU priority.

## Components

PresentMon is a set of tools to capture and analyze the high-level performance characteristics of graphics applications on Windows.  PresentMon traces key performance metrics such as the CPU, GPU, and Display frame durations and latencies; and works across different graphics API such as DirectX, OpenGL, and Vulkan, different hardware configurations, and for both desktop and UWP applications.

This repository contains several components:

- The PresentData/ directory contains the **PresentMon Collection and Analysis library**: a library that performs the lowest-level collection and analysis of [ETW](https://msdn.microsoft.com/en-us/library/windows/desktop/bb968803%28v=vs.85%29.aspx?f=255&MSPPError=-2147217396) events.  See [PresentData/PresentMonTraceConsumer.hpp](PresentData/PresentMonTraceConsumer.hpp) for more information.

- The PresentMon/ directory contains the **PresentMon Console Application**: a standalone console application that can be used to collect CSV data from target applications.  See [README-ConsoleApplication.md](README-ConsoleApplication.md) for more information.

- The IntelPresentMon/ directory contains the **PresentMon Service**: A service that combines the ETW frame event analysis of the PresentMon Analysis library with hardware telemetry such as GPU power, temperature, and utilization collected from various vendor APIs such as NVAPI.  Applications can interact with this service to access data via the **PresentMon API**.  See [README-Service.md](README-Service.md) for more information.

- The IntelPresentMon/ directory also contains the **PresentMon Capture Application**: a user-friendly GUI application that interfaces with the PresentMon Service.  This application can display an overlay containing realtime graphs and readouts of metrics offered by the overlay editor, as well as capture per-frame CSV data.  See [README-CaptureApplication.md](README-CaptureApplication.md) for more information.

There are also several other programs that build on this functionality and/or help visualize the resulting data.  For example, see:

- [AMD OCAT](https://gpuopen.com/ocat/)
- [CapFrameX](https://capframex.com/)
- [Guru3D RTSS RivaTuner Statistics Server](https://www.guru3d.com/files-details/rtss-rivatuner-statistics-server-download.html)
- [Microsoft PIX on Windows System Monitor](https://devblogs.microsoft.com/pix/system-monitor/)
- [NVIDIA FrameView](https://www.nvidia.com/en-us/geforce/technologies/frameview/)

Use the [Fluent PresentMon releases](https://github.com/millfi/FluentPresentMon/releases) or [build from source](BUILDING.md). [Intel's releases](https://github.com/GameTechDev/PresentMon/releases) distribute the upstream application.

## Troubleshooting

See [Fluent PresentMon issues](https://github.com/millfi/FluentPresentMon/issues) for reported problems with this fork.

### User access denied

The standalone console starts its own live ETW session. Run it elevated or use an account in "Performance Log Users". The packaged GUI uses the LocalSystem service for collection. Installing the package requires elevation.

To add a user to the "Performance Log Users" user group:

1. Run `compmgmt.msc` as administrator.
2. In the "Computer Management" window, expand "System Tools", expand "Local Users and Groups", and then click "Groups".
3. Double-click "Performance Log Users", and then click "Add".
4. In the "Enter the object names to select" text box, type the name of the user account or group account that you want to add, and then click "OK".
5. Sign out and log back in for the changes to take effect.

If the console is not run with administrator privilege, it will not have complete process information
for processes running on different user accounts or for processes that are short-lived.  Such
processes will be listed in the console and CSV as "\<unknown>", and they cannot be targeted by name
(`--process_name`).

### Analyzing OpenGL and Vulkan applications

The console reports `PresentRuntime` as `Other` for runtimes outside DXGI and D3D9. This is common for OpenGL and Vulkan. Limited instrumentation can reduce the accuracy of CPU start estimates and latency metrics that use them, including `MsGPULatency`.

### Tracking GPU work with Hardware-Accelerated GPU Scheduling enabled

Hardware-accelerated GPU scheduling can affect the timing of GPU events. Interpret GPU busy time and render completion latency with care when comparing captures across scheduling modes. The corresponding current console columns are `MsGPUBusy` and `MsRenderPresentLatency`.

### Stopping a live console capture

Use Ctrl+C to stop recording and close the trace session. See [console session names](README-ConsoleApplication.md#trace-sessions) if a session remains after a forced exit.

### Console session cannot start

A previous capture with the same session name may still exist. After checking that the capture from the example above has ended, run the following.

```powershell
fluent-presentmon-console.exe --session_name FluentGameCapture --terminate_existing_session
```

The service uses `FluentPMService`, while the console defaults to Intel's `PresentMon` session name. Both `--stop_existing_session` and `--terminate_existing_session` can stop another capture with the same name. Use a unique name for each capture.

### Lossless Scaling Capture FPS is slightly high

Overlay rendering is included in the capture. Lowering the draw rate under **Overlay** settings can reduce the difference.

## License

Copyright (C) 2017-2024 Intel Corporation

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
