# DriverCrate 1.0.43

## 今回の変更

- AMD GPIO Controllerなどで、同じ識別子がハードウェアIDと互換IDの両方にあると、更新の準備が止まる問題を修正しました。Windowsが選択した行と現在のドライバーの順位を照合します。
- AMD High Definition Audio Deviceなどで、Windows標準の音声設定を参照する更新を、登録内容が一致する場合に検査できるようになりました。
- 音声サービスの更新を保留した理由を表示します。Realtek Audio Universal Serviceなどで既存のCOM登録やサービス設定を維持できるか確認できない場合は「問題のある項目を外す」で、準備できた他の更新を続けられます。

## インストール

Windows x64用の `DriverCrateSetup-windows-x64.exe` を実行してください。ZIP版は展開して利用できます。`DriverCrate-update.json` はアプリの更新確認用です。手動での取得は不要です。

[収録しているドライバー情報](../README.md#-収録しているドライバー情報)
