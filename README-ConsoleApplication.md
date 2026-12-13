# PresentMon Console Application

The standalone console collects ETW events directly through PresentData and computes frame metrics using CommonUtilities. It can also analyze saved ETL files. It runs independently of the GUI and the PresentMon service.

After [installing the MSIX](IntelPresentMon/PMInstaller/README.md), run `fluent-presentmon-console.exe --help` in PowerShell.

## Trace sessions

**Change from Intel PresentMon.** This fork packages the console as `fluent-presentmon-console.exe` and changes the service session from `PMService` to `FluentPMService`. Both consoles still default to `PresentMon`. Use a distinct `--session_name` for each simultaneous capture. Both `--stop_existing_session` and `--terminate_existing_session` can stop another capture with the same session name.

Live collection requires elevation or membership in Performance Log Users. See [access troubleshooting](README.md#user-access-denied).

## Command line options

| Capture Target Options         |     |
| ------------------------------ | --- |
| `--process_name name`          | Only record processes with the specified exe name.  This argument can be repeated to capture multiple processes. |
| `--exclude name`               | Do not record processes with the specified exe name.  This argument can be repeated to exclude multiple processes. |
| `--process_id id`              | Only record the process with the specified process ID. |
| `--etl_file path`              | Analyze an ETW trace log file instead of the actively running processes. |

| Output Options                 |     |
| ------------------------------ | --- |
| `--output_file path`           | Write CSV output to the specified path. |
| `--output_stdout`              | Write CSV output to STDOUT. |
| `--multi_csv`                  | Create a separate CSV file for each captured process. |
| `--no_csv`                     | Do not create any output CSV file. |
| `--no_console_stats`           | Do not display active swap chains and frame statistics in the console. |
| `--qpc_time`                   | Output the CPU start time as a performance counter value. |
| `--qpc_time_ms`                | Output the CPU start time as a performance counter value converted to milliseconds. |
| `--date_time`                  | Output the CPU start time as a date and time with nanosecond precision. |
| `--exclude_dropped`            | Exclude frames that were not displayed to the screen from the CSV output. |
| `--v1_metrics`                 | Output a CSV using PresentMon 1.x metrics. |
| `--v2_metrics`                 | Output a CSV using PresentMon 2.x metrics. |
| `--write_display_metadata`     | Write VidPnSourceId, LayerIndex, and PresentId columns to CSV output. |

| Recording Options              |     |
| ------------------------------ | --- |
| `--hotkey key`                 | Use the specified key press to start and stop recording.  'key' is of the form MODIFIER+KEY, e.g., "ALT+SHIFT+F11". |
| `--delay seconds`              | Wait for specified amount of time before starting to record.  If using --hotkey, the delay occurs each time the recording key is pressed. |
| `--timed seconds`              | Stop recording after the specified amount of time. |
| `--scroll_indicator`           | Enable scroll lock while recording. |
| `--track_gpu_video`            | Track the video encode/decode portion of GPU work separately from other engines. |
| `--no_track_display`           | Disable display tracking.  Requires --no_track_gpu.  Do not combine with --track_pc_latency. |
| `--no_track_input`             | Do not track keyboard/mouse clicks impacting each frame. |
| `--no_track_gpu`               | Do not track the duration of GPU work in each frame. |

| Execution Options              |     |
| ------------------------------ | --- |
| `--session_name name`          | Use the specified session name instead of the default "PresentMon".  This can be used to start multiple captures at the same time, as long as each is using a distinct, case-insensitive name. |
| `--stop_existing_session`      | If a trace session with the same name is already running, stop the existing session before starting a new session. |
| `--terminate_existing_session` | If a trace session with the same name is already running, stop the existing session then exit. |
| `--restart_as_admin`           | If not running with elevated privilege, restart and request to be run as administrator. |
| `--terminate_on_proc_exit`     | Terminate PresentMon when all the target processes have exited. |
| `--terminate_after_timed`      | When using --timed, terminate PresentMon after the timed capture completes. |

| Beta Options                   |     |
| ------------------------------ | --- |
| `--track_frame_type`           | Track the type of each displayed frame; requires application and/or driver instrumentation using Intel-PresentMon provider. |
| `--track_hw_measurements`      | Receive hardware measurement events.  Their values are discarded and do not appear in CSV output. |
| `--track_app_timing`           | Track app times for each displayed frame; requires application and/or driver instrumentation using Intel-PresentMon provider. |
| `--track_hybrid_present`       | Tracks if the present is a hybrid present and is performing a cross adapter copy. |
| `--track_pc_latency`           | Track PC latency using application PC Latency events.  Requires display tracking. |
| `--set_circular_buffer_size count` | Set the present event buffer size to a power of two.  Use zero for the default of 2048. |

## Comma-separated value (CSV) file output

### CSV file names

By default, PresentMon creates a CSV file named "PresentMon-\<Time>.csv", where "\<Time>" is the
creation time in ISO 8601 format.  To specify your own output location, use the `--output_file PATH`
command line argument.

If `--multi_csv` is used, then one CSV is created for each process captured and
`-<ProcessName>-<ProcessId>` is appended before the extension. If the name is unknown, only `-<ProcessId>` is appended.

If `--hotkey` is used, then one CSV is created for each time recording is started and "-\<Index>" is
appended to the file name.

### CSV columns

Each row describes one frame. Durations and latencies are in milliseconds. In the current format, the following options select the Present call and CPU start timestamps.

| Option | Present call | CPU start | Units |
| --- | --- | --- | --- |
| Default | `TimeInMs` | `CPUStartTimeInMs` | Milliseconds since trace start |
| `--qpc_time` | `TimeInQPC` | `CPUStartQPC` | Performance counter ticks |
| `--qpc_time_ms` | `TimeInSeconds` | `CPUStartQPCTimeInMs` | Present time is in **milliseconds** since trace start despite the header. CPU start is the performance counter converted to milliseconds. |
| `--date_time` | `TimeInDateTime` | `CPUStartDateTime` | Local date and time with nine fractional digits |

Other columns in the current format include the following. Some require the options listed below.

| Column Header          | Description |
| ---------------------- | ----------- |
| *Application*          | The name of the process that generated the frame. |
| *ProcessID*            | The process ID of the process that generated the frame. |
| *SwapChainAddress*     | The address of the swap chain used to present the frame. |
| *PresentRuntime*       | The API used to present the frame. |
| *SyncInterval*         | The sync interval provided by the application when presenting the frame. Note: this value may be modified later by the driver, e.g., based on control panel overrides. |
| *PresentFlags*         | The present flags provided by the application when presenting the frame. |
| *VidPnSourceId*        | The display source identifier associated with the reported present. |
| *LayerIndex*           | The display layer index associated with the reported present. |
| *AllowsTearing*        | 1 if partial frames might be displayed on the screen, or 0 if only full frames are displayed. |
| *PresentMode*          | The presentation mode used by the system for this frame.  See the table below for more details. |
| *FrameType*            | Whether the frame was rendered by the application or generated by a driver/SDK. |
| *HybridPresent*        | Whether presentation involved a cross-adapter copy. |
| *MsCPUBusy*            | How long the CPU spent working on this frame before presenting it. |
| *MsCPUWait*            | How long the CPU spent waiting before starting the next frame. |
| *MsGPULatency*         | How long it took from the start of this frame until the GPU started working on it. |
| *MsGPUTime*            | Elapsed GPU time for this frame including both busy and wait time. |
| *MsGPUBusy*            | How long the GPU was actively working on this frame (i.e., the time during which at least one GPU engine is executing work from the target process). |
| *MsGPUWait*            | How long the GPU was idle while working on this frame. |
| *MsVideoBusy*          | How long the GPU video encode/decode engines were actively working on this frame. |
| *MsAnimationError*     | The difference between the previous frame's CPU delta and display delta. |
| *AnimationTime*        | The time the CPU started animation work on this frame. |
| *MsClickToPhotonLatency* | How long it took from the earliest mouse click that contributed to this frame until this frame was displayed. |
| *MsAllInputToPhotonLatency* | How long it took from the earliest keyboard or mouse interaction that contributed to this frame until this frame was displayed. |
| *MsInstrumentedLatency* | How long it took from the instrumented start of this frame until the frame was displayed on the screen. |
| *MsBetweenPresents*    | The time between this Present() call and the previous one, in milliseconds. |
| *MsInPresentAPI*       | The time spent inside the Present() call, in milliseconds. |
| *MsBetweenDisplayChange* | How long the previous frame was displayed before this Present() was displayed, in milliseconds. |
| *MsUntilDisplayed*     | The time between the Present() call and when the frame was displayed, in milliseconds. |
| *MsRenderPresentLatency* | The time between the Present() call and when GPU work for this frame completed, in milliseconds. |
| *MsBetweenSimulationStart* | The time between the start of simulation processing of the previous frame and this one, in milliseconds. |
| *MsPCLatency*          | Time between PC receiving input and frame being sent to the display, in milliseconds. |
| *MsBetweenAppStart*    | How long it took from the start of this frame until the CPU started working on the next frame, in milliseconds. |
| *MsFlipDelay*          | Delay added to when the Present() was displayed. |
| *PresentId*            | The present identifier for the VidPnSourceId and LayerIndex pair. |

In the current CSV format, the following options control which columns appear.

**Avoid combining `--no_track_gpu --no_track_display --track_pc_latency`.** The writer omits the `MsPCLatency` header but still writes its value or `NA`. Every field after it shifts by one column. Keep display tracking enabled when collecting PC latency.

| Command line option  | Enabled metrics | Disabled metrics |
| -------------------- | --------------- | ---------------- |
| `--track_frame_type` | *FrameType*     | |
| `--track_gpu_video` | *MsVideoBusy* (requires GPU tracking) | |
| `--track_hybrid_present` | *HybridPresent* | |
| `--track_app_timing` | *MsInstrumentedLatency* | |
| `--track_pc_latency` | *MsPCLatency* (requires display tracking) | |
| `--write_display_time` | *DisplayTimeAbs* (milliseconds since trace start, or NA) | |
| `--write_frame_id` | *FrameId*, plus *AppFrameId* with `--track_app_timing` and *PCLFrameId* with `--track_pc_latency` | |
| `--write_display_metadata` | *VidPnSourceId<br>LayerIndex<br>PresentId* | |
| `--no_track_gpu` | | *MsGPULatency<br>MsGPUTime<br>MsGPUBusy<br>MsGPUWait<br>MsVideoBusy* |
| `--no_track_input` | | *MsAllInputToPhotonLatency<br>MsClickToPhotonLatency* |
| `--no_track_display` (requires `--no_track_gpu`) | | *AllowsTearing<br>PresentMode<br>MsBetweenDisplayChange<br>MsUntilDisplayed<br>MsPCLatency<br>MsAnimationError<br>AnimationTime<br>MsFlipDelay* |
| `--v1_metrics`       |                 | Most of the above metrics.  See a [1.x README.md](https://github.com/GameTechDev/PresentMon/blob/v1.9.2/README.md#csv-columns) for details on Presentmon 1.x metrics. |
| `--v2_metrics`       |                 | Most of the above metrics.  See a [2.x README.md](https://github.com/GameTechDev/PresentMon/blob/v2.3.0/README-ConsoleApplication.md#csv-columns) for details on Presentmon 2.x metrics. |

### Diagnostic options

The parser also accepts options omitted from `--help`. The table above describes `--write_display_time` and `--write_frame_id`. The other internal switches are `--disable_offline_backpressure` for offline playback, `--track_etw_status` for ETW status tracking, and `--debug_verbose_trace` in builds with `PRESENTMON_ENABLE_DEBUG_TRACE`. These switches do not guarantee extra columns in the current CSV format.

### Present modes

Unknown or unmapped modes appear as `Other`. The named modes are listed below.

| PresentMode                           | Description |
| ------------------------------------- | ----------- |
| Hardware: Legacy Flip                 | Indicates the app took ownership of the screen, and is swapping the displayed surface every frame. |
| Hardware: Legacy Copy to front buffer | Indicates the app took ownership of the screen, and is copying new contents to an already-on-screen surface every frame. |
| Hardware: Independent Flip            | Indicates the app does not have ownership of the screen, but is still swapping the displayed surface every frame. |
| Composed: Flip                        | Indicates the app is windowed, is using ["flip model" swapchains](https://docs.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model), and is sharing its surfaces with DWM to be composed. |
| Hardware Composed: Independent Flip   | Indicates the app is using ["flip model" swapchains](https://docs.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model), and has been granted a hardware overlay plane. |
| Composed: Copy with GPU GDI           | Indicates the app is windowed, and is copying contents into a surface that's shared with GDI. |
| Composed: Copy with CPU GDI           | Indicates the app is windowed, and is copying contents into a dedicated DirectX window surface. GDI contents are stored separately, and are composed together with DX contents by the DWM. |

For more information on the performance implications of these, see:

- https://www.youtube.com/watch?v=E3wTajGZOsA
- https://software.intel.com/content/www/us/en/develop/articles/sample-application-for-direct3d-12-flip-model-swap-chains.html
