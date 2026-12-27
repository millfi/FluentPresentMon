# Fluent PresentMon MSIX 配布

**Intel PresentMon からの変更点**　従来の WiX インストーラーから MSIX に移行しました。Fluent PresentMon は、Windows 11（ビルド 22000 以降）向けの x64 MSIX パッケージとしてのみ配布されます。ビルドおよび署名は [Windows App Development CLI (`winapp`)](https://github.com/microsoft/WinAppCli) を使用して行います。

## 前提条件

- Visual Studio 2026 18.7 以降（C++ によるデスクトップ開発および Windows SDK 10.0.26100 を含む）
- `winapp` CLI:
  ```powershell
  winget install Microsoft.winappcli --source winget
  ```
- x64 リテール版 `Microsoft.VCLibs.Desktop` フレームワーク（Windows SDK / Visual Studio とともにインストールされます）

## ビルドと署名

### 1. ローカル開発 / 自己署名ワークフロー

`Package.appxmanifest` に一致する自己署名開発証明書を生成し、初回のみ管理者権限の PowerShell で信頼登録します:

```powershell
winapp cert generate --manifest IntelPresentMon\PMInstaller\Package.appxmanifest --output build\devcert.pfx
# 初回のみ管理者として実行:
winapp cert install build\devcert.pfx
```

MSIX をビルド、パッケージ化、および署名します（`PresentMon.exe` では `uiAccess=true` が有効になります）:

```powershell
.\Tools\build-installer.ps1 -CertPath build\devcert.pfx
```

主なオプション:
- `-SkipRestore`: 再ビルド時に vcpkg と NuGet の復元をスキップします
- `-SkipBuild`: 再コンパイルせずに既存の `build\Release` および `build\Release\msix-ui` 出力を再パッケージ化します
- `-CertPassword <pwd>`: PFX パスワード（デフォルト: `password`、`winapp cert generate` の既定値と一致）
- `-TimestampUrl <url>`: 本番署名用に RFC 3161 タイムスタンプを付与します
- `-RunNativeTests`: パッケージ化前にネイティブのキャプチャおよびオーバーレイテストを実行します

### 2. 未署名検証ビルド

証明書なしで未署名の Release MSIX をビルドするには（`uiAccess` 無効、未署名パブリッシャー名前空間を使用）:

```powershell
.\Tools\build-installer.ps1 -UnsignedRelease
```

Windows 11 では、未署名パッケージは管理者権限の PowerShell から `Add-AppxPackage -AllowUnsigned` を実行することでローカルテスト用にインストールできます。そのパッケージ ID は署名済みビルドとは意図的に異なります。

## 出力レイアウト

各実行では `build\Release\MSIX\<guid>` 配下に新しいディレクトリが作成され、構造検証が成功した後に `build\Release\MSIX\latest-package.txt` が更新されます。

オフラインインストールには、以下をまとめて配布してください:
- `FluentPresentMon_<version>_x64.msix`
- `Dependencies\x64\`（`Microsoft.WindowsAppRuntime.2` および `Microsoft.VCLibs.140.00.UWPDesktop`）
- `Install.ps1`

`Layout\`、`ResourceInput\`、`resources.xml`、`kernel.manifest`、および `size-report.json` はビルド成果物であり、配布する必要はありません。

## 依存関係とパッケージ内容

- WinUI 3 UI（`ui\PresentMonUI.exe`）は `/p:PresentMonMsix=true` を指定してフレームワーク依存の C++/WinRT バイナリとしてビルドされます（.NET ランタイムは不要です）。
- `Microsoft.WindowsAppRuntime.2` および `Microsoft.VCLibs.140.00.UWPDesktop` は `Dependencies\x64` に外部の共有フレームワークとして配置されます。DirectML や ONNX Runtime はアプリパッケージにはコピーされません。
- ETW プロバイダーマニフェスト登録は意図的に省略されています。PresentMon は組み込みの構造体を使用してフレームおよびアプリケーションタイミングイベントをデコードするため、SCCD や別添の MSI は不要です。
- パッケージをアップグレードする場合は、`Version.props` の `PresentMonFileVersion` をインクリメントしてください。

## インストール、更新、およびアンインストール

管理者権限の **Windows PowerShell 5.1** プロンプトから `Install.ps1` を実行します:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1
```

- パッケージ化された LocalSystem サービス（`FluentPresentMonService`）を登録するため、管理者権限が必要です。
- `Install.ps1` は、既にインストール済みの互換フレームワークを再利用し、不足しているフレームワークを `Dependencies\x64` から展開します。更新時はパッケージ化サービスを停止し、MSIX をインストールした後に `FluentPresentMonService` を起動します。
- パッケージ ID（`Fluent.PresentMon`）、サービス（`FluentPresentMonService`）、パイプ、サービスの ETW セッション、共有メモリ、設定（`Documents\FluentPresentMon`）、およびログ（MSIX インストール時は `%LOCALAPPDATA%\Packages\<PackageFamilyName>\LocalState\logs`、非パッケージ実行時は `%LOCALAPPDATA%\FluentPresentMon\logs`）は、上流の Intel PresentMon から分離されています。
- `PresentMonService` は独自の `HKLM` レジストリキーを作成・書き込みしません。`PresentMonAPI2Loader.dll` は Windows が管理する `FluentPresentMonService` の登録情報（`ImagePath`）から `PresentMonAPI2.dll` を解決するため、MSIX のアンインストール時にレジストリも自動で整理されます。
- サービスのセッション名は `PMService` から `FluentPMService` に変更しました。コンソール版は Intel 版と同じ `PresentMon` が既定値です。同時に計測する場合は `--session_name` で別々の名前を指定してください。同名のセッションを停止すると、もう一方の計測が中断されることがあります。
- [SDK](../../README-Service.md#getting-started) はパッケージ内の `SDK` ディレクトリに必ず含まれます。
- MSIX の既定の書き込み仮想化は有効のままです（`unvirtualizedResources` 機能は要求しません）。パッケージ実行時のログは `%LOCALAPPDATA%\Packages\<PackageFamilyName>\LocalState\logs` に保存されるため、エクスプローラーから直接開けてアンインストール時に自動削除されます。一方、`Documents\FluentPresentMon` 内のユーザー設定やキャプチャ結果はアンインストール後も保持されます。
- アプリを削除するには、Windows の「設定」を使用するか、`Get-AppxPackage Fluent.PresentMon | Remove-AppxPackage` を実行してください。共有フレームワーク（`Microsoft.WindowsAppRuntime.2`、`Microsoft.VCLibs.140.00.UWPDesktop`）および手動で信頼登録した自己署名開発証明書はアンインストール後も残ります。

## 検証

- すべてのビルドで `Tools\test-msix-package.ps1` が自動実行され、ペイロードファイル、共有フレームワーク宣言、サービス登録、UIAccess 機能、実行エイリアス、およびフレームワークファイルのローカルコピーが含まれていないことが検証されます。
- パッケージをインストールした後、通常ユーザー権限の Windows PowerShell 5.1 プロンプトから `.\Tools\test-msix-installed.ps1` を実行すると、インストール済みサービスとオーバーレイの動作を検証できます。
