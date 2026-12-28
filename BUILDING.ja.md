# PresentMon のビルド

## ビルドツールの依存関係のインストール

- Visual Studio 2026 18.7 以降（C++ によるデスクトップ開発、Windows SDK 10.0.26100、および C++ テストツールを含む）。ネイティブ WinUI パッケージの参照にはこのツールチェーンが必要です。現在検証済みのインストール構成は Visual Studio 2026 18.9 です。

- Windows App SDK のビルド前提条件は、ネイティブプロジェクトの PackageReference エントリを通じて復元されます。

- [vcpkg](https://github.com/microsoft/vcpkg)

- [CMake](https://cmake.org)

- [winapp CLI](https://github.com/microsoft/WinAppCli)（`winget install Microsoft.winappcli --source winget`）および x64 リテール版 VCLibs デスクトップフレームワーク（MSIX パッケージング用）。

### PresentData またはコンソール版だけをビルドする場合

`PresentData\PresentData.vcxproj` と `PresentMon\ConsoleApplication.sln` は、どちらも CommonUtilities をビルドします。vcpkg の MSBuild 統合を有効にし、リポジトリの `vcpkg.json` にある Boost、cereal などの依存関係を `x64-windows-static` 用に復元してください。x64 の Release または Debug でビルドします。WinUI の復元、テストデータ、パッケージ作成ツール、署名は省略できます。

## ソース依存関係のインストール

リポジトリのブートストラップスクリプトを実行します:

```powershell
> cd PresentMonRepoDir
> .\bootstrap.ps1
```

ブートストラップスクリプトは以下を行います:

- 固定された補助テストデータのプル。
- パッケージ化されていないネイティブ WinUI 3 アプリケーション用の NuGet パッケージの復元。

ETL リグレッションデータが不要な場合は、`-SkipAuxiliaryData` を指定してください。リグレッションフィクスチャの詳細については、[補助テストデータ](Tests/auxdata.md) を参照してください。

キャプチャアプリケーションは WinUI 3 を使用しています。同梱のプリセットとブロックリストは `IntelPresentMon\AppWinUICpp\Assets` にあり、ネイティブカーネルはこれらのアセットを実行ファイルと共にステージングします。

## PresentMon のビルド

パッケージ作成前にキャプチャ機能をビルドしてテストするには、以下を実行してください。

```powershell
> .\Tools\build-capture-app.ps1 -Configuration Debug -RunNativeTests
```

これにより、Visual Studio と同梱の vcpkg（または `VCPKG_ROOT`）が検出され、固定されたネイティブ依存関係とネイティブ WinUI パッケージ参照が復元されます。その後、WinUI アプリケーション、キャプチャカーネル、サービス、およびミドルウェアがビルドされ、ネイティブユニットテストがビルドおよび実行されます。依存関係のビルドファイルは `build\vcpkg-cache` および `vcpkg_installed` に保存されます。また、vcpkg は標準のユーザーレジストリとバイナリキャッシュを使用する場合があります。以降のビルドでは `-SkipRestore` を使用してください。`-VisualStudioPath`、`-VcpkgRoot`、および `-PlatformToolset` で、明示的なツールインストールを選択できます。ネイティブ UI には、Visual Studio 2026 の v145 ツールセットが必要です。このスクリプトでグローバルな vcpkg 統合を行う必要はありません。

`-RunNativeTests` は `PresentMonAPI2Tests` もビルドし、
`UiProcessGuardTests` クラスと `RealtimeTrackProcessTest` を実行します。UI ガードは、
最小化された既存 UI のフォアグラウンド化、既存 UI の置換、および
対応する並行起動ケースを検証します。リアルタイムテストには、
ステージング済みサービスと PresentBench フレームソースが必要です。当該プロジェクトにおけるより広範なサービスおよび API
統合シナリオは、キャプチャヘルパーでは選択されません。
その後、ネイティブオーバーレイのスモークホストをビルドして実行します。このホストは
PresentBench と、生成された control-pipe、shared-memory、ETW、UI-mutex、log、および UI-data 名を持つステージング済みの `--svc-as-child` カーネルを起動します。Basic
プリセットをプッシュし、installed-service の状態やユーザー設定を変更することなく、
5 秒間、カーネル所有の可視オーバーレイを必要とします。

**Intel PresentMon からの変更点**　このフォークでは Windows 11 x64 用の MSIX を配布します。インストーラー作成スクリプトはネイティブ部分を未署名でビルドし、パッケージ内のカーネルのマニフェストを更新します。署名付きの場合は、指定した PFX でカーネルとパッケージに署名します。開発用に署名するには `winapp` CLI で以下を実行します。

```powershell
> winapp cert generate --manifest IntelPresentMon\PMInstaller\Package.appxmanifest --output build\devcert.pfx
> winapp cert install build\devcert.pfx   # 初回のみ管理者権限で実行
> .\Tools\build-installer.ps1 -CertPath build\devcert.pfx
```

証明書のセットアップを行わずに、ローカルで署名なしの Release MSIX をビルドして検証するには、以下を実行してください：

```powershell
> .\Tools\build-installer.ps1 -UnsignedRelease
```

このヘルパーは、キャプチャアプリケーション、コンソール、および SDK ローダーをビルドし、その後、フレームワーク依存の UI をビルドして `winapp` CLI で MSIX を作成・検証します。`build\Release\MSIX\latest-package.txt` は、直近で正常にビルドされたパッケージを指します。リストア後には `-SkipRestore`、既存ビルドの再パッケージのみ行う場合は `-SkipBuild`、キャプチャテストには `-RunNativeTests` を使用してください。Windows 11 では、署名なしパッケージは Windows の署名なしパブリッシャー名前空間を使用し、管理者権限の PowerShell から `Add-AppxPackage -AllowUnsigned` を実行することでローカルテスト用にインストールできます。そのパッケージ ID は、意図的に署名済みビルドとは異なるものになっています。署名、オフラインインストール、およびサイズ計算については、[MSIX 配布](IntelPresentMon/PMInstaller/README.ja.md) を参照してください。

インストーラーは、他の MSIX アプリと共有されている Microsoft 署名済みの Windows App SDK および VCLibs フレームワークパッケージを使用します。DirectML と ONNX Runtime は PresentMon パッケージには含まれず、Microsoft の標準フレームワークに残ります。`Dependencies\x64` には、オフラインインストール用のオリジナルの署名済み依存関係が用意されています。

ネイティブソリューションプロジェクトを直接ビルドする場合は、vcpkg MSBuild 統合を設定してください。`Reflector` はチェックイン済みのリフレクションヘッダー用のネイティブリフレッシュツールです。MSIX 配布のビルドには `Tools\build-installer.ps1` を使用してください。

まず `bootstrap.ps1` を使用してネイティブ WinUI プロジェクトを復元してください。通常の UI ビルドは、`build\Debug\ui` または `build\Release\ui` 配下でパッケージ化されていない自己完結型のままとなります。開発用の完全な `ui` ディレクトリは、`PresentMon.exe` の隣に配置しておく必要があります。MSIX ビルドでは `/p:PresentMonMsix=true` を使用し、個別の中間ファイルと `build\Release\msix-ui` を利用します。これらのバイナリにはパッケージ登録と宣言済みのフレームワークが必要です。どちらのデプロイにおいても .NET は不要です。オーバーレイシェーダー、プリセット、およびブロックリストは `KernelProcess` によってステージングされます。

UI のみを反復的にビルドするには：

```powershell
> .\Tools\build-ui-cpp.ps1 -Configuration Debug
```

`build-ui-cpp.ps1` に `-RunTests` を渡すと、ネイティブコアおよびプロトコルチェック、バックドロップ・スモーク、およびシェル・スモークが実行されます。`KernelProcess.vcxproj` を直接ビルドする場合、`/p:SkipNativeGuiBuild=true` を指定すると WinUI ビルドの依存関係がスキップされます。これは、UI 出力が既にステージングされている場合や、ヘッドレスコマンドをテストする場合にのみ使用してください。
## インストールせずに起動
管理者権限で以下のように起動すると、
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
- インストール不要
- インストール版と同時起動可能
- 設定は build\Debug\PreviewData に保存
- サービスは子プロセスとして一時的に起動

となるDebug版が起動します。インストールせずにGUIの動作確認ができます。
## MSIX のインストールと実行

署名済み MSIX の場合は、`build\Release\MSIX\latest-package.txt` に記載されたパッケージのあるフォルダーで、管理者権限の Windows PowerShell 5.1 から実行します。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1
```

MSIX のインストール時に `FluentPresentMonService` が登録され、アンインストール時に登録が解除されます。手動での登録や削除は不要です。[更新とアンインストールの手順](IntelPresentMon/PMInstaller/README.ja.md)も参照してください。通常の PowerShell でサービスの状態確認、GUI の起動、CLI のヘルプ表示ができます。

```powershell
Get-Service FluentPresentMonService
fluent-presentmon.exe
fluent-presentmon-console.exe --help
```

## トラブルシューティング

- PresentMon の新バージョンに更新する際に vcpkg エラー（例：「error: while checking out baseline from commit...」）が発生する場合は、vcpkg のチェックアウトを更新してみてください。

- vcpkg がソリューションのビルドと同じ Visual Studio インストールを使用していることを確認してください。必要に応じて、vcpkg を実行する前に `VCPKG_VISUAL_STUDIO_PATH` を設定してください。


- `PresentMon.exe` で「A referral was returned from the server.」と表示された場合は、uiAccess を使うカーネルの署名とインストール先を確認してください。自己署名の MSIX では、インストール先の PC がパッケージ署名用の証明書を信頼していることも確認します。

- IDE を管理者として起動せずに IDE からの実行やテストの実行などを行うには、開発ユーザーを Performance Log Users グループに追加してください。
