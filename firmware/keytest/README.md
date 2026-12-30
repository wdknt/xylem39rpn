# RPN MX39 キーマトリクス確認用ファームウェア

Feather RP2350 with HSTX と実装済みキーPCBを対象にした Pico SDK プロジェクトです。
USBシリアルにキーの押下・解放を表示します。OLED・昇圧回路の接続は不要です。

## ビルド

Pico SDK 2.x、ARM向けツールチェーン、CMakeを用意します。SDKのTinyUSBサブモジュールも取得してください。
SDKの場所を環境変数 `PICO_SDK_PATH` に設定して、このフォルダーで以下を実行します。

```sh
cmake -S . -B build
cmake --build build
```

生成されるファイルは `build/rpn_mx39_keytest.uf2` です。
配布物はソース一式です。

## 書き込みと確認

1. MiniBoostの5 V線をFeatherから外し、PCのUSBケーブルだけで給電します。
2. FeatherのBOOTを押しながらRESETを押して離し、BOOTを離します。PCに現れたドライブにUF2をコピーします。
3. 再起動後のUSBシリアルポートをUTF-8で開きます。端末の速度欄は115200を選べます。
4. キーを一つずつ押して離し、同梱CSVと照合します。例を以下に示します。

```text
DOWN  7  R2C6  R1/C5  SW14 D14
UP  7  R2C6  R1/C5  SW14 D14
DOWN  ENTER  R4C5  R3/C4  SW29 D29
DOWN  MODE  R5C1  R4/C0  SW33 D33
```

行 R0〜R4 は A0、A1、A2、A3、24、列 C0〜C7 は 25、SCK、MO、MI、13、11、10、9 です。
キーPCBの JP1 は Feather の3.3 V、JP3はGNDに接続します。列にはPCB実装済みの10 kΩプルアップを使用します。
選択行を一つずつLowにして、100 µs後に列を読みます。12 ms安定した状態を通知します。
R4/C4は空きです。ここで WARN が出る場合は、その行と列の接続を確認します。
