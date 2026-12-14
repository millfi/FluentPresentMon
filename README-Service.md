# PresentMon Service

**PresentMon Service** aggregates the ETW frame data of the **PresentMon Analysis library** with hardware telemetry measurements such as GPU temperature and power.  It exposes this information to client applications via the **PresentMon API**.  e.g., the [PresentMon Capture Application](README-CaptureApplication.md) is a *PresentMon Service* client. Applications should use the PresentMon SDK to communicate with the service via the PresentMon API.

![Architecture](IntelPresentMon/docs/images/PresentMonServiceArchitecture.PNG)

![PresentMon2_Sequence_Diagram](IntelPresentMon/docs/images/PresentMonService_Sequence_Diagram.png)

# PresentMon SDK

## Getting Started

**Change from Intel PresentMon.** The Fluent PresentMon MSIX always includes the SDK in its `SDK` subdirectory. To locate it for the installed version, run the following in PowerShell.

```powershell
$sdk = Join-Path (Get-AppxPackage -Name Fluent.PresentMon).InstallLocation "SDK"
Get-ChildItem -LiteralPath $sdk
```

Include `PresentMonAPI.h`, link against `PresentMonAPI2Loader.lib` and deploy `PresentMonAPI2Loader.dll` with your client. The loader discovers `PresentMonAPI2.dll` from the installed `FluentPresentMonService` registration (`ImagePath`) managed by Windows, falling back to an adjacent DLL when running unpackaged. Clients that load the API directly should use the DLL beside `PresentMonService.exe` in the package root. A separately shipped API DLL may be incompatible with the installed service.

The service runs as LocalSystem and defaults to ETW session `FluentPMService` (Intel used `PMService`). The [standalone console](README-ConsoleApplication.md#trace-sessions) starts its own session.

## Diagnostics

All of the PresentMonAPI functions return an enum type PM_STATUS that indicates success/failure and can give a hint as to the cause of any failure. For more detailed diagnostic messages, refer to PresentMonDiagnostics.h found in the PresentMonAPI2 project directory.