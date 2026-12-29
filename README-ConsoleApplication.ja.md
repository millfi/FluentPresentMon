# PresentMon Console Application

スタンドアロンコンソールは、PresentData を通じて ETW イベントを直接収集し、CommonUtilities を使用してフレームメトリクスを計算します。保存された ETL ファイルを解析することもできます。GUI および PresentMon サービスとは独立して動作します。

[MSIX をインストール](IntelPresentMon/PMInstaller/README.ja.md) した後、PowerShell で `fluent-presentmon-console.exe --help` を実行してください。

## トレースセッション

**Intel PresentMon からの変更点。** このフォークではコンソールを `fluent-presentmon-console.exe` としてパッケージ化し、サービスのセッション名を `PMService` から `FluentPMService` に変更しています。どちらのコンソールも既定では `PresentMon` のままです。同時キャプチャを行う場合は、それぞれに異なる `--session_name` を指定してください。`--stop_existing_session` と `--terminate_existing_session` のどちらも、同じセッション名を持つ別のキャプチャを停止できます。

ライブ収集には管理者権限、または Performance Log Users グループへの所属が必要です。[アクセスのトラブルシューティング](README.ja.md#user-access-denied) を参照してください。

## コマンドラインオプション

| キャプチャ対象オプション       |     |
| ------------------------------ | --- |
| `--process_name name`          | 指定した exe 名を持つプロセスのみを記録します。複数のプロセスをキャプチャするために繰り返し指定できます。 |
| `--exclude name`               | 指定した exe 名を持つプロセスを記録しません。複数のプロセスを除外するために繰り返し指定できます。 |
| `--process_id id`              | 指定したプロセス ID のプロセスのみを記録します。 |
| `--etl_file path`              | 実行中のプロセスではなく、指定した ETW トレースログファイルを解析します。 |

| 出力オプション                 |     |
| ------------------------------ | --- |
| `--output_file path`           | 指定したパスに CSV を出力します。 |
| `--output_stdout`              | CSV 出力を STDOUT に書き出します。 |
| `--multi_csv`                  | キャプチャしたプロセスごとに個別の CSV ファイルを作成します。 |
| `--no_csv`                     | CSV 出力ファイルを作成しません。 |
| `--no_console_stats`           | コンソール上にアクティブなスワップチェーンとフレーム統計を表示しません。 |
| `--qpc_time`                   | CPU 開始時刻をパフォーマンスカウンター値として出力します。 |
| `--qpc_time_ms`                | CPU 開始時刻をミリ秒に変換したパフォーマンスカウンター値として出力します。 |
| `--date_time`                  | CPU 開始時刻をナノ秒精度の日時として出力します。 |
| `--exclude_dropped`            | 画面に表示されなかったフレームを CSV 出力から除外します。 |
| `--v1_metrics`                 | PresentMon 1.x のメトリクスを使用して CSV を出力します。 |
| `--v2_metrics`                 | PresentMon 2.x のメトリクスを使用して CSV を出力します。 |
| `--write_display_metadata`     | `VidPnSourceId`、`LayerIndex`、`PresentId` 列を CSV 出力に書き出します。 |

| 記録オプション                 |     |
| ------------------------------ | --- |
| `--hotkey key`                 | 指定したキー入力で記録の開始と停止を行います。`key` は `MODIFIER+KEY` 形式です (例: `"ALT+SHIFT+F11"`)。 |
| `--delay seconds`              | 記録を開始する前に指定した秒数待機します。`--hotkey` と併用した場合、記録キーを押すたびに遅延が発生します。 |
| `--timed seconds`              | 指定した秒数経過後に記録を停止します。 |
| `--scroll_indicator`           | 記録中は Scroll Lock を有効にします。 |
| `--track_gpu_video`            | GPU 処理のうち動画のエンコード/デコード部分を他のエンジンとは別に追跡します。 |
| `--no_track_display`           | ディスプレイ追跡を無効にします。`--no_track_gpu` が必要です。`--track_pc_latency` と組み合わせないでください。 |
| `--no_track_input`             | 各フレームに影響するキーボード/マウスクリックを追跡しません。 |
| `--no_track_gpu`               | 各フレームの GPU 処理時間を追跡しません。 |

| 実行オプション                 |     |
| ------------------------------ | --- |
| `--session_name name`          | 既定の `"PresentMon"` の代わりに指定したセッション名を使用します。大文字・小文字を区別せず一意の名前であれば、複数のキャプチャを同時に開始できます。 |
| `--stop_existing_session`      | 同じ名前のトレースセッションがすでに実行されている場合、新しいセッションを開始する前に既存のセッションを停止します。 |
| `--terminate_existing_session` | 同じ名前のトレースセッションがすでに実行されている場合、既存のセッションを停止して終了します。 |
| `--restart_as_admin`           | 管理者権限で実行されていない場合、管理者権限での実行を要求して再起動します。 |
| `--terminate_on_proc_exit`     | すべての対象プロセスが終了したときに PresentMon を終了します。 |
| `--terminate_after_timed`      | `--timed` 使用時、時間指定キャプチャの完了後に PresentMon を終了します。 |

| ベータオプション               |     |
| ------------------------------ | --- |
| `--track_frame_type`           | 表示された各フレームの種類を追跡します。Intel-PresentMon プロバイダーを使用したアプリケーションまたはドライバーの計測が必要です。 |
| `--track_hw_measurements`      | ハードウェア計測イベントを受信します。値は破棄され、CSV 出力には現れません。 |
| `--track_app_timing`           | 表示された各フレームのアプリ時間を追跡します。Intel-PresentMon プロバイダーを使用したアプリケーションまたはドライバーの計測が必要です。 |
| `--track_hybrid_present`       | Present がハイブリッド Present であり、クロスアダプターコピーを実行しているかどうかを追跡します。 |
| `--track_pc_latency`           | アプリケーションの PC Latency イベントを使用して PC レイテンシーを追跡します。ディスプレイ追跡が必要です。 |
| `--set_circular_buffer_size count` | Present イベントバッファーサイズを 2 のべき乗に設定します。0 を指定すると既定値の 2048 になります。 |

## カンマ区切り値 (CSV) ファイル出力

### CSV ファイル名

既定では、PresentMon は `"PresentMon-<Time>.csv"` という名前の CSV ファイルを作成します。`<Time>` は ISO 8601 形式の作成時刻です。出力先を指定するには、`--output_file PATH` コマンドライン引数を使用してください。

`--multi_csv` を使用すると、キャプチャされたプロセスごとに 1 つの CSV が作成され、拡張子の前に `-<ProcessName>-<ProcessId>` が付加されます。名前が不明な場合は `-<ProcessId>` のみが付加されます。

`--hotkey` を使用すると、記録を開始するたびに 1 つの CSV が作成され、ファイル名に `"-<Index>"` が付加されます。

### CSV 列

各行は 1 つのフレームを表します。時間とレイテンシーの単位はミリ秒です。現在の形式では、以下のオプションで Present 呼び出しおよび CPU 開始のタイムスタンプを選択できます。

| オプション | Present 呼び出し | CPU 開始 | 単位 |
| --- | --- | --- | --- |
| 既定 | `TimeInMs` | `CPUStartTimeInMs` | トレース開始からのミリ秒 |
| `--qpc_time` | `TimeInQPC` | `CPUStartQPC` | パフォーマンスカウンターのティック |
| `--qpc_time_ms` | `TimeInSeconds` | `CPUStartQPCTimeInMs` | ヘッダー名に反し、Present 時刻はトレース開始からの **ミリ秒** です。CPU 開始時刻はミリ秒に変換されたパフォーマンスカウンター値です。 |
| `--date_time` | `TimeInDateTime` | `CPUStartDateTime` | 小数点以下 9 桁のローカル日時 |

現在の形式のその他の列には以下が含まれます。一部は後述のオプションが必要です。

| 列ヘッダー             | 説明 |
| ---------------------- | ---- |
| *Application*          | フレームを生成したプロセスの名前。 |
| *ProcessID*            | フレームを生成したプロセスのプロセス ID。 |
| *SwapChainAddress*     | フレームの Present に使用されたスワップチェーンのアドレス。 |
| *PresentRuntime*       | フレームの Present に使用された API。 |
| *SyncInterval*         | フレームを Present する際にアプリケーションが指定した同期インターバル。注: この値はコントロールパネルのオーバーライドなどにより、後でドライバーによって変更される場合があります。 |
| *PresentFlags*         | フレームを Present する際にアプリケーションが指定した Present フラグ。 |
| *VidPnSourceId*        | 報告された Present に関連付けられたディスプレイソース識別子。 |
| *LayerIndex*           | 報告された Present に関連付けられたディスプレイレイヤーインデックス。 |
| *AllowsTearing*        | 画面に部分的なフレームが表示される可能性がある場合は 1、完全なフレームのみが表示される場合は 0。 |
| *PresentMode*          | このフレームにシステムが使用したプレゼンテーションモード。詳細は下表を参照してください。 |
| *FrameType*            | フレームがアプリケーションによってレンダリングされたか、ドライバー/SDK によって生成されたか。 |
| *HybridPresent*        | プレゼンテーションにクロスアダプターコピーが含まれていたかどうか。 |
| *MsCPUBusy*            | Present する前に CPU がこのフレームの処理に費やした時間。 |
| *MsCPUWait*            | 次のフレームを開始する前に CPU が待機していた時間。 |
| *MsGPULatency*         | このフレームの開始から GPU が処理を開始するまでにかかった時間。 |
| *MsGPUTime*            | ビジー時間と待機時間の両方を含む、このフレームの GPU 経過時間。 |
| *MsGPUBusy*            | GPU がこのフレームをアクティブに処理していた時間 (少なくとも 1 つの GPU エンジンが対象プロセスの処理を実行していた時間)。 |
| *MsGPUWait*            | GPU がこのフレームの処理中にアイドル状態だった時間。 |
| *MsVideoBusy*          | GPU の動画エンコード/デコードエンジンがこのフレームをアクティブに処理していた時間。 |
| *MsAnimationError*     | 前のフレームの CPU デルタと表示デルタの差。 |
| *AnimationTime*        | CPU がこのフレームのアニメーション処理を開始した時刻。 |
| *MsClickToPhotonLatency* | このフレームに寄与した最初のマウスクリックから、このフレームが表示されるまでにかかった時間。 |
| *MsAllInputToPhotonLatency* | このフレームに寄与した最初のキーボードまたはマウス操作から、このフレームが表示されるまでにかかった時間。 |
| *MsInstrumentedLatency* | このフレームの計測開始から画面に表示されるまでにかかった時間。 |
| *MsBetweenPresents*    | 今回の Present() 呼び出しと前回の呼び出しの間隔 (ミリ秒)。 |
| *MsInPresentAPI*       | Present() 呼び出し内で費やされた時間 (ミリ秒)。 |
| *MsBetweenDisplayChange* | 今回の Present() が表示される前に、前のフレームが表示されていた時間 (ミリ秒)。 |
| *MsUntilDisplayed*     | Present() 呼び出しからフレームが表示されるまでの時間 (ミリ秒)。 |
| *MsRenderPresentLatency* | Present() 呼び出しからこのフレームの GPU 処理が完了するまでの時間 (ミリ秒)。 |
| *MsBetweenSimulationStart* | 前のフレームのシミュレーション処理開始から今回の開始までの時間 (ミリ秒)。 |
| *MsPCLatency*          | PC が入力を受け取ってからフレームがディスプレイに送信されるまでの時間 (ミリ秒)。 |
| *MsBetweenAppStart*    | このフレームの開始から CPU が次のフレームの処理を開始するまでの時間 (ミリ秒)。 |
| *MsFlipDelay*          | Present() が表示される時刻に追加された遅延。 |
| *PresentId*            | `VidPnSourceId` と `LayerIndex` のペアに対する Present 識別子。 |

現在の CSV 形式では、以下のオプションによってどの列が出力されるかが決まります。

**`--no_track_gpu --no_track_display --track_pc_latency` の組み合わせは避けてください。** ライターは `MsPCLatency` ヘッダーを省略するにもかかわらず、その値または `NA` を書き出します。そのため、それ以降のすべてのフィールドが 1 列ずれます。PC レイテンシーを収集する場合は、ディスプレイ追跡を有効にしたままにしてください。

| コマンドラインオプション | 有効になるメトリクス | 無効になるメトリクス |
| ------------------------ | -------------------- | -------------------- |
| `--track_frame_type` | *FrameType*     | |
| `--track_gpu_video` | *MsVideoBusy* (GPU 追跡が必要) | |
| `--track_hybrid_present` | *HybridPresent* | |
| `--track_app_timing` | *MsInstrumentedLatency* | |
| `--track_pc_latency` | *MsPCLatency* (ディスプレイ追跡が必要) | |
| `--write_display_time` | *DisplayTimeAbs* (トレース開始からのミリ秒、または NA) | |
| `--write_frame_id` | *FrameId*、さらに `--track_app_timing` 使用時は *AppFrameId*、`--track_pc_latency` 使用時は *PCLFrameId* | |
| `--write_display_metadata` | *VidPnSourceId<br>LayerIndex<br>PresentId* | |
| `--no_track_gpu` | | *MsGPULatency<br>MsGPUTime<br>MsGPUBusy<br>MsGPUWait<br>MsVideoBusy* |
| `--no_track_input` | | *MsAllInputToPhotonLatency<br>MsClickToPhotonLatency* |
| `--no_track_display` (`--no_track_gpu` が必要) | | *AllowsTearing<br>PresentMode<br>MsBetweenDisplayChange<br>MsUntilDisplayed<br>MsPCLatency<br>MsAnimationError<br>AnimationTime<br>MsFlipDelay* |
| `--v1_metrics`       |                 | 上記メトリクスの大部分。PresentMon 1.x のメトリクスの詳細は [1.x README.md](https://github.com/GameTechDev/PresentMon/blob/v1.9.2/README.md#csv-columns) を参照してください。 |
| `--v2_metrics`       |                 | 上記メトリクスの大部分。PresentMon 2.x のメトリクスの詳細は [2.x README.md](https://github.com/GameTechDev/PresentMon/blob/v2.3.0/README-ConsoleApplication.md#csv-columns) を参照してください。 |

### 診断オプション

パーサーは `--help` に記載されていないオプションも受け付けます。上の表では `--write_display_time` と `--write_frame_id` について説明しています。その他の内部スイッチは、オフライン再生用の `--disable_offline_backpressure`、ETW ステータス追跡用の `--track_etw_status`、および `PRESENTMON_ENABLE_DEBUG_TRACE` を有効にしたビルド向けの `--debug_verbose_trace` です。これらのスイッチは現在の CSV 形式で追加の列が出力されることを保証するものではありません。

### Present モード

不明または未マッピングのモードは `Other` として表示されます。名前付きのモードは以下のとおりです。

| PresentMode                           | 説明 |
| ------------------------------------- | ---- |
| Hardware: Legacy Flip                 | アプリが画面の所有権を取得し、毎フレーム表示サーフェスをスワップしていることを示します。 |
| Hardware: Legacy Copy to front buffer | アプリが画面の所有権を取得し、毎フレームすでに画面上にあるサーフェスへ新しい内容をコピーしていることを示します。 |
| Hardware: Independent Flip            | アプリは画面の所有権を持っていませんが、毎フレーム表示サーフェスをスワップしています。 |
| Composed: Flip                        | アプリがウィンドウ表示で、["flip model" スワップチェーン](https://docs.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model) を使用し、DWM とサーフェスを共有して合成されていることを示します。 |
| Hardware Composed: Independent Flip   | アプリが ["flip model" スワップチェーン](https://docs.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model) を使用し、ハードウェアオーバーレイプレーンが割り当てられていることを示します。 |
| Composed: Copy with GPU GDI           | アプリがウィンドウ表示で、GDI と共有されているサーフェスに内容をコピーしていることを示します。 |
| Composed: Copy with CPU GDI           | アプリがウィンドウ表示で、専用の DirectX ウィンドウサーフェスに内容をコピーしていることを示します。GDI の内容は別途保存され、DWM によって DX の内容と合成されます。 |

これらのパフォーマンス上の影響の詳細については、以下を参照してください。

- https://www.youtube.com/watch?v=E3wTajGZOsA
- https://software.intel.com/content/www/us/en/develop/articles/sample-application-for-direct3d-12-flip-model-swap-chains.html
