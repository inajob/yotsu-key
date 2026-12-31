# yotsu-key 配線

図: [wiring.svg](wiring.svg)

## 前提

- UIAPduino: JP1を3.3V側、CUT1切断（電源LED切り離し）
- 電源スイッチなし。USB接続時は電池を外す（レギュレータ逆流防止）

## 接続一覧

| 接続元 | 接続先 | 備考 |
|---|---|---|
| 電池+（単4×2直列） | UIAPduino 3V3ピン | ホルダー2個は逆向き、直列接続は片端で短く |
| 電池- | GND | |
| 3V3-GND間 | 10〜100µF | 落下時の瞬断対策を兼ねる |
| K1 / K2 / K3 / K4 | PA1 / PA2 / PD0 / PC3 と GND | 内部プルアップ、EXTIライン0〜3 |
| 圧電ブザー | PD5 と GND | 極性なし |
| OLED SDA / SCL | PC1 / PC2 | |
| OLED GND | GND | |
| OLED VCC | PNPコレクタ | |
| PNPエミッタ | 3V3 | |
| PNPベース | 2.2kΩ経由でPD2、B-E間に10kΩ | PD2 LowでOLED ON |
| キーLED×4（任意） | PC4 / PC5 / PC6 / PC7 | 赤・黄系単色、抵抗直列 |
| PD1 | 空ける | SWIO書き込み用 |
