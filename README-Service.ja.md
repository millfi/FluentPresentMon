# PresentMon Service

**PresentMon Service** は、**PresentMon Analysis ライブラリ** の ETW フレームデータと、GPU 温度や消費電力などのハードウェアテレメトリ計測値を集約します。この情報は **PresentMon API** を通じてクライアントアプリケーションに公開されます。たとえば [PresentMon Capture Application](README-CaptureApplication.ja.md) は *PresentMon Service* のクライアントです。アプリケーションは PresentMon SDK を使用して PresentMon API 経由でサービスと通信する必要があります。

![Architecture](IntelPresentMon/docs/images/PresentMonServiceArchitecture.PNG)

![PresentMon2_Sequence_Diagram](IntelPresentMon/docs/images/PresentMonService_Sequence_Diagram.png)

# PresentMon SDK

## はじめに

**Intel PresentMon からの変更点。** Fluent PresentMon の MSIX には常に `SDK` サブディレクトリ内に SDK が含まれています。インストールされているバージョンの場所を確認するには、PowerShell で以下を実行します。

```powershell
$sdk = Join-Path (Get-AppxPackage -Name Fluent.PresentMon).InstallLocation "SDK"
Get-ChildItem -LiteralPath $sdk
```

`PresentMonAPI.h` をインクルードし、`PresentMonAPI2Loader.lib` にリンクし、クライアントとともに `PresentMonAPI2Loader.dll` を配置してください。ローダーは Windows が管理するインストール済みの `FluentPresentMonService` の登録情報 (`ImagePath`) から `PresentMonAPI2.dll` を検出し、非パッケージ化状態で実行している場合は隣接する DLL にフォールバックします。API を直接ロードするクライアントは、パッケージルートにある `PresentMonService.exe` の隣の DLL を使用してください。別途配布された API DLL はインストール済みサービスと互換性がない可能性があります。

サービスは LocalSystem として実行され、既定の ETW セッションは `FluentPMService` です (Intel 版は `PMService`)。[スタンドアロンコンソール](README-ConsoleApplication.ja.md#トレースセッション) は独自のセッションを開始します。

## 診断

すべての PresentMonAPI 関数は、成功または失敗を示し、失敗の原因の手がかりとなる列挙型 `PM_STATUS` を返します。より詳細な診断メッセージについては、`PresentMonAPI2` プロジェクトディレクトリにある `PresentMonDiagnostics.h` を参照してください。
