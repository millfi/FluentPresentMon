# PresentMon Capture Application

The **PresentMon Capture Application** records performance data and displays a realtime overlay for games and other graphics-intensive applications. Its WinUI 3 control panel configures the native capture kernel, which uses the [PresentMon Service](README-Service.md) for telemetry and a Direct3D 11 renderer for the overlay.

```mermaid
flowchart LR
    UI[WinUI 3 control panel] <-->|Named-pipe actions and events| Kernel[Native capture kernel]
    Kernel <-->|PresentMon API| Service[PresentMon Service]
    Target[Target application] -->|ETW events| Service
    Kernel --> Overlay[Direct3D 11 overlay]
    Kernel --> CSV[Frame and summary CSV files]
```

## Changes from Intel PresentMon

This fork replaces the CEF interface with WinUI 3 and ships the application in an x64 MSIX. The control panel adds language selection and an overlay GPU priority setting. The kernel can track an external output process alongside the target game.

### External frame generation

Select the game and enable the external frame generation FPS setting. The overlay looks for a visible, uncloaked window from another process above the game that covers its entire rectangle. A topmost window excluded from screen capture takes priority. This is a heuristic. A scaler with generation disabled or an unrelated covering window can also qualify.

The kernel prefers a DXGI swap chain. If it has seen none after three seconds of tracking, it can use another swap chain. It retains a positive value for about one second across brief gaps and displays `-` when no value is available. Search for `FG` in the custom overlay editor.

| Overlay metric | What it measures in the covering process |
| --- | --- |
| FG FPS-Presents | Present calls per second |
| FG FPS-Display | Display changes per second |
| FG FrameTime-Presents | Milliseconds between Present calls |
| FG FrameTime-Display | Milliseconds between display changes |
| FG Ms Until Displayed | Milliseconds from Present to display |

The first two are the default FG readouts. These overlay metrics combine original and generated output. They cannot isolate generated frames or extend the game's input latency measurement across processes. They are absent from the default per-frame CSV.

This fork also skips zero intervals for missing display changes when accumulating dynamic display statistics. Counting those samples as zero milliseconds could inflate displayed FPS.

## Usage

After [installing the MSIX](IntelPresentMon/PMInstaller/README.md), run `fluent-presentmon.exe` to start the capture kernel and WinUI control panel.

Errors are logged by default. To include informational messages:

```text
fluent-presentmon.exe --log-level info
```

To allow tearing presents for the overlay:

```text
fluent-presentmon.exe --allow-tearing
```

## Metric and CSV Column Definitions

The table covers API metrics. The overlay editor filters out frame-only metrics, GPU Latency, Session Start QPC and Swap Chain Address. Device support also affects availability.

The CSV Column entry gives the default per-frame field name. A blank cell means the metric is omitted. Times are in milliseconds except for `CPUStartTime` and `TimeInSeconds`, which each start at zero and count seconds from their first sample. The optional `--enable-timestamp-column` flag prepends `CPUStartQPC` in performance counter ticks.

| Metric | CSV Column | Description | Compatible Query Types |
| - | - | - |:-:|
|Application|Application|Name of the executable of the process being targeted|DFS|
|Process ID|ProcessID|ID of the process being targeted|DFS|
|Swap Chain Address|SwapChainAddress|Address of the swap chain used to present, useful as a unique identifier|DF|
|GPU Vendor||Vendor name of the GPU|DFS|
|GPU Name||Device name of the GPU|DFS|
|CPU Vendor||Vendor name of the CPU|DFS|
|CPU Name||Device name of the CPU|DFS|
|CPU Start Time|CPUStartTime|CPU start time relative to the first frame, in seconds|F|
|CPU Start QPC||CPU start in performance counter ticks. Use `--enable-timestamp-column` for the optional `CPUStartQPC` column.|F|
|Session Start QPC||Performance counter timestamp of the first ETW event in the session|DFS|
|Frame Time||The total amount of time in between frames on the CPU|DF|
|CPU Busy|MsCPUBusy|How long the CPU was generating the frame in milliseconds|DF|
|CPU Wait|MsCPUWait|How long the CPU spent waiting before it could start generating the frame in milliseconds|DF|
|Displayed FPS||Rate of frame change measurable at display|D|
|Application FPS||Application frame rate derived from CPU frame time|D|
|Presented FPS||Rate of application calls to a Present() function|D|
|GPU Time|MsGPUTime|Total amount of time between when GPU started frame and when it finished in milliseconds. The GPU may not have been fully busy during this time|DF|
|GPU Busy|MsGPUBusy|How long the GPU spent working on this frame|DF|
|GPU Wait|MsGPUWait|How long the GPU spent waiting while working on this frame|DF|
|Dropped Frames||Indicates if the frame was not displayed|DF|
|Displayed Time||How long this frame was displayed on screen|DF|
|Animation Error|MsAnimationError|The difference between the previous frame's CPU delta and display delta|DF|
|Animation Time|AnimationTime|Animation start time in milliseconds|F|
|Sync Interval|SyncInterval|The application's requested interval between presents measured in vertical sync/vblank events|DF|
|Present Flags|PresentFlags|Flags used to configure the present operation|DF|
|Present Mode|PresentMode|Method used to present the frame|DF|
|Present Runtime|PresentRuntime|The graphics runtime used for the present operation (DXGI, D3D9, etc.)|DF|
|Allows Tearing|AllowsTearing|Indicates if the frame allows tearing|DF|
|Frame Type|FrameType|Whether the frame was rendered by the application or interpolated by a driver/SDK.|DF|
|GPU Latency|MsGPULatency|How long it took until GPU work for this frame started|DF|
|Display Latency||Time from the start of CPU work on this frame to its display. Until Displayed starts at the Present call.|DF|
|Click To Photon Latency|MsClickToPhotonLatency|Time between mouse click input and display|DF|
|GPU Sustained Power Limit||Sustained power limit of the GPU|DFS|
|GPU Power|GPUPower|Power consumed by the graphics adapter|DF|
|GPU Voltage|GPUVoltage|Voltage consumed by the graphics adapter|DF|
|GPU Frequency|GPUFrequency|Clock speed of the GPU cores|DF|
|GPU Temperature|GPUTemperature|Temperature of the GPU|DF|
|GPU Fan Speed|GPUFanSpeed[0] through GPUFanSpeed[3]|Rate at which a GPU cooler fan is rotating|DF|
|GPU Utilization|GPUUtilization|Amount of GPU processing capacity being used|DF|
|3D/Compute Utilization|3D/ComputeUtilization|Amount of 3D/Compute processing capacity being used|DF|
|Media Utilization|MediaUtilization|Amount of media processing capacity being used|DF|
|GPU Power Limited|GPUPowerLimited|GPU frequency is being limited because GPU is exceeding maximum power limits|DF|
|GPU Temperature Limited|GPUTemperatureLimited|GPU frequency is being limited because GPU is exceeding maximum temperature limits|DF|
|GPU Current Limited|GPUCurrentLimited|GPU frequency is being limited because GPU is exceeding maximum current limits|DF|
|GPU Voltage Limited|GPUVoltageLimited|GPU frequency is being limited because GPU is exceeding maximum voltage limits|DF|
|GPU Utilization Limited|GPUUtilizationLimited|GPU frequency is being limited due to low GPU utilization|DF|
|GPU Memory Power|GPUMemoryPower|Power consumed by the GPU memory|DF|
|GPU Memory Voltage|GPUMemoryVoltage|Voltage consumed by the GPU memory|DF|
|GPU Memory Frequency|GPUMemoryFrequency|Clock speed of the GPU memory|DF|
|GPU Memory Effective Frequency|GPUMemoryEffectiveFrequency|Effective data transfer rate GPU memory can sustain|DF|
|GPU Memory Temperature|GPUMemoryTemperature|Temperature of the GPU memory|DF|
|GPU Memory Size|GPUMemorySize|Size of the GPU memory|DFS|
|GPU Memory Size Used|GPUMemorySizeUsed|Amount of used GPU memory|DF|
|GPU Memory Utilization||Percent of GPU memory used|D|
|GPU Memory Max Bandwidth|GPUMemoryMaxBandwidth|Maximum total GPU memory bandwidth|DFS|
|GPU Memory Write Bandwidth|GPUMemoryWriteBandwidth|Measured rate of writes to GPU memory|DF|
|GPU Memory Read Bandwidth|GPUMemoryReadBandwidth|Measured rate of reads from GPU memory|DF|
|GPU Memory Power Limited|GPUMemoryPowerLimited|Memory frequency is being limited because the memory modules are exceeding the maximum power limits|DF|
|GPU Memory Temperature Limited|GPUMemoryTemperatureLimited|Memory frequency is being limited because the memory modules are exceeding the maximum temperature limits|DF|
|GPU Memory Current Limited|GPUMemoryCurrentLimited|Memory frequency is being limited because the memory modules are exceeding the maximum current limits|DF|
|GPU Memory Voltage Limited|GPUMemoryVoltageLimited|Memory frequency is being limited because the memory modules are exceeding the maximum voltage limits|DF|
|GPU Memory Utilization Limited|GPUMemoryUtilizationLimited|Memory frequency is being limited due to low memory traffic|DF|
|CPU Utilization|CPUUtilization|Amount of CPU processing capacity being used|DF|
|CPU Power Limit||Power limit of the CPU|DFS|
|CPU Power|CPUPower|Power consumed by the CPU|DF|
|CPU Temperature|CPUTemperature|Temperature of the CPU|DF|
|CPU Frequency|CPUFrequency|Clock speed of the CPU|DF|
|CPU Core Temperature||Temperature of each physical CPU core where supported|DF|
|CPU Core Utility||Amount of CPU processing utility being used per core|D|
|All Input To Photon Latency|MsAllInputToPhotonLatency|Time between any input and display|DF|
|Instrumented Latency|InstrumentedLatency|How long it took from the instrumented start of this frame until the frame was displayed on the screen|DF|
|GPU Effective Frequency||Effective clock speed of the GPU cores|DF|
|GPU Voltage Regulator Temperature||Voltage regulator temperature|DF|
|GPU Memory Effective Bandwidth||Data transfer rate that the memory modules can sustain based on current clock frequency|DF|
|GPU Overvoltage Percent||GPU overvoltage increment as a ratio of the maximum increment|DF|
|GPU Temperature Percent||GPU temperature as a ratio of the thermal margin|DF|
|GPU Power Percent||GPU power draw as a ratio of default maximum power|DF|
|GPU Fan Speed Percent||GPU fan speed as a ratio of the max speed for that fan|DF|
|GPU Card Power||Total power consumption of the graphics adapter board|DF|
|Present Start Time|TimeInSeconds|Present time relative to the first Present call, in seconds|F|
|Present Start QPC||The time the Present() call was made as a QueryPerformanceCounter() value|F|
|Between Presents|MsBetweenPresents|The time between this Present() call and the previous one, in milliseconds|F|
|In Present API|MsInPresentAPI|The time spent inside the Present() call, in milliseconds.|F|
|Between Display Change|MsBetweenDisplayChange|How long the previous frame was displayed before this Present() was displayed, in milliseconds|DF|
|Until Displayed|MsUntilDisplayed|The time between the Present() call and when the frame was displayed, in milliseconds|DF|
|Render Present Latency|MsRenderPresentLatency|The time between the Present() call and when GPU work for this frame completed, in milliseconds|F|
|Between Simulation Start|MsBetweenSimulationStart|The time between the start of simulation processing of the previous frame and this one, in milliseconds.|F|
|PC Latency|MsPCLatency|Time between PC receiving input and frame being sent to the display, in milliseconds|DF|
|Displayed Frame Time||The time between when the previous frame was displayed and this frame was, in milliseconds|D|
|Presented Frame Time||The time between this Present call and the previous one, in milliseconds|D|
|Between App Start|MsBetweenAppStart|How long it took from the start of this frame until the CPU started working on the next frame, in milliseconds.|F|
|Flip Delay|MsFlipDelay|Delay added to presentation, in milliseconds|F|
|PSO Compile Count|PSOCompileCount|Number of pipeline state object compilations started for this frame|DF|
|PSO Compile Time|MsPSOCompileTime|Sum of compilation durations in milliseconds, including overlapping work|DF|
|PSO Compile Busy Percent|PSOCompileBusyPercent|Percentage of the frame interval with at least one active compilation|DF|

**Query types** are **D** (dynamic), **F** (frame event) and **S** (static). Static values can also be requested in dynamic and frame queries with `PM_STAT_NONE`. Query support does not imply that a metric is available on every device.

## Comma-separated value (CSV) file output

### CSV file names

The control panel shows the capture directory. Each capture writes per-frame data to `pmcap-[executablename]-YYMMDD-HHMMSS.csv`. With **Summary statistics** enabled (the default), the application also writes `pmcap-[executablename]-YYMMDD-HHMMSS-stats.csv`.

### Summary statistics

FPS values are calculated from `MsBetweenPresents`. The writer converts the interval to seconds before taking its reciprocal.

| Column | Calculation |
| --- | --- |
| `Duration` | Seconds between the first and last CPU start timestamps |
| `Total Frames` | Number of frame samples |
| `Average FPS` | Reciprocal of the mean interval |
| `Minimum FPS` | Reciprocal of the longest interval |
| `1st Percentile FPS` | Reciprocal of the 99th percentile interval |
| `5th Percentile FPS` | Reciprocal of the 95th percentile interval |
| `Maximum FPS` | Reciprocal of the shortest interval |
| `AnimationErrorPerSecond` | Sum of absolute animation errors in seconds divided by duration in seconds |
| `AnimationErrorPerFrame` | Mean absolute animation error in milliseconds over valid samples |

If there are no frames, no valid animation errors, or zero duration, the current writer emits only eight values for the nine headers. Treat the animation error statistics as unavailable in that case.

## Implementation

### Z-band

[Z-bands](https://blog.adeltax.com/window-z-order-in-windows-10/)

Windows has a concept of Z-bands. These add a hierarchical layer to the idea of Z-order, such that all windows in a higher Z-band will always appear on top of windows in any lower Z-bands. By default, user application windows are created in the lowest Z-band (ZBID_DESKTOP), and certain OS elements such as the Start Menu or Xbox Game Bar exist on higher Z-bands.

There exists an undocumented WinAPI function called `CreateWindowInBand` that allows an application to create a window in a Z-band above the default one. When this function is called, the OS will perform a check to make sure the application has the required privileges. The kernel attempts this path in fullscreen mode. Debug builds disable it. The signed MSIX sets `uiAccess=true` on `PresentMon.exe`. The unsigned validation package sets it to false and omits the capability, so it cannot provide the same privileges.

#### Motivation

Our motivation to use `CreateWindowInBand` is to ensure that the performance monitoring overlay appears above the target game application, even when running in fullscreen exclusive mode.

### uiAccess

[MSDN:uiAccess](https://docs.microsoft.com/en-us/windows/security/threat-protection/security-policy-settings/user-account-control-only-elevate-uiaccess-applications-that-are-installed-in-secure-locations)

`uiAccess` is an option that is set in an executable's manifest. It enables bypassing UI restrictions and is meant mainly for accessibility applications such as IMEs that need to appear above the active application.

This ability to bypass UI restrictions means that certain precaution are taken with respect to uiAccess applications:

- The application must be cryptographically signed to protect against tampering
- The application must be run from a trusted location (such as "Program Files")

#### Issues

- There seems to be problems with spawning a uiAccess process from another (non-admin) process.
- There might be problems when a normal (non-admin) process tries to Send/PostMessage to a uiAccess process

#### uiAccess Application Special Abilities / Vulnerabilities

- Set the foreground window.
- Drive any application window by using the SendInput function.
- Use read input for all integrity levels by using low-level hooks, raw input, - GetKeyState, GetAsyncKeyState, and GetKeyboardInput.
- Set journal hooks.
- Use AttachThreadInput to attach a thread to a higher integrity input queue.

#### Observations

We have noted that an application can remain on top (even above fullscreen exclusive games) when uiAccess is set to true, even when `CreateWindowInBand` is not used. This also seems to be reported elsewhere: https://www.autohotkey.com/boards/viewtopic.php?t=75695.

#### Related Info

[MSDN:Integrity Levels](https://docs.microsoft.com/en-us/previous-versions/dotnet/articles/bb625963(v=msdn.10)?redirectedfrom=MSDN)

### WinUI 3

The control panel uses C++/WinRT and XAML with the Windows App SDK. Its native core preserves the existing preference and loadout formats and exchanges binary actions with the native kernel over a named pipe. The kernel owns telemetry, overlay rendering, CSV capture, and global hotkeys. See [the WinUI implementation guide](IntelPresentMon/AppWinUICpp/README.md) for the project layout and regression checks.
