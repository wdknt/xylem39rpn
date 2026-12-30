# RPN MX39 計算コア

GPIO、OLED、Pico SDKに依存しないC11の計算コアです。X/Y/Z/TとLAST Xは `double` です。

## PCでテストを実行

このディレクトリで実行します。

```sh
cc -std=c11 -Wall -Wextra -Wpedantic rpn.c test_rpn.c -lm -o test_rpn
./test_rpn
```

数値入力のテスト結果に続き、成功すると `PASS: 5 cases, 22 checkpoints` と表示します。入力列の各ステップで、X/Y/Z/T、LAST X、数字入力中かどうか、適用されるリフト条件を比較します。

## ファームウェアからの呼び出し

`rpn_reset` で初期化し、`rpn_press` に数字キーの文字、四則演算の文字、または論理コマンド `RPN_ENTER`、`RPN_LAST_X`、`RPN_SQRT` を渡します。キーマトリクス側で `g → ENTER` を `RPN_LAST_X` に変換し、表示側では `state.x` を参照します。エラーは呼び出し元に返し、レジスタと入力状態を保持します。

数字、小数点、CHS、EEX、削除、四則演算、平方根、ENTER、LAST Xを扱います。EEX単独では仮数1から入力を始めます。数値はdoubleで扱い、HP-15C実機の仮数・指数の桁制限は適用しません。メモリ、FIX/SCI/ENG、電源断からの復元は後続の実装範囲です。
