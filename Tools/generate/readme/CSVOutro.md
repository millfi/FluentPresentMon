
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
