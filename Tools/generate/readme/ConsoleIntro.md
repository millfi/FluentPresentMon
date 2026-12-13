# PresentMon Console Application

The standalone console collects ETW events directly through PresentData and computes frame metrics using CommonUtilities. It can also analyze saved ETL files. It runs independently of the GUI and the PresentMon service.

After [installing the MSIX](IntelPresentMon/PMInstaller/README.md), run `fluent-presentmon-console.exe --help` in PowerShell.

## Trace sessions

**Change from Intel PresentMon.** This fork packages the console as `fluent-presentmon-console.exe` and changes the service session from `PMService` to `FluentPMService`. Both consoles still default to `PresentMon`. Use a distinct `--session_name` for each simultaneous capture. Both `--stop_existing_session` and `--terminate_existing_session` can stop another capture with the same session name.

Live collection requires elevation or membership in Performance Log Users. See [access troubleshooting](README.md#user-access-denied).
