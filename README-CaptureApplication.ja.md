# PresentMon Capture Application

**PresentMon Capture Application** は、ゲームやその他のグラフィックス負荷の高いアプリケーションのパフォーマンスデータを記録し、リアルタイムオーバーレイを表示します。WinUI 3 コントロールパネルがネイティブのキャプチャカーネルを構成し、カーネルはテレメトリに [PresentMon Service](README-Service.ja.md)、オーバーレイに Direct3D 11 レンダラーを使用します。

```mermaid
flowchart LR
    UI[WinUI 3 コントロールパネル] <-->|名前付きパイプのアクションとイベント| Kernel[ネイティブキャプチャカーネル]
    Kernel <-->|PresentMon API| Service[PresentMon Service]
    Target[対象アプリケーション] -->|ETW イベント| Service
    Kernel --> Overlay[Direct3D 11 オーバーレイ]
    Kernel --> CSV[フレームおよびサマリー CSV ファイル]
```

## Intel PresentMon からの変更点

このフォークでは CEF インターフェースを WinUI 3 に置き換え、x64 MSIX としてアプリケーションを配布します。コントロールパネルには言語選択とオーバーレイの GPU 優先度設定が追加されています。また、カーネルは対象ゲームと並行して外部出力プロセスを追跡できます。

### 外部フレーム生成

ゲームを選択し、外部フレーム生成 FPS 設定を有効にします。オーバーレイは、ゲームの上にありゲーム全体の矩形を覆う、別プロセスの表示中かつ非クロークのウィンドウを探します。画面キャプチャから除外された最前面ウィンドウが優先されます。これはヒューリスティックであり、フレーム生成を無効にしたスケーラーや、無関係な被覆ウィンドウも条件に一致する可能性があります。

カーネルは DXGI スワップチェーンを優先します。追跡開始から 3 秒経過しても見つからない場合は、別のスワップチェーンを使用できます。短い途切れの間は約 1 秒間正の値を保持し、値が取得できない場合は `-` を表示します。カスタムオーバーレイエディターで `FG` を検索してください。

| オーバーレイメトリクス | 被覆プロセスで計測される内容 |
| --- | --- |
| FG FPS-Presents | 1 秒あたりの Present 呼び出し回数 |
| FG FPS-Display | 1 秒あたりの表示変更回数 |
| FG FrameTime-Presents | Present 呼び出し間のミリ秒 |
| FG FrameTime-Display | 表示変更間のミリ秒 |
| FG Ms Until Displayed | Present から表示までのミリ秒 |

最初の 2 つが既定の FG 表示項目です。これらのオーバーレイメトリクスは元の出力と生成された出力を合算したものです。生成されたフレームだけを分離したり、ゲームの入力レイテンシー計測をプロセス間で拡張したりすることはできません。既定のフレーム別 CSV には含まれません。

このフォークでは、動的な表示統計を蓄積する際に、表示変更が欠落した場合の 0 インターバルもスキップします。それらのサンプルを 0 ミリ秒としてカウントすると、表示 FPS が過大に算出される恐れがあるためです。

## 使い方

[MSIX をインストール](IntelPresentMon/PMInstaller/README.ja.md) した後、`fluent-presentmon.exe` を実行してキャプチャカーネルと WinUI コントロールパネルを起動します。

既定ではエラーがログに記録されます。情報メッセージを含めるには次のようにします。

```text
fluent-presentmon.exe --log-level info
```

オーバーレイに対してテアリングを伴う Present を許可するには次のようにします。

```text
fluent-presentmon.exe --allow-tearing
```

## メトリクスと CSV 列の定義

以下の表は API メトリクスを網羅しています。オーバーレイエディターでは、フレーム専用メトリクス、GPU Latency、Session Start QPC、Swap Chain Address が除外されます。デバイスのサポート状況によっても利用可否が変わります。

「CSV 列」の欄は既定のフレーム別フィールド名を示します。空欄のメトリクスは出力されません。時間の単位はミリ秒ですが、`CPUStartTime` と `TimeInSeconds` は例外で、それぞれ最初のサンプルを 0 として秒単位でカウントします。オプションの `--enable-timestamp-column` フラグを付けると、パフォーマンスカウンターのティック単位で `CPUStartQPC` が先頭に追加されます。

| メトリクス | CSV 列 | 説明 | 対応クエリ種別 |
| - | - | - |:-:|
|Application|Application|対象プロセスの実行ファイル名|DFS|
|Process ID|ProcessID|対象プロセスの ID|DFS|
|Swap Chain Address|SwapChainAddress|Present に使用されるスワップチェーンのアドレス (一意識別子として有用)|DF|
|GPU Vendor||GPU のベンダー名|DFS|
|GPU Name||GPU のデバイス名|DFS|
|CPU Vendor||CPU のベンダー名|DFS|
|CPU Name||CPU のデバイス名|DFS|
|CPU Start Time|CPUStartTime|最初のフレームからの相対的な CPU 開始時刻 (秒)|F|
|CPU Start QPC||パフォーマンスカウンターのティック単位の CPU 開始時刻。オプションの `CPUStartQPC` 列には `--enable-timestamp-column` を使用します。|F|
|Session Start QPC||セッション内の最初の ETW イベントのパフォーマンスカウンタータイムスタンプ|DFS|
|Frame Time||CPU 上でのフレーム間の合計時間|DF|
|CPU Busy|MsCPUBusy|CPU がフレームを生成していた時間 (ミリ秒)|DF|
|CPU Wait|MsCPUWait|CPU が次のフレームを生成し始める前に待機していた時間 (ミリ秒)|DF|
|Displayed FPS||ディスプレイで計測可能なフレーム変化のレート|D|
|Application FPS||CPU フレーム時間から算出されたアプリケーションフレームレート|D|
|Presented FPS||アプリケーションによる Present() 関数の呼び出しレート|D|
|GPU Time|MsGPUTime|GPU がフレームを開始してから完了するまでの合計時間 (ミリ秒)。この間、GPU は常にビジーとは限りません|DF|
|GPU Busy|MsGPUBusy|GPU がこのフレームを処理していた時間|DF|
|GPU Wait|MsGPUWait|GPU がこのフレームの処理中に待機していた時間|DF|
|Dropped Frames||フレームが表示されなかったかどうかを示します|DF|
|Displayed Time||このフレームが画面に表示されていた時間|DF|
|Animation Error|MsAnimationError|前のフレームの CPU デルタと表示デルタの差|DF|
|Animation Time|AnimationTime|アニメーション開始時刻 (ミリ秒)|F|
|Sync Interval|SyncInterval|アプリケーションが要求した、垂直同期/vblank イベント単位の Present 間隔|DF|
|Present Flags|PresentFlags|Present 操作を構成するために使用されたフラグ|DF|
|Present Mode|PresentMode|フレームを Present するために使用された方式|DF|
|Present Runtime|PresentRuntime|Present 操作に使用されたグラフィックスランタイム (DXGI、D3D9 など)|DF|
|Allows Tearing|AllowsTearing|フレームがテアリングを許可するかどうかを示します|DF|
|Frame Type|FrameType|フレームがアプリケーションによってレンダリングされたか、ドライバー/SDK によって補間されたか。|DF|
|GPU Latency|MsGPULatency|このフレームの GPU 処理が開始されるまでにかかった時間|DF|
|Display Latency||このフレームの CPU 処理開始から表示までの時間。Until Displayed は Present 呼び出しから開始します。|DF|
|Click To Photon Latency|MsClickToPhotonLatency|マウスクリック入力から表示までの時間|DF|
|GPU Sustained Power Limit||GPU の持続電力制限|DFS|
|GPU Power|GPUPower|グラフィックスアダプターの消費電力|DF|
|GPU Voltage|GPUVoltage|グラフィックスアダプターの電圧|DF|
|GPU Frequency|GPUFrequency|GPU コアのクロック速度|DF|
|GPU Temperature|GPUTemperature|GPU の温度|DF|
|GPU Fan Speed|GPUFanSpeed[0] ～ GPUFanSpeed[3]|GPU 冷却ファンの回転速度|DF|
|GPU Utilization|GPUUtilization|使用されている GPU 処理能力の割合|DF|
|3D/Compute Utilization|3D/ComputeUtilization|使用されている 3D/Compute 処理能力の割合|DF|
|Media Utilization|MediaUtilization|使用されているメディア処理能力の割合|DF|
|GPU Power Limited|GPUPowerLimited|最大電力制限を超えているために GPU 周波数が制限されている|DF|
|GPU Temperature Limited|GPUTemperatureLimited|最大温度制限を超えているために GPU 周波数が制限されている|DF|
|GPU Current Limited|GPUCurrentLimited|最大電流制限を超えているために GPU 周波数が制限されている|DF|
|GPU Voltage Limited|GPUVoltageLimited|最大電圧制限を超えているために GPU 周波数が制限されている|DF|
|GPU Utilization Limited|GPUUtilizationLimited|GPU 使用率が低いために GPU 周波数が制限されている|DF|
|GPU Memory Power|GPUMemoryPower|GPU メモリの消費電力|DF|
|GPU Memory Voltage|GPUMemoryVoltage|GPU メモリの電圧|DF|
|GPU Memory Frequency|GPUMemoryFrequency|GPU メモリのクロック速度|DF|
|GPU Memory Effective Frequency|GPUMemoryEffectiveFrequency|GPU メモリが維持できる実効データ転送速度|DF|
|GPU Memory Temperature|GPUMemoryTemperature|GPU メモリの温度|DF|
|GPU Memory Size|GPUMemorySize|GPU メモリの容量|DFS|
|GPU Memory Size Used|GPUMemorySizeUsed|使用されている GPU メモリの量|DF|
|GPU Memory Utilization||GPU メモリ使用率 (%)|D|
|GPU Memory Max Bandwidth|GPUMemoryMaxBandwidth|GPU メモリの最大合計帯域幅|DFS|
|GPU Memory Write Bandwidth|GPUMemoryWriteBandwidth|GPU メモリへの実測書き込みレート|DF|
|GPU Memory Read Bandwidth|GPUMemoryReadBandwidth|GPU メモリからの実測読み込みレート|DF|
|GPU Memory Power Limited|GPUMemoryPowerLimited|メモリモジュールが最大電力制限を超えているためにメモリ周波数が制限されている|DF|
|GPU Memory Temperature Limited|GPUMemoryTemperatureLimited|メモリモジュールが最大温度制限を超えているためにメモリ周波数が制限されている|DF|
|GPU Memory Current Limited|GPUMemoryCurrentLimited|メモリモジュールが最大電流制限を超えているためにメモリ周波数が制限されている|DF|
|GPU Memory Voltage Limited|GPUMemoryVoltageLimited|メモリモジュールが最大電圧制限を超えているためにメモリ周波数が制限されている|DF|
|GPU Memory Utilization Limited|GPUMemoryUtilizationLimited|メモリトラフィックが低いためにメモリ周波数が制限されている|DF|
|CPU Utilization|CPUUtilization|使用されている CPU 処理能力の割合|DF|
|CPU Power Limit||CPU の電力制限|DFS|
|CPU Power|CPUPower|CPU の消費電力|DF|
|CPU Temperature|CPUTemperature|CPU の温度|DF|
|CPU Frequency|CPUFrequency|CPU のクロック速度|DF|
|CPU Core Temperature||サポートされている場合の、各物理 CPU コアの温度|DF|
|CPU Core Utility||コアごとの CPU 処理ユーティリティの使用量|D|
|All Input To Photon Latency|MsAllInputToPhotonLatency|あらゆる入力から表示までの時間|DF|
|Instrumented Latency|InstrumentedLatency|このフレームの計測開始から画面に表示されるまでにかかった時間|DF|
|GPU Effective Frequency||GPU コアの実効クロック速度|DF|
|GPU Voltage Regulator Temperature||電圧レギュレーターの温度|DF|
|GPU Memory Effective Bandwidth||現在のクロック周波数に基づきメモリモジュールが維持できるデータ転送速度|DF|
|GPU Overvoltage Percent||最大増加量に対する GPU 過電圧増加量の割合|DF|
|GPU Temperature Percent||熱マージンに対する GPU 温度の割合|DF|
|GPU Power Percent||既定の最大電力に対する GPU 消費電力の割合|DF|
|GPU Fan Speed Percent||そのファンの最大速度に対する GPU ファン速度の割合|DF|
|GPU Card Power||グラフィックスアダプターボード全体の消費電力|DF|
|Present Start Time|TimeInSeconds|最初の Present 呼び出しからの相対的な Present 時刻 (秒)|F|
|Present Start QPC||QueryPerformanceCounter() 値としての Present() 呼び出し時刻|F|
|Between Presents|MsBetweenPresents|今回の Present() 呼び出しと前回の呼び出しの間隔 (ミリ秒)|F|
|In Present API|MsInPresentAPI|Present() 呼び出し内で費やされた時間 (ミリ秒)|F|
|Between Display Change|MsBetweenDisplayChange|今回の Present() が表示される前に、前のフレームが表示されていた時間 (ミリ秒)|DF|
|Until Displayed|MsUntilDisplayed|Present() 呼び出しからフレームが表示されるまでの時間 (ミリ秒)|DF|
|Render Present Latency|MsRenderPresentLatency|Present() 呼び出しからこのフレームの GPU 処理が完了するまでの時間 (ミリ秒)|F|
|Between Simulation Start|MsBetweenSimulationStart|前のフレームのシミュレーション処理開始から今回の開始までの時間 (ミリ秒)|F|
|PC Latency|MsPCLatency|PC が入力を受け取ってからフレームがディスプレイに送信されるまでの時間 (ミリ秒)|DF|
|Displayed Frame Time||前のフレームが表示されてからこのフレームが表示されるまでの時間 (ミリ秒)|D|
|Presented Frame Time||今回の Present 呼び出しと前回の呼び出しの間隔 (ミリ秒)|D|
|Between App Start|MsBetweenAppStart|このフレームの開始から CPU が次のフレームの処理を開始するまでの時間 (ミリ秒)|F|
|Flip Delay|MsFlipDelay|プレゼンテーションに追加された遅延 (ミリ秒)|F|
|PSO Compile Count|PSOCompileCount|このフレームで開始されたパイプラインステートオブジェクトのコンパイル回数|DF|
|PSO Compile Time|MsPSOCompileTime|重複する処理を含むコンパイル時間の合計 (ミリ秒)|DF|
|PSO Compile Busy Percent|PSOCompileBusyPercent|少なくとも 1 つのコンパイルがアクティブだったフレーム間隔の割合 (%)|DF|

**クエリ種別** は **D** (動的 / dynamic)、**F** (フレームイベント / frame event)、**S** (静的 / static) です。静的値は `PM_STAT_NONE` を指定して動的クエリおよびフレームクエリで要求することもできます。クエリがサポートされていても、すべてのデバイスでメトリクスが利用可能であることを意味するわけではありません。

## カンマ区切り値 (CSV) ファイル出力

### CSV ファイル名

コントロールパネルにはキャプチャディレクトリが表示されます。各キャプチャではフレーム別データが `pmcap-[executablename]-YYMMDD-HHMMSS.csv` に書き出されます。**Summary statistics** (サマリー統計) が有効な場合 (既定)、アプリケーションは `pmcap-[executablename]-YYMMDD-HHMMSS-stats.csv` も書き出します。

### サマリー統計

FPS 値は `MsBetweenPresents` から計算されます。ライターは間隔を秒に変換してから逆数を取ります。

| 列 | 計算方法 |
| --- | --- |
| `Duration` | 最初と最後の CPU 開始タイムスタンプ間の秒数 |
| `Total Frames` | フレームサンプル数 |
| `Average FPS` | 平均間隔の逆数 |
| `Minimum FPS` | 最長間隔の逆数 |
| `1st Percentile FPS` | 99 パーセンタイル間隔の逆数 |
| `5th Percentile FPS` | 95 パーセンタイル間隔の逆数 |
| `Maximum FPS` | 最短間隔の逆数 |
| `AnimationErrorPerSecond` | アニメーションエラーの絶対値の合計 (秒) を持続時間 (秒) で割った値 |
| `AnimationErrorPerFrame` | 有効なサンプルに対するアニメーションエラーの絶対値の平均 (ミリ秒) |

フレームがない場合、有効なアニメーションエラーがない場合、または持続時間が 0 の場合、現在のライターは 9 つのヘッダーに対して 8 つの値のみを出力します。その場合、アニメーションエラーの統計は利用不可として扱ってください。

## 実装

### Z-band

[Z-bands](https://blog.adeltax.com/window-z-order-in-windows-10/)

Windows には Z-band という概念があります。これは Z オーダーに階層レイヤーを追加するもので、上位の Z-band にあるすべてのウィンドウは、下位の Z-band にあるウィンドウよりも常に手前に表示されます。既定では、ユーザーアプリケーションのウィンドウは最も低い Z-band (`ZBID_DESKTOP`) に作成され、スタートメニューや Xbox Game Bar などの一部の OS 要素はより高い Z-band に存在します。

`CreateWindowInBand` と呼ばれる非公開の WinAPI 関数が存在し、これを使うとアプリケーションは既定より上の Z-band にウィンドウを作成できます。この関数が呼び出されると、OS はアプリケーションが必要な権限を持っているか確認します。カーネルはフルスクリーンモードでこの経路を試行します。デバッグビルドでは無効化されています。署名付き MSIX では `PresentMon.exe` に `uiAccess=true` が設定されます。未署名の検証パッケージでは false に設定され、ケイパビリティも省略されるため、同じ権限を提供できません。

#### 動機

`CreateWindowInBand` を使用する動機は、排他フルスクリーンモードで実行している場合でも、パフォーマンス監視オーバーレイが対象ゲームアプリケーションの上に確実に表示されるようにするためです。

### uiAccess

[MSDN:uiAccess](https://docs.microsoft.com/en-us/windows/security/threat-protection/security-policy-settings/user-account-control-only-elevate-uiaccess-applications-that-are-installed-in-secure-locations)

`uiAccess` は実行ファイルのマニフェストで設定されるオプションです。UI 制限のバイパスを可能にし、主にアクティブなアプリケーションの上に表示される必要がある IME などのアクセシビリティアプリケーション向けを想定しています。

UI 制限をバイパスできるため、uiAccess アプリケーションには以下のような予防措置が取られています。

- 改ざんを防ぐためにアプリケーションが暗号署名されていること
- 信頼された場所 (`"Program Files"` など) から実行されること

#### 問題点

- 別の (非管理者) プロセスから uiAccess プロセスを起動すると問題が発生するようです。
- 通常の (非管理者) プロセスが uiAccess プロセスに対して Send/PostMessage を試みると問題が発生する場合があります。

#### uiAccess アプリケーションの特別な機能 / 脆弱性

- フォアグラウンドウィンドウを設定する。
- `SendInput` 関数を使用して任意のアプリケーションウィンドウを操作する。
- 低レベルフック、Raw Input、`GetKeyState`、`GetAsyncKeyState`、`GetKeyboardInput` を使用して、すべての整合性レベルの入力を読み取る。
- ジャーナルフックを設定する。
- `AttachThreadInput` を使用して、スレッドをより高い整合性レベルの入力キューにアタッチする。

#### 観察結果

`CreateWindowInBand` を使用していない場合でも、`uiAccess` が true に設定されていれば、アプリケーションを最前面 (排他フルスクリーンゲームの上を含む) に維持できることを確認しています。これは他の場所でも報告されているようです: https://www.autohotkey.com/boards/viewtopic.php?t=75695

#### 関連情報

[MSDN:Integrity Levels](https://docs.microsoft.com/en-us/previous-versions/dotnet/articles/bb625963(v=msdn.10)?redirectedfrom=MSDN)

### WinUI 3

コントロールパネルは Windows App SDK を用いた C++/WinRT と XAML を使用しています。ネイティブコアは既存の設定およびロードアウト形式を保持し、名前付きパイプ経由でネイティブカーネルとバイナリアクションをやり取りします。カーネルはテレメトリ、オーバーレイレンダリング、CSV キャプチャ、グローバルホットキーを所有しています。プロジェクト構成と回帰チェックについては [WinUI 実装ガイド](IntelPresentMon/AppWinUICpp/README.ja.md) を参照してください。
