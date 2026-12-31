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

`src/main.c` は PC0（刻印2、内蔵LED）の blink。表示・キー・ブザーのコアは
ブラウザシミュレーターで試作中。
