# yotsu-key firmware

UIAPduino Pro Micro CH32V003 V1.4 向けファームウェア。PlatformIO + ch32v003fun。

## ビルド

```sh
pio run
```

初回は Community-PIO-CH32V の platform-ch32v とツールチェーンが自動で入る。

## 書き込み

RSTボタンを押しながらUSBに接続して書き込みモードにし、

```sh
pio run -t upload
```

minichlink 経由、UIAPduino の USB ブートローダー ID `0x1209b803` を指定している。

## 現状

`src/core.c` はブラウザシミュレーターと共通のコア（カウント、キャラクター、
エフェクト、フレームバッファ生成）。`src/main.c` が実機側で、キー入力
（0/1/10/5）、SSD1306 OLED（3/4、電源は12から2SA1015経由）、
圧電ブザー（15）を担当する。スタンバイとカウント保存は未実装。
