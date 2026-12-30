# RPN MX39 実機統合版

Feather RP2350の確認用プロジェクト（`firmware/keytest`）をビルドすると、診断用の `rpn_mx39_keytest.uf2` と電卓用の `rpn_mx39_calculator.uf2` が生成されます。後者はUSBシリアルを開かなくても起動します。

## OLED結線

SSD1322搭載 NHD-3.12-25664UCW2 を4線SPIで使用します。OLEDの VDD は3.3 Vです。

| OLED | Feather |
|---|---|
| DB0、ピン7 | SDA / GPIO2（SPI0 SCK） |
| DB1、ピン8 | SCL / GPIO3（SPI0 MOSI） |
| D/C、ピン4 | 4 / GPIO4 |
| /CS、ピン17 | 5 / GPIO5 |
| /RES、ピン16 | 6 / GPIO6 |

BS1・BS0、E、R/W、DB3〜DB7はGND。DB2は開放です。VDD/GNDおよび電源ジャンパの設定は[モジュール資料](https://newhavendisplay.com/content/specs/NHD-3.12-25664UCW2.pdf)に従います。PCとUSB接続する前にMiniBoostからFeatherへ来る5 V線を外します。

## 実機確認

- 起動時の `0` が右寄せで表示される。
- `2 ENTER 3 +` → `5`。続けて `g ENTER` → `3`。
- `. 5 CHS ENTER 2 ×` → `-1`。
- `1 . 2 EEX 3` → 入力中は `1.2E3`。`ENTER` で `1200`、続けて `2 ÷` → `600`。
- `1 EEX CHS 3 ENTER` → `0.001`。
- `←` は編集中の末尾削除、編集中以外はXのクリア。`g ←` は編集中もXをクリアする。

数値表示は入力中の文字列と計算後の12有効桁の表示です。対応範囲外のキーは `N/A`、ゼロ除算は `DIV0` と表示します。OLEDの向き・表示・電源はハード組立後に確認してください。
