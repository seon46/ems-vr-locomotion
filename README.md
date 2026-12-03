# EMS-VR Locomotion Interface

座位VRユーザーに擬似的な歩行感覚を生成するロコモーションインターフェースの研究プロジェクト。
6チャンネルの下肢EMS（電気筋刺激）と足裏振動を歩行アニメーションに同期させることで、座ったままでも「歩いている」と感じられる体験を目指す。

**埼玉大学大学院 理工学研究科 数理電子情報系専攻 / Parinya Lab — 遠藤 瀬音（Endo Seno）**

## 概要

本研究では、VR空間内の歩行アニメーションに合わせて下肢の筋肉にEMSを与え、歩行に伴う筋収縮感覚を再現する座位向けロコモーションインターフェースを開発しています。

先行研究 LegSense（Um et al., UIST 2024）の歩行感覚EMS提示をベースに、VRアバターのスタミナ低下に連動した疲労感の演出へ拡張することを目指しています。

### 実装済みの機能

- **6チャンネルEMS歩行同期**: Battye et al. (1966) の筋活動データに基づき、歩行アニメーションのNormalized Timeから各筋の収縮タイミングでEMSを発火
- **足裏振動フィードバック**: 8チャンネル（両足の踵・前足部 × 各2基）のERMモーターによる接地感の提示（ファームウェア実装済み、Unity側は未統合）
- **VR歩行環境**: 手続き的生成の廊下シーン、鏡による自己アバター視認、歩行同期のhead bob、足音再生

### 安全設計

#### ソフトウェア
- **パラメータ制限**: Level 0〜15、周波数 10〜300Hz、パルス持続時間 max 1000ms（ファームウェアで強制）
- **起動時安全初期化**: WiFi接続前に全出力GPIO（Boost_L, Net_P, Net_N）をLOWに強制
- **物理イネーブルスイッチ**: GPIOで読み取り、ONでなければ発火しない
- **Level-周波数ガード**: `maxLevelForFreq()` でタイミング制約を超えるパラメータを警告

#### ハードウェア
- **XIAO ESP32-C3 電源保護IC**: USB/バッテリー併用時の過充電防止
- **バッテリー駆動**: 供給電流に物理的上限

#### 未実装（計画中）
- ウォッチドッグタイマー (#1)
- UDPタイムアウト自動停止 (#8)
- ポリスイッチ（自己復帰型ヒューズ）+ 物理キルスイッチ (#7)
- 倫理審査対応の安全設計ドキュメント (#9)

ヒトへの適用前にIRB承認を取得予定。

## システム構成

```
┌─────────────────────────────────────────────────────────────┐
│  Unity (PC)                                                 │
│  ├── VR Scene (Meta Quest 3S via Quest Link)                │
│  ├── Walking Animation (Mixamo)                             │
│  ├── EMSTrigger.cs (Normalized Time → 筋活動タイミング発火)  │
│  └── UDP Broadcast (192.168.11.255:8266)                    │
│       ├── "FIRE,l1,l2,l3,l4,l5,l6"  (EMS, Level 0〜15)    │
│       └── "VIB,rh,rf,lh,lf"         (振動, PWM 0〜255)    │
└──────────┬──────────────────────────┬───────────────────────┘
           │                          │
    ┌──────▼──────┐          ┌────────▼────────┐
    │ EMS Module  │          │ Vibration Motor │
    │ ×6 units    │          │ Controller      │
    │             │          │                 │
    │ XIAO        │          │ ESP32 HUZZAH32  │
    │ ESP32-C3    │          │ + IRLZ44N ×8   │
    │ + AC_TENS   │          │ + ERM ×8       │
    │ SHOCK v2    │          │ (Adafruit 1201) │
    └─────────────┘          └─────────────────┘
    大腿四頭筋 (L/R)          右かかと / 右つま先
    ハムストリングス (L/R)     左かかと / 左つま先
    前脛骨筋 (L/R)
```

## ハードウェア

### EMS刺激モジュール（6ch）

| コンポーネント | 説明 |
|---|---|
| XIAO ESP32-C3 × 6 | マイコン（WiFi/UDP受信、IP固定: 192.168.11.101〜106） |
| AC_TENS SHOCK MODULE v2 × 6 | EMS出力モジュール |
| キャリアボード × 6 | KiCad設計、JLCPCB製造 |

### 振動フィードバック（8ch）

| コンポーネント | 説明 |
|---|---|
| Adafruit HUZZAH32 (ESP32 Feather) | マイコン（WiFi/UDP受信・PWM出力） |
| IRLZ44N N-ch MOSFET × 8 | モータードライバ |
| Adafruit 1201 ERM Motor × 8 | φ10mm コイン型振動モーター |
| 1N4148 ダイオード × 8 | フライバック保護 |

### VR

| コンポーネント | 説明 |
|---|---|
| Meta Quest 3S | HMD（Quest Link接続） |
| Unity 6.5 | ゲームエンジン |

## ディレクトリ構成

```
ems-vr-locomotion/
├── README.md
├── unity/
│   └── Scripts/
│       ├── GaitTiming.cs          # 歩行位相の共有プロバイダ（全スクリプトが参照）
│       ├── EMSTrigger.cs          # Normalized Time → EMS発火 (UDP FIRE)
│       ├── FootstepAudio.cs       # 踵接地タイミングで足音再生
│       ├── HeadFollow.cs          # 首支点のVRカメラ追従 + 歩行同期head bob
│       ├── WalkInput.cs           # XRコントローラー/キーボードによる移動入力
│       ├── VRIKTargetFollower.cs  # XRハンドトラッキング → IKターゲット追従
│       ├── CorridorGenerator.cs   # 手続き的生成の廊下シーン
│       ├── MirrorReflection.cs    # 平面鏡反射カメラ（自己アバター視認用）
│       └── GaitDiagnostics.cs     # 踵接地位相の実測ツール
├── firmware/
│   ├── ems_trigger/               # EMS制御ファームウェア (PlatformIO/ESP32-C3)
│   │   └── main.cpp
│   └── vibration_motor/           # 足裏振動モーターファームウェア (Arduino/ESP32)
│       └── vibration_4motor.ino
├── hardware/
│   └── carrier_board/             # EMSキャリアボード基板設計データ (KiCad)
│       └── Gerber/                # 製造用ガーバーファイル
└── tools/
    └── udp_test_send.py           # EMS UDPテスト送信ツール (Python)
```

## 通信プロトコル

WiFiネットワーク上でUDPブロードキャストを使用:

| 項目 | 内容 |
|---|---|
| ポート | 8266 |
| EMS発火 | `FIRE,l1,l2,l3,l4,l5,l6` — 各チャンネルのLevel (0〜15) |
| 振動制御 | `VIB,rh,rf,lh,lf` — 各モーターのPWM強度 (0〜255) |
| デバイス探索 | `WHO` → 各デバイスがID・IP・パラメータを返信 |

各EMSデバイスはWebUI（HTTP）でパルス幅・周波数・刺激時間のパラメータを設定できる。

## タスク管理（GitHub Issues）

| # | タイトル | 優先度 |
|---|---|---|
| #1 | ウォッチドッグタイマーの実装（安全機構） | 高 |
| #2 | オシロスコープによる出力波形の実測 | 高 |
| #3 | 疲労感演出の実験設計 | 高 |
| #4 | デバイス状態フィードバックの実装 | 中 |
| #5 | キャリブレーションツールの作成 | 中 |
| #6 | 振動モーターのUnity統合 | 低 |
| #7 | ハードウェア安全機構の実装（ヒューズ + 緊急停止ボタン） | 高 |
| #8 | UDPタイムアウトによる自動停止 | 高 |
| #9 | 倫理審査対応の安全設計ドキュメント作成 | 高 |
| #10 | EMS歩行再現時の疲労感の有無を予備実験で確認 | 中 |

## 今後の予定

- **安全設計の強化**: ウォッチドッグタイマー、UDPタイムアウト、ハードウェア安全機構の実装 (#1, #7, #8)
- **出力波形の実測・検証**: オシロスコープによる安全性確認 (#2)
- **倫理審査**: 安全設計ドキュメント作成 → IRB申請・承認 (#9)
- **疲労感演出**: 予備実験で疲労感の有無を確認し、実験設計へ (#3, #10)
- **足裏振動のUnity側統合** (#6)
- **ユーザースタディの設計・実施**

## 先行研究

- Um, L. et al. (2024). **LegSense**: Inducing Walking Sensation in Seated VR by Electrical Muscle Stimulation. *ACM UIST 2024*.
- Takahashi, A. et al. (2022). Increasing a Seated Passenger's Walking Sensation Using EMS. *Frontiers in VR*.
- Ota, S. et al. (2024). The Effect of Electrical Muscle Stimulation on Foot Pressure Distribution and Walking Sensation in Passive Walking in Seated VR. *Frontiers in VR*.
- Battye, C.K. & Joseph, J. (1966). An investigation by telemetering of the activity of some muscles in walking. *Medical & Biological Engineering*.

## ライセンス

研究用プロジェクト。コードの再利用については著者にお問い合わせください。

## 著者

**遠藤 瀬音 / Endo Seno**
埼玉大学大学院 理工学研究科 数理電子情報系専攻（M1）
Parinya Lab
