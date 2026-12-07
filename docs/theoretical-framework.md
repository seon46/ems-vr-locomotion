# 理論的枠組み: EMSによる疲労感提示の研究上の位置づけ

> **Status**: Draft (2026-12-07)
> 指導教員との議論用ワーキングドキュメント

## 1. 研究の問い

座位VR歩行において、EMSによる疲労感の提示は体験のもっともらしさ（Plausibility Illusion）を高めるか？

## 2. 貢献の方向性

LegSense（Um et al., UIST 2024）が示した「座位でも歩行感覚を再現できる」という成果を前提に、**時間経過に伴う身体状態の変化**（疲労感）を加えることで、VR歩行体験の質的な拡張を目指す。

具体的には、Slater (2009, 2022) の **Plausibility Illusion（Psi）** のフレームワークに基づき、「長時間歩けば疲れる」という身体的期待を満たすことでPsiを強化する、という仮説を検証する。

## 3. 理論的背景

### 3.1 Plausibility Illusion（Psi）

Slater (2009) はプレゼンスを2つの直交する錯覚に分解した:

| | Place Illusion (PI) | Plausibility Illusion (Psi) |
|---|---|---|
| 定義 | 「そこにいる」という錯覚 | 「本当に起きている」という錯覚 |
| 成立条件 | ヘッドトラッキング等の感覚運動条件 | 意図的な設計が必要 |
| デフォルト | 典型的なHMD-VRでは成立しやすい | デフォルトでは低い |
| 崩壊後 | 感覚運動条件が維持されていれば再形成 | **一度崩壊すると再形成されない** |

Psiに寄与する3つの要因（Slater, 2022）:

1. **環境の反応性**: 環境が参加者の行動に反応する
2. **参加者への条件的参照**: 要素が参加者を認識し参照する
3. **期待の信頼性（credibility of expectation）**: 出来事が現実の期待と一致する ← **本研究が関わる要因**

Psiの崩壊例: ドラマーがビートとズレている、1980年代の劇場で誰もタバコを吸っていない等。いずれも「あるべきものがない」という不在の違反。

> **キーポイント**: Psiは「現実と同じ物理法則」を要求するのではなく、**その世界のルールとの整合性**を要求する。ファンタジー要素（ビルの間を泳ぐクジラ等）は受け入れられる。
>
> **参考文献**: Slater, M. et al. (2022). A Separate Reality: An Update on Place Illusion and Plausibility in Virtual Reality. *Frontiers in Virtual Reality*, 3, 914392.

### 3.2 Temporal Presence: 既存研究の限界

「時間的プレゼンス」を明示的に定義・測定した研究は、ほぼFrewen & Vincentのグループのみ:

- **Frewen et al. (2022)**: 教育VRの文脈で temporal presence を初提案
- **Vincent & Frewen (2023)**: VRスポーツ観戦で spatial / interpersonal / temporal の3次元でプレゼンスを測定。temporal presence = "this is happening now"（同時性の錯覚）
- **Frewen & Vincent (2024)**: ライブ vs 録画の比較。3D-VRは2Dタブレットより全次元でプレゼンスが高く、ライブ視聴はtemporal presenceをさらに高めた

**重要な区別:**

| | Frewenの temporal presence | 本研究が扱う時間性 |
|---|---|---|
| 本質 | 「この出来事は**今**起きている」 | 「自分は**さっきから歩き続けてきた**」 |
| 次元 | 時間軸上の**位置**の一致（同時性） | 時間軸上の**経過・蓄積**の知覚 |
| 問い | "when" | "how long" |
| 文脈 | 観戦（受動的） | 歩行（能動的・身体的） |

→ Frewenの枠組みはそのまま使えない。Psiの時間的整合性として位置づける方が適切。

### 3.3 VRにおける身体的疲労感の先行研究

疲労感に関する先行研究は**重量知覚に限定**されている:

- **Moosavi et al. (2023)**: pseudo-hapticフィードバックによる重量知覚。C/D比の操作で仮想物体の重さを錯覚させ、Borg CR10で手の疲労を測定。疲労感は実物と同等に生じた。
- **Galofaro et al. (2022)**: NMESによるハプティックフォースフィードバック。代謝消費と疲労知覚の両面で、電気刺激条件は実物の重量条件と有意差なし。

→ いずれも局所的・瞬間的な力覚。**歩行のように持続的な全身運動から来る蓄積的疲労感**は未探索。

### 3.4 EMS × VR × プレゼンスの先行研究

- **Khamis et al. (2019)**: ElectroCutscenes。VRゲームのカットシーンにEMSを追加し、知覚されたリアリズムとプレゼンスが有意に向上。
- **Hwang et al. (CHI 2024)**: ErgoPulse。生体力学シミュレーション + EMSで下肢への力覚フィードバック。
- **LegSense (Um et al., UIST 2024)**: 歩行感覚EMSにより、embodimentとpresenceがベースラインおよび振動条件より向上。

→ EMSがプレゼンスを高めること自体は示されている。しかし**疲労感の蓄積**がPsiに与える影響は誰も検証していない。

## 4. 本研究のギャップと仮説

### 2つのギャップの交差点

1. **Temporal presenceの研究は「同時性」に限定**: 身体状態の時間的変化は扱われていない
2. **VRにおける疲労感の研究は「重量知覚」に限定**: 歩行のような持続的活動に伴う蓄積的疲労は未探索

### 仮説

> EMSによる疲労感の提示は、VR歩行体験におけるPlausibility Illusion（Psi）を高める。
>
> 根拠: 「長時間歩いたら疲れる」はほぼ全員が持つ強固な身体的期待であり、これを満たすことはPsiの第3要因「期待の信頼性」を強化する。逆に、疲労感の欠如は「あるべき身体変化がない」という沈黙の違反として、Psiを漸進的に損なう可能性がある。

### 検証すべきリスク

- 参加者が「VRだから疲れなくて当然」と受け入れる可能性（ファンタジー受容と同様の構造）
- EMSによる刺激が「疲労感」ではなく「不快感」「違和感」として知覚される可能性
- 疲労感がPsiではなくembodimentに効いている可能性（切り分けが必要）

## 5. 論文での使い方（案）

- **イントロ**: プレゼンス研究は空間的な"being there"が中心 → Frewenらが時間的次元を提案したが同時性に限定 → 身体状態の時間的一貫性は未探索
- **フレームワーク**: SlaterのPsi（期待の信頼性）に乗せる
- **考察**: Frewenの"when"と本研究の"how long"を対比し、temporal presenceの拡張可能性を議論

## 6. 参考文献

- Slater, M. (2009). Place Illusion and Plausibility Can Lead to Realistic Behaviour in Immersive Virtual Environments. *Phil. Trans. R. Soc. B*, 364, 3549–3557.
- Slater, M. et al. (2022). A Separate Reality: An Update on Place Illusion and Plausibility in Virtual Reality. *Frontiers in Virtual Reality*, 3, 914392.
- Skarbez, R. et al. (2017). A Psychophysical Experiment Regarding Components of the Plausibility Illusion. *IEEE TVCG*, 23(4), 1322–1331.
- Vincent, A. & Frewen, P. (2023). Being Where, With Whom, and When It Happens: Spatial, Interpersonal, and Temporal Presence While Viewing Live Streaming of Collegiate Sports in VR. *Frontiers in Virtual Reality*, 4, 1167051.
- Frewen, P. & Vincent, A. (2024). Presence in Time: Watching Live and Recorded Sports in VR Increases Spatial, Interpersonal, and Temporal Presence. *Frontiers in Virtual Reality*, 5, 1432888.
- Moosavi, M. S. et al. (2023). Weight Perception Analysis Using Pseudo-Haptic Feedback Based on Physical Work Evaluation. *Frontiers in Virtual Reality*, 4, 973083.
- Galofaro, E. et al. (2022). Rendering Immersive Haptic Force Feedback via Neuromuscular Electrical Stimulation. *Sensors*, 22(14), 5069.
- Khamis, M. et al. (2019). ElectroCutscenes: Realistic Haptic Feedback in Cutscenes of VR Games Using EMS. *ACM VRST 2019*.
- Hwang, S. et al. (2024). ErgoPulse: Electrifying Your Lower Body With Biomechanical Simulation-based EMS Haptic System in VR. *ACM CHI 2024*.
- Um, J. et al. (2024). LegSense: Inducing Walking Sensation in Seated VR by Electrical Muscle Stimulation. *ACM UIST 2024*.
