# Fluent PresentMon（外部フレーム生成対応版）

ゲームのFPSやフレーム間隔を計測し、オーバーレイ表示やCSV記録ができるWindows用ツールです。

[Fluent PresentMon](https://github.com/millfi/FluentPresentMon) は [Intel PresentMon](https://github.com/GameTechDev/PresentMon) をもとに開発しています。**Lossless Scaling などを使ったときに、フレーム生成後の出力 FPS も計測できます。**

[English](README.md) · [ビルド](BUILDING.ja.md) · [インストール](IntelPresentMon/PMInstaller/README.ja.md) · [問題を報告](https://github.com/millfi/FluentPresentMon/issues)

外部フレーム生成ツールは、生成したフレームをゲームではなく自分のウィンドウに出力します。そのためゲームだけを計測しても、生成前のFPSしか分かりません。このフォークは、ゲームを覆っているウィンドウのプロセスも同時に計測します。

## Intel PresentMon からの主な変更

[分岐時点の Intel 版](https://github.com/GameTechDev/PresentMon/tree/f57eb474371c635ff2be620c04ca47400ca1b81a) と比較しています。

- 操作画面を CEF から WinUI 3 に変更
- 概要 -> 自動選択 をONにすると常に5秒ごとにターゲットプロセスを自動選択するように
- Intel 版の WiX インストーラーから Windows 11 x64 向け MSIX に移行し、GUI、コンソール、サービス、SDK を同梱
- フレーム生成後のFPS、フレーム間隔、表示までの時間を計測
- Lossless ScalingのDXGI/WGCキャプチャ中に、値が欠けたり0になったりする問題を修正
- 表示されなかったフレームの表示間隔を 0 ms として平均に含めないようにし、Display FPSが高めに出ていた問題を修正
- NVIDIA GPUで表示時刻が約430秒ずれ、Display FPSが崩れる問題を修正
- キャプチャ方式に合わせて、オーバーレイの重なり順を調整
- オーバーレイのGPU優先度を切り替える設定を追加
- 画面の日本語表示を修正し、表示言語の設定を追加

## インストールと起動

[このフォークの配布ページ](https://github.com/millfi/FluentPresentMon/releases)から入手した、または自分でビルドした Windows 11 x64 用の署名済み MSIX、`Dependencies`、`Install.ps1` を同じフォルダーに置きます。[MSIX のインストール手順](IntelPresentMon/PMInstaller/README.ja.md)に従い、そのフォルダーで管理者権限の Windows PowerShell 5.1 を開いて実行してください。ソースからパッケージを作る場合は [BUILDING.ja.md](BUILDING.ja.md) を参照してください。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1
```

インストール後はスタートメニューの「Fluent PresentMon」または通常の PowerShell から起動します。

```powershell
fluent-presentmon.exe
```

MSIX 版の GUI では LocalSystem で動くサービスが計測します。コンソール版でリアルタイム計測する場合は、管理者権限で実行するか、Windows の「Performance Log Users」グループに参加してください。追加の手順は [README.md](README.md#user-access-denied) にあります。

## 対象ブロックリスト

対象ブロックリストに登録された実行ファイルは、アプリケーションの選択一覧と自動選択の候補から除外されます。「キャプチャ」ページの「対象ブロックリスト」でフィルターを切り替えられます。初期設定では有効です。

独自のブロックリストを使うには、`%LOCALAPPDATA%\FluentPresentMon\TargetBlockList.txt` を作成し、拡張子 `.exe` を含む実行ファイル名を1行ずつ記述します。例えば次のように記述します。

```text
dwm.exe
chrome.exe
```

独自のファイルは同梱のブロックリストを置き換えます。引き続き除外したい項目は、[同梱リスト](IntelPresentMon/AppWinUICpp/Assets/BlockLists/TargetBlockList.txt)の項目も含めてすべて記述してください。独自のファイルがない場合は同梱リストが使われます。ファイルの作成や編集後は Fluent PresentMon を再起動してください。フィルターを無効にすると、除外されていたアプリケーションも候補に表示されます。

## フレーム生成後の値を見る

ゲームを対象アプリケーションに選び、Lossless Scaling などでゲーム全体を覆うと、オーバーレイにそのプロセスの出力 FPS が表示されます。フレーム生成のオン・オフは直接検出できません。スケーリングだけを使う場合や、別のアプリがゲームを覆う場合にも値が出ることがあります。

出力の選択では DXGI を優先します。計測開始から 3 秒を過ぎても DXGI が一度も見つからなければ、ほかのスワップチェーンも候補になります。有効な値がなければ `-` を表示します。同じプロセスの計測が一時的に途切れた場合は、直前の値を約 1 秒間保持します。不要な場合は、設定の「オーバーレイ」で「フレーム生成後のFPS」をオフにしてください。

カスタムオーバーレイでは、「構成」のメトリック欄に `FG` と入力すると、次の指標を選べます。

| 指標 | 内容 |
|---|---|
| FG FPS-Presents | フレーム生成ツールが出力したFPS |
| FG FPS-Display | 実際に画面へ表示されたFPS |
| FG FrameTime-Presents | フレームを出力する間隔 |
| FG FrameTime-Display | 画面に表示される間隔 |
| FG Ms Until Displayed | 出力してから表示されるまでの時間 |

どれも、実フレームと生成フレームを合わせた値です。

### 計測できないもの

- **生成フレームだけの値**:Lossless Scalingの出力には、実フレームと生成フレームを区別する情報がありません。
- **フレーム生成を含むクリックレイテンシ**:クリックはゲーム側のフレームに記録されるため、生成と表示待ちの時間が含まれません。

動作はLossless Scalingで確認しています。

## CSVに記録する(CLI)

コンソール版を使うと、オーバーレイなしで記録できます。オーバーレイの表示中に使うこともできます。コンソール版も MSIX に含まれています。

次の例では、ゲームとLossless Scalingを同時に60秒間記録します。

```powershell
fluent-presentmon-console.exe --process_name Game.exe --process_name LosslessScaling.exe --output_file log.csv --timed 60 --terminate_after_timed --session_name FluentGameCapture
```

実行中に表示される値は、終了すると消えます。記録は `--output_file` に指定したファイルに残ります。

Lossless Scaling の計測では、`PresentRuntime` 列に `DXGI` と `Other` が混在するときは WGC キャプチャの可能性があります。`Other` は DXGI と D3D9 以外をまとめた値なので、この列だけでは方式を確定できません。

`--no_track_gpu --no_track_display --track_pc_latency` を同時に指定すると、ヘッダーにない値がデータ行に 1 列追加されます。PC レイテンシを記録するときはディスプレイ追跡を有効にしてください。

主なオプションと CSV 列の説明は [README-ConsoleApplication.md](README-ConsoleApplication.md) にあります。

## 設定

| 設定 | 場所 | 内容 |
|---|---|---|
| 高いGPU優先度 | 設定 > オーバーレイ | GPUの負荷が高いときも、オーバーレイの更新を遅れにくくします。計測の精度には影響しません。 |
| フレーム生成後のFPS | 設定 > オーバーレイ | 生成後のFPSを自動で表示します。 |
| 表示言語 | 設定 > その他 | 日本語、英語、システムの既定から選びます。 |

GPU優先度を変えるのは、オーバーレイを描画する `PresentMon.exe` だけです。コンソール版はGPU優先度を変更しません。

## 構成要素

PresentMon は Windows 上のグラフィックスアプリケーションの性能を収集、分析するツール群です。CPU、GPU、ディスプレイのフレーム時間やレイテンシなどを計測し、DirectX、OpenGL、Vulkan、さまざまなハードウェア、デスクトップアプリと UWP アプリに対応しています。

- `PresentData/` の **PresentMon Collection and Analysis library** は、[ETW](https://learn.microsoft.com/en-us/windows/win32/etw/event-tracing-portal) イベントの低レベルな収集と分析を行います。[PresentMonTraceConsumer.hpp](PresentData/PresentMonTraceConsumer.hpp) も参照してください。
- `PresentMon/` の **PresentMon Console Application** は、対象アプリケーションのデータを CSV に記録する独立したコンソールです。[コンソールの説明](README-ConsoleApplication.md)を参照してください。
- `IntelPresentMon/` の **PresentMon Service** は、フレームイベント分析と GPU の電力、温度、使用率などのハードウェアテレメトリを組み合わせ、PresentMon API を通じて提供します。[サービスの説明](README-Service.md)を参照してください。
- `IntelPresentMon/` の **PresentMon Capture Application** は、サービスに接続する GUI です。オーバーレイにリアルタイムのグラフや数値を表示し、フレームごとの CSV を記録できます。[キャプチャアプリの説明](README-CaptureApplication.md)を参照してください。

関連するツールには、[AMD OCAT](https://gpuopen.com/ocat/)、[CapFrameX](https://capframex.com/)、[Guru3D RTSS RivaTuner Statistics Server](https://www.guru3d.com/files-details/rtss-rivatuner-statistics-server-download.html)、[Microsoft PIX on Windows System Monitor](https://devblogs.microsoft.com/pix/system-monitor/)、[NVIDIA FrameView](https://www.nvidia.com/en-us/geforce/technologies/frameview/) があります。

このフォークは [Fluent PresentMon の配布ページ](https://github.com/millfi/FluentPresentMon/releases)から入手するか、[ソースからビルド](BUILDING.ja.md)できます。[Intel の配布ページ](https://github.com/GameTechDev/PresentMon/releases)ではフォーク元のアプリが配布されています。

## 困ったとき

このフォークの既知の問題は [Fluent PresentMon の Issues](https://github.com/millfi/FluentPresentMon/issues) を参照してください。

### アクセスが拒否される

コンソール版は独自のリアルタイム ETW セッションを開始します。管理者として実行するか、アカウントを「Performance Log Users」に追加してください。MSIX 版の GUI は LocalSystem サービスで計測します。パッケージのインストールには管理者権限が必要です。

グループに追加するには、管理者として `compmgmt.msc` を実行し、「システム ツール」から「ローカル ユーザーとグループ」の「グループ」を開きます。「Performance Log Users」をダブルクリックし、「追加」からユーザーまたはグループを指定して「OK」を押します。変更を反映するためサインアウトして再度サインインしてください。

管理者権限で実行しない場合、別のユーザーアカウントのプロセスや短時間で終了するプロセスの情報を完全に取得できないことがあります。その場合、コンソールと CSV には `<unknown>` と表示され、`--process_name` で名前を指定できません。

### OpenGL と Vulkan のアプリケーションを分析する

コンソールの `PresentRuntime` は DXGI と D3D9 以外を `Other` と表示します。OpenGL と Vulkan ではこの表示が一般的です。計測できる情報が限られるため、CPU 開始時刻の推定や、それに基づく `MsGPULatency` などの値の精度が下がることがあります。

### ハードウェア アクセラレータ GPU スケジューリングが有効な場合

ハードウェア アクセラレータ GPU スケジューリングは GPU イベントの時刻に影響することがあります。有効時と無効時の計測結果を比較する際は、GPU Busy と描画完了までのレイテンシの解釈に注意してください。現在のコンソールでは、それぞれ `MsGPUBusy` と `MsRenderPresentLatency` 列に対応します。

### コンソールのリアルタイム記録を停止する

`Ctrl+C` で記録を停止し、トレースセッションを終了します。強制終了後にセッションが残った場合は、[コンソールのセッション名](README-ConsoleApplication.md#trace-sessions)を参照してください。

### コンソール版でセッションを開始できない

コンソール版が同名のセッションを開始できない場合は、以前の計測が残っている可能性があります。上の例で開始した計測が終了していることを確認してから、次のコマンドを実行してください。

```powershell
fluent-presentmon-console.exe --session_name FluentGameCapture --terminate_existing_session
```

このフォークではサービスのセッション名を `FluentPMService` に変更しました。コンソール版の既定値は Intel 版と同じ `PresentMon` です。`--stop_existing_session` と `--terminate_existing_session` は同名の別の計測も停止するため、計測ごとに固有の名前を指定してください。

記録を途中でやめるときは、ウィンドウを閉じずに `Ctrl+C` で終了すると残りません。

### Lossless ScalingのCapture FPSが少し高い

オーバーレイの描画もキャプチャに含まれるためです。設定の「オーバーレイ」で描画レートを下げると、差が小さくなります。

## ライセンス

フォーク元と同じ MIT ライセンスです。以下はライセンス原文です。

Copyright (C) 2017-2024 Intel Corporation

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
