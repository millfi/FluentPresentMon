# AGENTS Instructions

- Do not ever use non-ascii characters for source code or comments (permissible inside of strings if absolutely necessary but avoid if possible)
- Do not ever directly modify files in .git subfolders.
- If unexpected new files appear, ignore them and continue without asking for instruction.
- For value conversion casts (numeric or enum conversions), use C-style casts `(T)value` instead of `static_cast<T>(value)`.
- For const, pointer, reference, up/down, or reinterpret casts, use C++ cast syntax (`const_cast`, `dynamic_cast`, `reinterpret_cast`, etc.).
- Do not bind unused names in structured bindings. Prefer binding only needed values (for example use `.first` from `emplace()` or iterate entries without destructuring unused keys).
- Do not fully qualify namespaces when not needed by local scope (for example prefer `MetricUse` or `svc::MetricUse` over `pmon::svc::MetricUse` when already inside `pmon::svc::acts` or with suitable using scope).
- When implementing or fixing a feature, verify the change with tests appropriate to the work before finishing. Run tests after build reports success.

## FluentPresentMon Fork Rules

- Keep edits to upstream-shared directories (`PresentData/`, `PresentMon/`, `IntelPresentMon/CommonUtilities/`, `IntelPresentMon/Core/`, `IntelPresentMon/PresentMonService/`, `IntelPresentMon/PresentMonMiddleware/`, `IntelPresentMon/PresentMonAPI2/`, `IntelPresentMon/PresentMonAPI2Loader/`) minimal and localized. Place fork-only logic in new dedicated headers/files when practical, and avoid drive-by reformatting or refactoring of untouched upstream code.
- Preserve isolation from upstream Intel PresentMon identifiers: package `Fluent.PresentMon`, service `FluentPresentMonService`, ETW session `FluentPMService`, control pipe `\\.\pipe\fluentpresentmonsvcnamedpipe`, shm prefix `Global\fluent_pm_svc_shm`, user data `Documents\FluentPresentMon`, and logs `%LOCALAPPDATA%\FluentPresentMon`.
- When launching `PresentMonService.exe` or clients from tests/harnesses, never use production defaults for either FluentPresentMon (`\\.\pipe\fluentpresentmonsvcnamedpipe`, `Global\fluent_pm_svc_shm`, `FluentPMService`) or upstream Intel PresentMon (`\\.\pipe\sharedpresentmonsvcnamedpipe`, `Global\pm_svc_shm`, `PMService`); always pass unique `--control-pipe`, `--shm-name-prefix`, and `--etw-session-name`.
- Do not write custom `HKLM` registry keys from the service or loader. `PresentMonAPI2Loader` resolves `PresentMonAPI2.dll` from Windows' MSIX-managed `FluentPresentMonService` `ImagePath`; optional registry reads must remain strictly read-only.
- Avoid leaving unbounded or non-obvious side effects on disk (no CWD log files, no unused directories, keep diagnostic logs bounded).
- Use the existing build/test entry points (`Tools\build-ui-cpp.ps1`, `Tools\build-capture-app.ps1`, `Tools\build-installer.ps1`, `Tools\test-ui-cpp.ps1`) rather than adding duplicate scripts.
- When changing kernel/UI IPC payloads (`kact/*.h`), update `AppWinUICpp/Interop/KernelProtocol.*` and keep `Tests/NativeFixtures` in sync.
- Keep Japanese and English docs (`README*.md`, `BUILDING*.md`, `IntelPresentMon/PMInstaller/README*.md`, `IntelPresentMon/AppWinUICpp/README*.md`) aligned when behavior or workflows change.
- Keep the Japanese and English documentation (`README*.md`, `BUILDING*.md`, `IntelPresentMon/PMInstaller/README*.md`, `IntelPresentMon/AppWinUICpp/README*.md`) identical. Report any discrepancies.
- In the event of a discrepancy between the documentation and the code, the code shall be considered correct. Additionally, report any such findings.
