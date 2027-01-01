# yotsu-key（よつキー）

MX互換スイッチ4個（2×2）を親指で押すフィジェット。押した回数を数えて残す。

動画: https://youtube.com/shorts/KtZX3qki764

- UIAPduino Pro Micro CH32V003 で常時カウント（スタンバイ約10µA）
- 単4電池2本直結（3V3ピン、JP1=3.3V）。USB接続時は電池を外すこと（LDO逆流防止）
- 128×32 OLED、圧電ブザー
- 3Dプリント筐体 84×44×25.2mm、3層（下ケース／中層／上蓋）、M3ネジ、サポートなし印刷、接着なし・挟み込み固定、空中配線

## 筐体モデル

`case/model.mjs` が Replicad によるパラメトリックモデル。寸法は冒頭の定数に集約。

```sh
cd case && npm install && npm run build
```

`out/` に bottom / mid / top の STL・STEP が生成される（組立座標系）。
`case/stl/` の STL は印刷向き（下面が下、z=0）で、そのままスライサに置ける。変換は `case/make_print_stl.py`。

印刷特性メモ: 内寸・穴は設計より0.4〜1.0mm小さく出るため、嵌合部は片側0.5mm、穴は直径+0.4mmの補正込みの寸法になっている。

## ドキュメント

- `docs/design-v1.md` — 設計メモ（電源・部品選定の経緯）
- `docs/bench-test.md` — ベンチテスト手順・ピン割り当て
