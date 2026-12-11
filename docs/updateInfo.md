## 4.6.3（2026-12-11）

- 修正群P模式分身達到高潮時誤由本尊射精的問題，改為 **每個群P分身擁有獨立的 3D 射精與溢出模擬實例**（`src/ejaculation_liquid_runtime.inc`、`src/group_playback.inc`、`src/diagnostic.cpp`）：
  - 每個 `GroupPair` 持有獨立的 `EjaculationLiquid::Simulation` 與發射起點／地面高度，分身於各自高潮結束時從**該分身自己的龜頭／穴口／嘴角**噴射或溢出，並與該組配角身體碰撞貼附，不再觸發或拉扯本尊。
  - 合併本尊與所有活躍群P分身的流體網格於同一次 D3D11 自訂 HLSL 繪製中渲染，並擴大視錐標記範圍（最大 `36m`）避免多組分散時被裁切。
  - 同步重編更新 `EAI.Launcher.exe` 至 `4.6.3`。
- 通過 `4.6.3` Release 編譯（`Endfield.Interaction.dll`、`EAI.Launcher.exe`）、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.6.2 回退檔位於 `artifacts/rollback/4.6.2`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.6.2（2026-12-11）

- 徹底修正「主控僅陰莖顯示」在 Ryu 模型上未隱藏身體的問題，並新增 **群P模式 3D 射精／溢出液體連動**（`src/external_mesh.h`、`src/live_external_mesh.h`、`src/controlled_visibility_runtime.inc`、`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/group_playback.inc`、`src/diagnostic.cpp`）：
  - **Ryu 即時零縮放隱藏非陰莖子網格**：改由 `ExternalMesh::LiveBuffers` 於暫存副本中將 Ryu 非陰莖／睪丸子網格（`Mat00`～`Mat05`、`Mat08`，與 `Mat06_07` 零共用頂點）即時設為全 0 縮放並寫入 `.eai-live-buffer`（不覆蓋使用者的 `eai-live.json` 設定檔），同時若吸附跟隨啟用中則同步重載即時緩衝；切回其他模式或關閉時自動還原原模型。
  - **群P模式射精液體支援**：`GroupPair` 追蹤各自高潮爆發結束時機並於各自 `GroupScope` 內觸發 `TriggerEjaculationBurst`，`ResolveLiquidOrigin` 優先使用 `groupMainModel` 精準綁定該組分身的龜頭與穴口／嘴角位置，並於 `ejaculation_liquid.h` 加上 30cm 牽絲距離保護避免跨組拉扯。
  - 同步重編更新 `EAI.Launcher.exe` 至 `4.6.2`。
- 通過 `4.6.2` Release 編譯（`Endfield.Interaction.dll`、`EAI.Launcher.exe`）、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.6.1 回退檔位於 `artifacts/rollback/4.6.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.6.1（2026-12-11）

- 調整「互動與高潮設定」介面命名、新增全域「聲音連動開關」，並修正「主控僅陰莖顯示」D3D11 過濾條件（`src/ejaculation_liquid_d3d11.h`、`src/ejaculation_liquid_d3d11.cpp`、`src/controlled_visibility_runtime.inc`、`src/mouth_contact_runtime.inc`、`src/diagnostic.cpp`、`src/overlay_panel.h`、`src/overlay_panel.cpp`、`ui/index.html`、`ui/translations.tsv`）：
  - **介面更名與聲音總開關**：`高潮設定` 更名為 `互動與高潮設定`；`互動高潮自動連動` 更名為 `表情高潮連動`；`高潮聲音連動` 更名為 `互動聲音連動` 並於最上方新增持久保存的 `聲音連動開關`（關閉時立即靜音並停止所有互動人聲、啪啪聲、口交水聲與射精音效）。
  - **修正「主控僅陰莖顯示」未跳過身體子網格問題**：放寬 `ShouldSkipDraw` 對 `IB.ByteWidth`（改為 `>=` 以相容 16-byte 對齊或 R32 緩衝）與 `BaseVertexLocation` 的比對條件，並加入一次性診斷統計日誌（`[ControlledVis] PenisOnly stats`）。
  - 補齊中／英／日語翻譯並同步重編更新 `EAI.Launcher.exe` 至 `4.6.1`。
- 通過 `4.6.1` Release 編譯（`Endfield.Interaction.dll`、`EAI.Launcher.exe`）、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.6.0 回退檔位於 `artifacts/rollback/4.6.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.6.0（2026-12-11）

- 於「外部模型調整」新增 **「主控顯示模式」下拉式選單**（遊戲內懸浮面板與網頁介面同步，即時生效無須重載 EFMI）（`src/controlled_visibility_runtime.inc`、`src/ejaculation_liquid_d3d11.h`、`src/ejaculation_liquid_d3d11.cpp`、`src/diagnostic.cpp`、`src/overlay_panel.h`、`src/overlay_panel.cpp`、`ui/index.html`、`ui/translations.tsv`）：
  - **主控全部顯示**：完整顯示主控角色模型。
  - **主控頭部隱藏**：每幀縮放 `Bip001_Head` 隱藏主控頭部並與 VR 第一人稱模式協調還原。
  - **主控僅陰莖顯示**：透過下游 `System32\d3d11.dll` `DrawIndexed`／`DrawIndexedInstanced` 條件過濾（核對索引範圍與 `IB.ByteWidth`），在不影響 EFMI 空間辨識的前提下精準跳過非陰莖／睪丸子網格，完整保留 Ryu（`Mat06_07`／`Mat06`+`Mat07`）與 `endmin dih out`（`Component 9 / dih`、`weap`）的陰莖與睪丸渲染、貼圖、陰影與彎曲縮放。
  - **主控不顯示**：停用主控全部 `UnityEngine.Renderer`（保持 `Bip001` 骨架持續運作，互動動畫、吸附與射精液體不受影響），切回其他模式或換角時自動還原。
  - 補齊中／英／日語翻譯並同步重編更新 `EAI.Launcher.exe` 至 `4.6.0`。
- 通過 `4.6.0` Release 編譯（`Endfield.Interaction.dll`、`EAI.Launcher.exe`）、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.5.4 回退檔位於 `artifacts/rollback/4.5.4`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.5.4（2026-12-11）

- 重整遊戲內懸浮面板與網頁介面之「高潮設定」與「表情進階設置」分頁與子選單結構（`src/overlay_panel.cpp`、`ui/index.html`、`ui/translations.tsv`、`src/language_catalog.h`、`ui/language-catalog.js`）：
  - **分頁更名與換位**：「聲音設定」更名為「高潮設定」並移至右上第四格；「表情設定」更名為「表情進階設置」並移至左下第一格。
  - **高潮設定分頁整合**：第一排為「免插入自動累積高潮」；其下依序歸類「高潮表情連動」（原「互動連動與重置」自表情分頁移入）、「高潮聲音連動」（依序為人聲選單、人聲音量、啪啪聲音量、口交水聲音量、射精音效音量［原高潮音效音量］）、「高潮射精連動」（「高潮射精連動」開關與自外部模型頁面移入的「測試射精效果（黏稠拉絲）」按鈕）。
  - **外部模型調整精簡**：將「重新掃描」直接併入「外部模型調整」區塊，移除獨立的「模組掃描」折疊選單。
  - 補齊新介面文字的英日語翻譯並同步重編更新 `EAI.Launcher.exe` 至 `4.5.4`。
- 通過 `4.5.4` Release 編譯（`Endfield.Interaction.dll`、`EAI.Launcher.exe`）、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.5.3 回退檔位於 `artifacts/rollback/4.5.3`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.5.3（2026-12-11）

- 於「聲音」分頁（遊戲內懸浮面板與網頁介面）新增 **「高潮結束自動射精連動」開關**（`src/diagnostic.cpp`、`src/ejaculation_liquid_runtime.inc`、`src/overlay_panel.h`、`src/overlay_panel.cpp`、`ui/index.html`）：
  - 預設開啟並自動保存至設定檔（`sound_settings.climax_liquid_link`）；關閉後高潮結束不再自動觸發射精／溢出效果，外部模型頁面的手動測試按鈕仍可照常使用。
  - 同步重編並更新 `EAI.Launcher.exe` 至 `4.5.3`。
- 通過 `4.5.3` Release 編譯（`Endfield.Interaction.dll`、`EAI.Launcher.exe`）、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.5.2 回退檔位於 `artifacts/rollback/4.5.2`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.5.2（2026-12-11）

- 微調 D3D11 自訂 HLSL 液體不透明度與停留淡出節奏（`src/ejaculation_liquid_d3d11.cpp`、`src/ejaculation_liquid.h`、`src/diagnostic.cpp`）：
  - **約 60% 不透明度柔透水光**：調整主體基礎不透明度至 `0.36`～`0.58`、收斂 Fresnel 邊緣與高光透明度上限至 `0.74`，呈現約 60% 不透明的半透水潤乳白質感，底層膚色／髮色可柔和透出且不失濕亮反光。
  - **約 7 秒後平滑淡出**：將射出與溢出液絲／液滴的停留壽命統一調整為約 `9.6`～`11.2` 秒（身體貼附上限 `11.5` 秒），並拉長淡出區間至 `3.5` 秒（約 7 秒起開始以透明度平滑淡出消失，且不再驟然縮細）。
- 通過 `4.5.2` Release 編譯、`ejaculation_liquid_tests`、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.5.1 回退檔位於 `artifacts/rollback/4.5.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.5.1（2026-12-11）

- 修正射精起點與龜頭出口偏移問題，並完整支援 **Ryu** 與 **endmin dih out** 兩種模型的即時尺寸／位置／旋轉縮放連動（`src/mouth_contact_runtime.inc`、`src/ejaculation_liquid_runtime.inc`、`src/ejaculation_liquid.h`、`src/diagnostic.cpp`、`src/ejaculation_liquid_tests.cpp`）：
  - **修復待機時 `MouthInverseBind` 空指標錯誤**：原本 `MouthInverseBind` 固定讀取雙人動畫用的 `pose.model`，在待機或手動測試時為空值而失敗，導致退回骨盆估算偏移並重複輸出 `Invocation failed: GetComponentsInChildren`；現改為接受當前主控模型的 `ModelGo`，待機與雙人動畫皆能精準綁定真實龜頭出口。
  - **Ryu 與 endmin dih out 雙模型自動探索與即時縮放追蹤**：未手動掃描外部模型時自動載入目錄並支援 `Component 10 Ryu Mat06/Mat06_07` 與 `Component 9 / dih`／`weap`；每幀即時套用外部模型網格調整的縮放（`0.1x`～`3.0x`）、位移、旋轉與 `followRotation` 彎曲，讓龜頭出口與穴口溢出半徑隨陰莖大小同步精準移動，切換模型重掃時自動重綁。
- 通過 `4.5.1` Release 編譯、`ejaculation_liquid_tests`（新增 `TestGlansTipLiveScaling` 驗證 `0.5x`／`2.0x` 縮放與位移追蹤）、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.5.0 回退檔位於 `artifacts/rollback/4.5.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.5.0（2026-12-10）

- 全面重構 3D 射精與溢出液體渲染管線為 **原生 D3D11 自訂 HLSL 二次元黏稠半透明水光著色器＋連續平滑漸細 3D 流體網格**，徹底告別 Unity 內建霧面球體／棒狀拼湊外觀，並完整相容 2D 桌面與 VR 真雙眼立體深度遮擋（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_d3d11.h`、`src/ejaculation_liquid_d3d11.cpp`、`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`、`src/ejaculation_liquid_tests.cpp`、`CMakeLists.txt`）：
  - **自訂 HLSL 5.0 二次元黏稠液體著色器**：於 `System32\d3d11.dll` 攔截單一透明標記繪製（`HGRP/Effect/VFXAdvance` 標記＋唯一 4×4 `RenderTexture` 識別，不衝突 EFMI 且零額外碰撞體），直接於終末地真實 Linear HDR 場景色緩衝與硬體深度緩衝（自動偵測 Reverse-Z 與 RenderTexture Y-Flip）內繪製液體；呈現「細絲微透、厚滴濃白」的厚度驅動真半透明混合、明亮奶油白 Fresnel 邊緣光暈與銳利濕潤雙高光（經終末地 ACES 色調映射與 Bloom 自然發亮）。
  - **Catmull-Rom 連續平滑漸細 3D 流體網格**：以 2 倍 Catmull-Rom 曲線細分產生 10 邊連續漸細黏稠液絲、圓潤淚滴端蓋、穴口／嘴角張開牽絲底盤、沿角色臉／髮／身體法線貼合壓扁的二次元流掛帶狀與有機波形積液，並自動驗證 100% 外向三角面繞向。
  - **VR 真雙眼立體支援與自動容錯**：依 Viewport 尺寸自動切換左右眼非對稱投影矩陣；若特定地圖未能攔截標記，自動嘗試 `HGRP/LitForward` 標記並保留原有 Unity 3D 池退路。
- 通過 `4.5.0` Release 編譯、`ejaculation_liquid_tests`（含 `d3dcompiler_47.dll` 實機 HLSL 5.0 編譯驗證、Reverse-Z／Y-Flip 矩陣驗證與三種噴發模式 100% 外向網格驗證）、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`（尚未於遊戲實機驗證）。
- 4.4.0 回退檔位於 `artifacts/rollback/4.4.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.4.0（2026-12-10）

- 升級 3D 液體系統為 **二次元高亮度暖乳白＋半透明外暈雙層材質** 與 **搭檔臉部／頭髮／身體貼附滑落系統**（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **搭檔身體碰撞貼附與表面滑落**：即時追蹤搭檔頭部（臉／髮）、胸口、骨盆與左右大腿骨架碰撞體，射出或溢出的液體碰到角色身體時會轉存該骨架局部座標、隨角色動作貼合移動，並沿表面法線壓扁成光滑流掛條紋、在重力下緩慢黏稠下滑並停留約 18～24 秒。
  - **二次元乳白＋半透明外暈雙層渲染**：主體池擴增至 144 支無碰撞膠囊＋72 顆球體（高亮度暖乳白 `HGRP/LitForward`，擺脫暗沉灰綠），另配 32 顆 `HGRP/Effect/VFXAdvance` 半透明乳白外暈球體提供柔和透邊；同步收緊鏈節最大拉伸使曲線更圓順自然。
  - **彎曲 Ryu 前端精準對齊**：`ResolveLiquidOrigin` 同步套用 `mouthContact.followRotation`，不論待機或互動彎曲都能精準對齊陰莖真實前端。
- 通過 `4.4.0` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.10 回退檔位於 `artifacts/rollback/4.3.10`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.10（2026-12-10）

- 修正站立待機時射精起點偏移與暗處發灰偏綠問題（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **待機自動載入 Ryu 精確頂點**：未播放雙人動畫時首次觸發即自動執行 `PrepareMouthGeometry()` 載入 Ryu 陰莖真實前端頂點座標，消除退回骨盆估算造成的偏移。
  - **HDR 暖乳白提亮**：將 `_BaseColor` 提亮至 HDR 暖奶油白 `{2.60, 2.50, 2.20}` 並提高 `_EmissiveColor` 至 `{1.20, 1.15, 0.98}`，克服暗綠環境光使液體呈現乾淨明亮的暖乳白色。
- 通過 `4.3.10` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.9 回退檔位於 `artifacts/rollback/4.3.9`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.9（2026-12-10）

- 修復 `4.3.8` 於 `HGRP/LitForward` 強制切換 `_SURFACE_TYPE_TRANSPARENT`／`renderQueue=3000` 導致液體隱形的問題，恢復 100% 可見並調亮為暖奶油乳白色（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **恢復已驗證可見的 `HGRP/LitForward` 管線**：移除不相容的透明關鍵字與 `renderQueue=3000` 覆寫。
  - **暖黃乳白提亮＋次表面透光感**：設定 `_BaseColor = {1.00, 0.97, 0.86, 1.00}` 搭配 `_EmissiveColor = {0.34, 0.32, 0.25, 1.00}`，讓液體呈現更白、略帶暖黃的奶油乳白光澤。
- 通過 `4.3.9` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.8 回退檔位於 `artifacts/rollback/4.3.8`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.8（2026-12-10）

- 調校 3D 射精液體色澤為更亮、略帶暖黃的乳白色並啟用 `HGRP/LitForward` 半透明混合（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **暖乳白提亮**：將 `_BaseColor` 調為暖象牙乳白 `{1.00, 0.98, 0.90, 0.68}`，並補上微弱暖白自發光（`_EmissiveColor`／`_EmissionColor`）避免陰影下偏暗發灰。
  - **半透明水感**：於新建的 `HGRP/LitForward` 材質上設定 `_SurfaceType=1`、`_BlendMode=0`、`_AlphaSrcBlend=5`、`_AlphaDstBlend=10`、`renderQueue=3000` 並啟用 `_SURFACE_TYPE_TRANSPARENT` 關鍵字，呈現水潤半透明效果。
- 通過 `4.3.8` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.7 回退檔位於 `artifacts/rollback/4.3.7`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.7（2026-12-10）

- 徹底消除 3D 射精液體的金屬水銀反光（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **改由 `HGRP/LitForward` Shader 新建乾淨材質**：不再複製寶箱材質實例（避免繼承隱藏的金屬 PBR 貼圖與金屬 Shader 關鍵字），直接以 `Material(shader)` 建立全新無金屬材質並套用乳白色與 `_Metallic=0`。
- 通過 `4.3.7` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.6 回退檔位於 `artifacts/rollback/4.3.6`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.6（2026-12-10）

- 徹底去除 3D 射精液體繼承自寶箱材質的金屬水銀感（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **動態列舉並置換所有金屬／PBR 貼圖槽**：透過 `Material.GetTexturePropertyNames()` 逐一列舉 `HGRP/LitForward` 的全部貼圖欄位，除底色貼圖套用 `Texture2D.whiteTexture`、法線貼圖清空外，其餘金屬／PBR／細節貼圖全面改綁 `Texture2D.blackTexture`（`R=0` 去金屬、`A=1` 保留濕潤光澤），並於診斷日誌輸出完整 Shader 屬性清單以便後續微調水感透明度。
- 通過 `4.3.6` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.5 回退檔位於 `artifacts/rollback/4.3.5`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.5（2026-12-10）

- 精準校正小穴溢出起點與黏附位置至「陰莖半徑外圍與小穴交界處」（`src/mouth_contact_runtime.inc`、`src/ejaculation_liquid.h`、`src/diagnostic.cpp`）：
  - **陰莖軸線與穴口平面交點**：改以陰莖中軸投射至穴口平面的交點作為中心（微外偏 `0.8cm`），不再懸空前移。
  - **陰莖半徑外圍圓周湧出＋鎖定黏附**：沿垂直陰莖軸線的下側與左右外圍圓周（半徑 `2.3cm`）生成溢出液絲與液滴，並在每條液絲上保存 `tetherOffset` 使黏附期間尾端緊貼陰莖外圍與穴口接縫，不再回吸至陰莖中軸內部。
- 通過 `4.3.5` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.4 回退檔位於 `artifacts/rollback/4.3.4`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.4（2026-12-10）

- 修復 `4.3.3` 改選 `HGRP/LitTransparent`（樹葉透明材質）導致 3D 液體隱形的問題，恢復採用已實機驗證可見的 `HGRP/LitForward` 並移除金屬貼圖與加上半透明水感混合（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **恢復 `HGRP/LitForward` 優先**：避開無法於 3D 基本體成像的 `HGRP/LitTransparent` 樹葉材質，確保 100% 可見與真實深度遮擋。
  - **去金屬＋半透明乳白水感**：清空繼承的 `_MaskMap`／`_NormalMap` 以徹底去除寶箱金屬水銀反光，套用 `_Metallic=0`、乳白半透明色（`alpha=0.72`）與 `SrcAlpha / OneMinusSrcAlpha` 混合。
- 通過 `4.3.4` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.3 回退檔位於 `artifacts/rollback/4.3.3`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.3（2026-12-10）

- 調整 3D 射精液體的高潮觸發時機與水感半透明乳白材質（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **高潮結束才射出／溢出**：改為僅在高潮爆發結束當下（與 `climaxBubble.wav` 同步）觸發射精或穴口／嘴角溢出，不再於高潮剛開始時提前觸發。
  - **去除金屬反光並改為水感半透明乳白**：優先選用 `HGRP/LitTransparent` 或非金屬 `HGRP/LitForward` 材質，並清空繼承自場景材質的 `_MaskMap`／`_ParamMap`／`_PBRMap`／`_MetallicGlossMap`／`_BumpMap`／`_NormalMap` 等金屬與法線貼圖，搭配半透明乳白混合（`alpha=0.76`、`SrcAlpha/OneMinusSrcAlpha`、`Metallic=0`）呈現水潤半透明白濁質感。
- 通過 `4.3.3` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.2 回退檔位於 `artifacts/rollback/4.3.2`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.2（2026-12-10）

- 強化穴口／嘴角溢出可見度與高潮尾聲補發（`src/ejaculation_liquid.h`、`src/mouth_contact_runtime.inc`、`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **穴口外緣雙股湧出**：將穴口溢出起點外推至 `4.5cm`（略下偏 `1.2cm`），並改為沿陰莖左右兩側（`±2.2~3.2cm`）同步湧出雙股加粗黏稠液絲與液滴，避免被骨盆／陰莖模型遮擋。
  - **嘴角外推**：嘴角溢出點外推至 `2.2cm`，避免貼近臉頰被遮擋。
  - **高潮尾聲補發（`climax_afterdrip`）**：除高潮爆發起點外，於高潮結束播放氣泡音（`climaxBubble.wav`）當下若仍處於體內／嘴部插入狀態，自動再補發一波濃稠溢出。
- 通過 `4.3.2` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.1 回退檔位於 `artifacts/rollback/4.3.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.1（2026-12-10）

- 修正 3D 射精液體的鏈節旋轉、乳白材質反光與本機部署路徑問題（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **修復水平／斜向拉絲直立成柱的旋轉錯誤**：`LiquidQuatFromY` 原先誤用 `PoseMath::Normalize`（會拒絕平方長度 `> 1.5` 的未正規化四元數），改為直接以實際長度正規化，使空中弧線與落地液絲正確貼合行進方向與地面。
  - **降低借用 `HGRP/LitForward` 材質金屬感**：補齊 `_MetallicScale`、`_MetallicRemapMin/Max` 與 `_SmoothnessRemapMin/Max` 調校，呈現更自然的乳白濕潤反光。
  - **修正本機部署路徑**：確認將 `Endfield.Interaction.dll` 正確更新至 `native/windows-x64/Endfield.Interaction.dll`（並清除前次誤放於根目錄的多餘副本），確保穴口溢出、嘴角溢出與高潮自動觸發於實機生效。
- 通過 `4.3.1` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.3.0 回退檔位於 `artifacts/rollback/4.3.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.3.0（2026-12-10）

- 升級 3D 射精液體系統，新增 **體內穴口溢出／嘴角溢出／體外拋物線自動切換** 與 **高潮自動觸發**（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/mouth_contact_runtime.inc`、`src/diagnostic.cpp`）：
  - **體內穴口溢出模式（`PelvisOoze`）**：於骨盆／穴口吸附且偵測到插入（或陰莖前端位於穴口 8.5cm 內）時，自動改由配角穴口邊緣以低初速分 5 波緩慢湧出濃稠黏液，尾端長時間黏附穴口被重力拉細拉絲並斷裂滴落。
  - **嘴部嘴角溢出模式（`MouthOoze`）**：於嘴部吸附且偵測到插入口內時，自動改由配角左右嘴角同步緩慢溢出黏稠白絲與液滴，順著下巴拉絲垂落。
  - **體外拋物線射出模式（`ExternalShoot`）**：位於體外時維持原本由陰莖前端高速拋物線噴射 4 波黏稠液柱＋飛濺細滴＋射後垂絲的物理表現。
  - **高潮自動觸發**：當高潮進度條達到 100% 進入高潮爆發當下，自動依當下姿勢觸發對應模式（同時保留外部模型頁面的手動測試按鈕）。
- 通過 `4.3.0` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.10 回退檔位於 `artifacts/rollback/4.2.10`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.10（2026-12-10）

- 徹底解決 `4.2.1`～`4.2.9` 動態自建 `Mesh` 頂點緩衝於終末地 `HGRenderPipeline` 不出圖的問題，改用已實機驗證可見的 **無碰撞 3D Capsule＋Sphere 物件池搭配終末地 `HGRP/LitForward` 高光乳白材質**（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **無縫黏稠拉絲 3D 渲染**：72 支無碰撞 3D `Capsule` 依物理鏈節即時拉伸變細、旋轉對接成連續黏稠液柱，搭配 32 顆無碰撞 3D `Sphere` 呈現厚實前端液滴、飛濺細滴與落地水漬，並於建立時立即銷毀全部 `Collider` 確保零碰撞不推角色。
  - **100% 真實硬體深度遮擋＋原生 VR 雙眼**：直接套用已於 `4.2.8` 實機驗證可見的 `HGRP/LitForward` 高光乳白材質，可被前方角色／衣物／場景物件精準遮擋並吃得到場景真實打光。
- 通過 `4.2.10` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.9 回退檔位於 `artifacts/rollback/4.2.9`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.9（2026-12-10）

- 依 `4.2.8` 實機 A/B 驗證結果（確認 `HGRP/LitForward`＋`CreatePrimitive` 宿主可於終末地正常渲染並具真實深度遮擋），將 3D 射精液體改掛載於**已移除 `Collider` 的 `CreatePrimitive` 宿主**並移除診斷白球（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **零碰撞體積**：建立宿主時立即銷毀內建 `SphereCollider`，不再推動主控角色。
  - **高光濕潤乳白 `HGRP/LitForward` 材質**：保留不破壞管線關鍵字的安全調校並加上高光滑度與雙面保護（`_Smoothness=0.96`、`_Roughness=0.04`、`_CullMode=0`）。
- 通過 `4.2.9` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.8 回退檔位於 `artifacts/rollback/4.2.8`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.8（2026-12-10）

- 簡化 3D 射精液體材質調校（移除可能破壞 `HGRP/LitForward` 狀態的關鍵字清除），並加入 12cm 內建球體 A/B 探針定位 `HGRenderPipeline` 渲染行為（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）。
- 通過 `4.2.8` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.7 回退檔位於 `artifacts/rollback/4.2.7`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.7（2026-12-10）

- 將 3D 射精液體切換至終末地 Forward／VFX／水體著色器通道，並補齊 `Mesh.GetIndexCount(0)` 驗證（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **改用終末地 Forward／VFX 材質（`HGRP/LitWater` → `HGRP/LitForward` → `HGRP/LitEffect` → `HGRP/Effect/VFXBaseV2` → `HGRP/Unlit`／`HGRP/SingleColor` → `HGRP/LitTransparent`）**：避開延遲靜態道具（`HGRP/Lit`）與角色專屬緩衝（`HGRP/CharacterNPR_Skin`）的管線限制，改走原生 Forward／VFX `DrawRenderers` 通道以取得完整硬體深度遮擋與 VR 雙眼繪製，同時記錄場景材質著色器清單與 `idxCount`。
- 通過 `4.2.7` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.6 回退檔位於 `artifacts/rollback/4.2.6`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.6（2026-12-10）

- 修正 `4.2.5` 3D 射精液體因位於預設圖層 `0` 而被終末地 `HGRenderPipeline` 角色渲染通道過濾的問題（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **同步主控角色 `SkinnedMeshRenderer` 子物件的真實 `layer` 與 `renderingLayerMask`**：建立 3D 液體 `MeshRenderer` 時直接讀取主控角色運作中的 `SkinnedMeshRenderer` 圖層與 `renderingLayerMask` 並完整對齊，確保 `HGRP/CharacterNPR_Skin` 通道精準繪製液體網格並記錄配對結果。
- 通過 `4.2.6` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.5 回退檔位於 `artifacts/rollback/4.2.5`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.5（2026-12-10）

- 修正 `4.2.4` 複製靜態道具 `HGRP/Lit` 材質時雖然 `Renderer.isVisible=1` 仍未繪出像素的問題（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **改為複製動態角色材質（`HGRP/CharacterNPR_Skin`）並補齊頂點色 `Mesh.colors`**：避開終末地靜態道具 `HGRP/Lit` 材質的特殊批次／消融狀態，改複製場景中已確認正常繪製的動態 `HGRP/CharacterNPR_Skin`（次選 `HGRP/Factory/LitFactoryTubeWater`／`HGRP/WaterForwardRendering`）材質實例，同時為所有頂點寫入純白不透明頂點色 `(1,1,1,1)` 並記錄場景水體材質清單與第 15 幀 `boundsExt`。
- 通過 `4.2.5` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.4 回退檔位於 `artifacts/rollback/4.2.4`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.4（2026-12-10）

- 修復 `4.2.3` 複製到 Unity Built-in `Standard` 著色器被終末地 `HGRenderPipeline` 略過導致液體不顯示的問題（`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **移除 Built-in `Standard` 路徑，改用場景運作中的 `HGRP/Lit` 材質搭配 `Texture2D.whiteTexture`**：以 `Texture2D.whiteTexture` 取代 `null` 綁定基底／遮罩貼圖，同時搭配停用 `_NORMALMAP` 關鍵字與完整 `Mesh.tangents`，確保終末地 SRP 管線穩定繪製純白高光 3D 液體，並於第 15 幀記錄 `Renderer.isVisible` 供驗證。
- 通過 `4.2.4` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.3 回退檔位於 `artifacts/rollback/4.2.3`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.3（2026-12-10）

- 修正 `4.2.2` 3D 射精液體仍因法線貼圖關鍵字與缺少切線導致不可見的問題（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **優先複製 Unity `CreatePrimitive` 預設乾淨材質並停用 `_NORMALMAP` 關鍵字**：避免複製場景物件材質並清空 `_NormalMap` 時因殘留 `_NORMALMAP` 關鍵字與缺少 `Mesh.tangents` 產生 `NaN` 法線；同時補齊 3D 網格切線陣列（`Mesh.set_tangents`）、保持圖層為預設可見層 `0`、微調液體半徑比例（`1.45x`），並於日誌補記 `Mesh.bounds`、`activeInHierarchy` 與 `Renderer.isVisible` 供即時驗證。
- 通過 `4.2.3` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.2 回退檔位於 `artifacts/rollback/4.2.2`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.2（2026-12-10）

- 修復 `4.2.1` 原生 3D 射精液體網格不可見的問題（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **克隆場景內運作中的 `HGRP/Lit` 實體材質**：修正 `4.2.1` 直接以 `new Material(HGRP/Lit)` 建立空材質導致終末地 `HGRenderPipeline` 混合模式／關鍵字未初始化而不出圖的問題；改為搜尋並複製場景中已啟用的不透明 `HGRP/Lit` 材質實例、清除繼承貼圖（`_BaseMap`/`_NormalMap`/`_MaskMap` 等）並調校為純淨高光乳白色（同時關閉背面剔除 `_CullMode=0` 與補上 UV0）。
  - **修正 3D 管狀三角形繞序與局部座標系**：修正管身與前後端帽在 Unity 左手座標系下的順時針外向繞序（避免背面剔除），並將網格頂點改為相對於陰莖前端的局部座標、直接把 `GameObject.transform.position` 同步至發射點並對齊主控角色圖層，確保視錐裁切與光照探針正確運作。
- 通過 `4.2.2` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.2.1 回退檔位於 `artifacts/rollback/4.2.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.1（2026-12-09）

- 將測試版射精黏稠拉絲升級為 **Unity 原生 3D 實體網格渲染（`MeshFilter` + `MeshRenderer`）與終末地 PBR 濕潤乳白材質**（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/diagnostic.cpp`）：
  - **真實硬體深度遮擋與 VR 雙眼原生支援**：即時生成平滑法線 3D 管狀拉絲與液滴三角網格並直接送入終末地 `HGRenderPipeline` 渲染，前方角色、肢體、衣物與場景物件會自然精準遮擋液體，同時於桌面與 VR 雙眼立體模式原生同步呈現。
  - **終末地 PBR 高光濕潤乳白材質**：自動掃描終末地已載入水體／PBR 著色器並複製 `HGRenderPipelineAsset` 預設 `Lit` 材質，調校為高不透明度乳白本體（`_BaseColor`）搭配高光滑度（`_Smoothness = 0.96` / `_Roughness = 0.04`）與清漆高光（`_CoatMask = 1.0`），即時反映遊戲內真實光照、環境反射與陰影。
- 通過 `4.2.1` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機深度遮擋與材質光澤表現待遊戲內上機確認。
- 4.2.0 回退檔位於 `artifacts/rollback/4.2.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.2.0（2026-12-09）

- **新增測試版「射精液體效果（黏稠拉絲＋重力下落）」**（`src/ejaculation_liquid.h`、`src/ejaculation_liquid_runtime.inc`、`src/overlay_panel.h`、`src/overlay_panel.cpp`、`src/diagnostic.cpp`、`ui/index.html`）：
  - **即時追蹤陰莖前端射出**：自動對齊 Ryu 外型（含網格變形與骨盆動畫）的陰莖前端世界座標與朝向（未裝備時自動退回骨盆前方），按下按鈕即連續脈動射出 4 波液體。
  - **3D 黏稠拉絲物理與重力下落**：以彈黏性鏈節模擬主液柱前端厚滴、中段隨距離拉細的黏稠拉絲、尾端短暫黏附拉扯後斷裂下墜，以及射後垂掛於前端緩慢拉長滴落的殘留拉絲，並支援落地貼地漸隱。
  - **高光半透明即時渲染與測試按鈕**：透過 32-bit 逐像素 Alpha 疊層以 60 FPS 呈現乳白半透明與濕潤反光高光（並跟隨自由相機 3D 視角投影）；測試按鈕「測試射精效果（黏稠拉絲）」置於「外部模型調整」頁面下方。
- 通過 `4.2.0` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機液體發射位置、拉絲粗細與光澤效果待遊戲內上機測試微調。
- 4.1.2 回退檔位於 `artifacts/rollback/4.1.2`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.1.2（2026-12-09）

- 修正自由相機於遊戲視窗失去焦點（Alt-Tab／切到其他視窗）時自動關閉的問題，並將「啟用角色動畫互用」改為預設勾選（`src/free_camera_runtime.inc`、`src/diagnostic.cpp`、`src/overlay_panel.h`、`ui/index.html`、`src/runtime_simulation_tests.cpp`）：
  - **切換視窗保留自由視角原角度**：視窗失焦時僅清除按鍵與滑鼠殘餘輸入、維持自由相機啟用並鎖定原本位置與角度，切回遊戲視窗後無需重開即可從原角度繼續操作。
  - **預設啟用角色動畫互用**：將 `partnerAnimationReuse` 預設改為 `true`（同步升級 `ui_schema = 19` 與網頁／懸浮面板預設勾選狀態），讓匯入與配對動畫預設可套用到所有相容角色。
- 通過 `4.1.2` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.1.1 回退檔位於 `artifacts/rollback/4.1.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.1.1（2026-12-09）

- 修復 GitHub Release 自動打包漏掉 `native/windows-x64/openxr_loader.dll` 導致下載 Release 壓縮包的玩家勾選 VR 模式直接顯示「起動失敗」的問題（`.gitignore`、`.github/scripts/package.py`、`src/launcher_window.inc`）：
  - **Git 追蹤與打包驗證**：於 `.gitignore` 放行 `native/windows-x64/openxr_loader.dll`，並於 `.github/scripts/package.py` 強制將該檔案納入 Windows x64 發布壓縮包與 PE 架構檢查。
  - **啟動失敗錯誤清楚顯示**：修正啟動器在發生錯誤時因自動捲動至 `host.log` 底端而遮蔽錯誤訊息的問題，改於底端附加錯誤摘要並直接彈出錯誤提示視窗。
- 通過 `4.1.1` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 4.1.0 回退檔位於 `artifacts/rollback/4.1.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.1.0（2026-12-09）

- **全新第一人稱 VR 沉浸式身體控制與即時胸部觸碰物理互動**（`src/vr_math.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/breast_physics.h`、`src/breast_physics_runtime.inc`、`src/diagnostic.cpp`）：
  - **主控頭部精準雙眼視角與頭部隱藏**：切換至「第一人稱（角色頭部）」模式時，直接鎖定主控角色（如 Ryu）`Bip001_Head` 雙眼位置與胸腔方向作為視角基準（站姿、坐姿、俯身、躺姿皆能對齊雙眼），並自動將主控頭部縮放隱藏避免穿模遮擋，退出第一人稱或關閉 VR 時自動還原。
  - **雙手 VR 手把完整手臂 IK 接管（上臂／下臂／手掌）**：補齊左手 OpenXR Grip Pose 追蹤，在第一人稱 VR 模式下於動畫播完後直接以雙手 VR 手把驅動主控角色的左右上臂、下臂與手掌（完全接管雙臂不交由動畫覆寫），依真實手臂比例 1:1 映射並自動校準手掌朝向。
  - **即時 VR 雙手胸部觸碰互動**：於胸部物理系統新增左右獨立的軟組織觸碰彈簧（`TouchSpring`），當第一人稱 VR 雙手觸碰、按壓或撥動互動角色胸部時，左右胸會各自即時產生推擠位移、抬升偏轉與彈性回彈晃動（即使未手動勾選胸部物理，第一人稱 VR 雙手觸碰也會自動生效）。
- 通過 `4.1.0` Release 編譯、`vr_math_tests`、`breast_physics_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機第一人稱雙眼位置、雙臂手把控制與胸部觸碰手感待頭顯上機確認。
- 4.0.0 回退檔位於 `artifacts/rollback/4.0.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 4.0.0（2026-12-09）

- **正式推出 OpenXR 同幀真雙眼立體 VR 大改版，並補齊三語使用手冊 VR 操作專節**（`module.json`、`src/diagnostic.cpp`、`README.md`、`README.en.md`、`README.ja.md`）：
  - **同幀真雙眼立體渲染與零崩潰架構**：以兩台獨立 `HGAdditionalCameraData` 雙眼相機交由 Unity 原生渲染迴圈同幀繪製至 **HDR 16-bit 浮點離屏緩衝（`ARGBHalf`）**，支援完整原生解析度與 FXAA 空間抗鋸齒；透過動態掛鉤 `HGCamera` 投影管線精準注入各眼 OpenXR 非對稱視野與傾角光學，消除 360° 轉頭變形，並搭配 Pose 鎖定 TimeWarp 提供穩固 1:1 臨場感。
  - **完整 VR 手把操作與跨頭顯相容**：內建視線自由移動、段落／平滑轉向、右握鍵抓世界微調、左握鍵切換純淨觀賞、VR 空間懸浮 EAI 面板與雙手雷射點擊，全面相容 Meta Quest 3 / 3S / 2 / Pro、PICO 4 / Ultra、Valve Index 等 OpenXR 頭顯；關閉啟動器「VR 啟動模式」時與一般模式完全隔離。
  - **介面清理與使用手冊更新**：移除外部模型調整頁會引發崩潰的「停用橋接」按鈕，並於繁中／英文／日文 README 新增「VR 模式與操作」與 VR 排解問題說明。
- 通過 `4.0.0` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 3.18.1 回退檔位於 `artifacts/rollback/3.18.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.18.1（2026-12-09）

- 啟用 **HDR 16-bit 浮點離屏雙眼渲染緩衝（`RenderTextureFormat.ARGBHalf` / `R16G16B16A16_FLOAT`）** 以提升 VR 畫面暗部漸層、高光過渡與色彩細緻度（`src/diagnostic.cpp`、`src/vr_camera_runtime.inc`）：
  - 新增 `RenderTexture(int, int, int, RenderTextureFormat)` 建構子契約，優先以 16-bit 浮點 HDR 格式建立雙眼 `RenderTexture`，並保留自動退回標準 8-bit 緩衝的安全保護；輸出階段自動配合 D3D11 OpenXR sRGB Swapchain 完成硬體線性轉 sRGB。
- 通過 `3.18.1` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機 HDR16F 色彩亮度與畫質表現待頭顯上機確認。
- 3.18.0 回退檔位於 `artifacts/rollback/3.18.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.18.0（2026-12-09）

- **VR 同幀真雙眼立體模式正式定版，並以實機驗證舒適參數作為預設值**（`src/vr_math.h`、`src/overlay_panel.h`、`src/diagnostic.cpp`、`ui/index.html`）：
  - 在 `3.17.12` 透過動態掛鉤 `HGCamera` 投影管線成功消除 Meta Quest 3 360° 轉頭魚眼／拉扯變形後，將預設 **世界縮放** 調整為 **`3.00`**、預設 **瞳距倍率（IPD）** 調整為 **`0.15`**（並同步更新 `vr_schema = 5` 與網頁／懸浮面板預設值），新舊安裝均可直接獲得自然立體景深與空間感。
- 通過 `3.18.0` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests`、`eml_connection_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 3.17.12 回退檔位於 `artifacts/rollback/3.17.12`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.12（2026-12-09）

- 改以 IL2CPP 反射動態探索並掛鉤終末地 `HGCamera` 投影方法，針對 Meta Quest 3 非對稱／傾角光學精準注入雙眼投影矩陣（`src/vr_camera_runtime.inc`）：
  - **動態探索與安全修補 `HGCamera` 投影矩陣**：修正 `3.17.11` 靜態簽章未命中導致仍走對稱裁切的問題；改於執行期透過 `il2cpp_class_get_methods` 枚舉 `HGCamera` 所有投影／長寬比／視角常數方法簽章並依實際參數型別掛鉤 `BuildSceneRTAspectProjection` 與 `GetJitteredProjectionMatrix`。
  - **保留管線原生深度慣例與 Y 軸方向**：於 `PatchProjForVrEye` 保留 `HGRenderPipeline` 原本的近遠裁剪深度列與 D3D11 Y 軸符號，只精準覆寫雙眼非對稱水平／垂直光軸與焦距元素，同時記錄 Quest 3 實機雙眼 OpenXR 視野角、傾角四元數與原始／覆寫矩陣供驗證。
- 通過 `3.17.12` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機 Meta Quest 3 360° 轉頭零變形效果待頭顯上機確認。
- 3.17.11 回退檔位於 `artifacts/rollback/3.17.11`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.11（2026-12-09）

- 直接掛鉤終末地 `HGCamera` 投影管線以消除轉頭 360° 的魚眼／拉扯／呼吸變形感並對齊 GF2VR 原生非對稱光學（`src/vr_camera_runtime.inc`）：
  - **掛鉤 `HGCamera.BuildSceneRTAspectProjection` 與 `HGCamera.GetJitteredProjectionMatrix`**：透過 `HGCamera.m_AdditionalCameraData` 精準辨識兩台獨立 VR 雙眼相機（`Camera.main` 與 UI 相機完全走原始流程不受影響），在 `HGRenderPipeline` 內部直接注入各眼真實 OpenXR `views[eye].fov` 的非對稱投影矩陣 `BuildUnityAsymmetricProjection`，並切換為 **1:1 無裁切直通 Blit（`BlitDirectEyeToRtv`）**，保留 100% 原生像素清晰度並徹底消除視野倍率誤差造成的魚眼／呼吸變形。
- 通過 `3.17.11` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機 360° 轉頭零變形與畫質效果待頭顯上機確認。
- 3.17.10 回退檔位於 `artifacts/rollback/3.17.10`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.10（2026-12-09）

- 自外部模型調整頁面移除「停用橋接」按鈕（`src/overlay_panel.cpp`、`ui/index.html`），保留「保存設定」與原本的參數／網格調整流程，避免誤觸造成遊戲崩潰。
- 通過 `3.17.10` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。
- 3.17.9 回退檔位於 `artifacts/rollback/3.17.9`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.9（2026-12-09）

- 大幅提升同幀真雙眼 VR 畫質與 1:1 身歷其境空間鎖定感（`src/vr_math.h`、`src/vr_openxr_runtime.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/diagnostic.cpp`）：
  - **高畫質與抗鋸齒**：將預設渲染解析度倍率由 `0.75` 提升至 **`1.0`（完整原生建議解析度，單軸上限放寬至 `2560`，透過 `vr_schema=4` 自動套用）**，並在獨立雙眼相機上啟用單通道空間抗鋸齒 **`FXAA`（`antialiasing=1`）**，消除低解析模糊與邊緣鋸齒且不引入時間殘影。
  - **1:1 真實世界空間感與 Pose 鎖定 TimeWarp**：記錄每幀實際渲染雙眼所用的 `XrPosef` 並精準傳給 OpenXR 合成層（頭部移動／轉頭時畫面穩固鎖定於 3D 空間不飄移）；同時直接從 `eyeCam[0]` 回讀 `HGRenderPipeline` 實際使用的 `projectionMatrix` 換算真實 `vfov` 與 `aspect` 餵給非對稱 Blit，並將雙眼相機 `nearClipPlane` 設為 `0.05m` 方便近距離貼近觀賞。
- 通過 `3.17.9` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機高畫質清晰度、空間臨場感與景深自然度待頭顯上機確認。
- 3.17.8 回退檔位於 `artifacts/rollback/3.17.8`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.8（2026-12-09）

- 徹底移除手動 `Camera.Render()` 以根除 `unityplayer.dll` 崩潰，並修復獨立雙眼相機對焦與比例問題（`src/diagnostic.cpp`、`src/vr_camera_runtime.inc`）：
  - **交由 Unity 原生渲染迴圈同幀繪製雙眼**：依 Windows 應用程式事件日誌確認先前 `0xC0000005` 皆源自腳本階段手動呼叫 `Camera.Render()` 重入 `unityplayer.dll` 渲染／剔除執行緒；本版改將兩台獨立 `HGAdditionalCameraData` 雙眼相機直接設為 `Camera.enabled = true`（`depth = -100 / -99`），由 Unity 原生渲染迴圈自動在安全階段繪製至雙眼 `RenderTexture`，腳本階段僅更新姿勢與視野，完全消除手動 `Camera.Render()` 重入風險。
  - **修正對焦與立體比例**：同時套用 `Camera.set_usePhysicalProperties(false)` 與 `Camera.ResetAspect()` 清除從主相機複製來的 16:9 比例與實體鏡頭焦距，搭配精算對稱視野（`RequiredSymmetricVfovDegrees`）與精準 OpenXR `XrFovf` 非對稱光軸 Blit，讓左右眼輕鬆對焦並呈現自然立體景深。
- 通過 `3.17.8` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機雙眼對焦、景深自然度與長時間零崩潰穩定度待頭顯上機確認。
- 3.17.7 回退檔位於 `artifacts/rollback/3.17.7`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.7（2026-12-09）

- 將獨立 `HGAdditionalCameraData` 雙眼相機升級為 **與 GF2VR 一致的原生非對稱光學投影＋`TailLateTick` 單次離屏渲染**（`src/diagnostic.cpp`、`src/free_camera_runtime.inc`、`src/vr_camera_runtime.inc`）：
  - **對齊 GF2VR 真實立體景深**：建立獨立雙眼相機時關閉 `Camera.usePhysicalProperties`（停用實體鏡頭焦距覆寫），並在無 TAA 抖動的獨立雙眼相機上直接套用 `BuildUnityViewMatrix`（`worldToCameraMatrix`）＋`BuildUnityAsymmetricProjection`（`projectionMatrix`）＋1:1 直通 Blit，消除 `Camera.aspect` 殘留比例與二次裁切造成的立體景深差異。
  - **提升長時間穩定度**：將雙眼離屏 `Camera.Render()` 從 `CinemachineBrain.PushStateToUnityCamera` 移至每幀僅觸發一次的 `CameraManager.TailLateTick` 尾端，並移除執行中反覆覆寫 `HGAdditionalCameraData` 的操作。
- 通過 `3.17.7` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機雙眼景深與長時間穩定度待頭顯上機確認。
- 3.17.6 回退檔位於 `artifacts/rollback/3.17.6`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.6（2026-12-09）

- 修正 `3.17.5` 在載入畫面提前建立雙眼相機且複製參考型別欄位造成的載入崩潰（`src/vr_camera_runtime.inc`）：
  - **純值型別白名單複製**：`CopyHgAdditionalCameraData` 改為僅複製安全的純數值設定欄位（`hgRenderPath`、`clearColorMode`、`backgroundColorHDR`、`enableAlpha`、`volumeLayerMask`、`probeLayerMask`、`flipYMode` 等），完全不與 `Camera.main` 共用任何參考型別物件，並關閉 `customRenderingSettings`／`antialiasing`／`allowDynamicResolution`／`hasPersistentHistory`。
  - **載入完成保護與失敗即時清理**：新增 `IsVrWorldReady()` 檢查 `SquadManager.get_isSquadLoading == false`，並於進入世界穩定 2.5 秒後才建立與呼叫離屏雙眼相機；若 `Camera.Render()` 發生異常則立即呼叫 `ReleaseVrDualEyeRts()` 銷毀離屏相機物件再回退，避免殘留物件觸發崩潰。
- 通過 `3.17.6` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機載入與獨立雙眼出圖效果待頭顯上機確認。
- 3.17.5 回退檔位於 `artifacts/rollback/3.17.5`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.5（2026-12-08）

- 實作 `HGAdditionalCameraData` 完整欄位複製，修復獨立離屏雙眼相機於 Endfield `HGRenderPipeline` 輸出黑屏的問題（`src/diagnostic.cpp`、`src/vr_camera_runtime.inc`）：
  - 透過 `Component.GetComponent(typeof(HGAdditionalCameraData))` 讀取 `Camera.main` 的真實管線設定，並經由 IL2CPP 欄位反射（`CopyHgAdditionalCameraData`）將 `hgRenderPath`、`clearColorMode`、`volumeLayerMask`、`probeLayerMask`、`m_RenderingPathCustomFrameSettings` 等實例欄位完整複製至兩台獨立雙眼相機。
  - 同時跳過私有歷史／除錯註冊欄位、將 `m_Camera` 重新指向各眼相機，並於獨立雙眼相機上關閉 `antialiasing`（停用 TAA／DLSS）、`allowDynamicResolution` 與 `hasPersistentHistory`，在不更動主相機 `targetTexture` 的前提下讓 `HGRenderPipeline` 正常繪製雙眼場景且避免景深／歷史緩衝異常。
- 通過 `3.17.5` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機雙眼出圖、景深自然度與穩定度待頭顯上機確認。
- 3.17.4 回退檔位於 `artifacts/rollback/3.17.4`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.4（2026-12-08）

- 修正 `3.17.3` 主相機離屏渲染造成的崩潰與景深異常，並解決 `3.17.2` 獨立雙眼相機黑畫面問題（`src/diagnostic.cpp`、`src/vr_camera_runtime.inc`）：
  - **為獨立離屏雙眼相機掛載 `HGAdditionalCameraData`**：解析並掛載 Endfield `HG.RenderPipelines.Runtime.dll` 內的 `HG.Rendering.Runtime.HGAdditionalCameraData`（保持 `GameObject` 啟用以完成管線初始化，僅將 `Camera.enabled` 設為 `false` 供手動 `Camera.Render()` 呼叫），使兩台獨立雙眼相機得以正確繪製場景，完全不再更動 `Camera.main.targetTexture`，徹底消除主相機 TAA／DLSS／景深緩衝切換造成的崩潰與景深不自然現象。
  - **安全回退保護**：若環境缺少 `HGAdditionalCameraData` 合約則安全回退至穩定的主畫面串流路徑，不觸碰主相機 `targetTexture`。
- 通過 `3.17.4` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機獨立雙眼出圖、景深自然度與穩定度待頭顯上機確認。
- 3.17.3 回退檔位於 `artifacts/rollback/3.17.3`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.3（2026-12-08）

- 修正 `3.17.2` 同幀真雙眼立體模式顯示黑畫面的問題（`src/vr_camera_runtime.inc`）：
  - Endfield 的 `HGRenderPipeline` 僅對掛有遊戲原生相機資料（`HGCameraData`）的 `Camera.main` 執行繪製，空白新建的離屏 `Camera` 會被管線略過而輸出全黑畫面。本版改回以 `Camera.main` 同幀依序渲染左右眼至 16 倍數對齊的雙眼 `RenderTexture` 池並立即還原主相機 `targetTexture`，同時保留 `3.17.2` 的全覆蓋對稱視野（`RequiredSymmetricVfovDegrees`）＋精準 OpenXR `XrFovf` 非對稱光軸 Blit 與 SRV 安全生命週期，兼顧正常出圖、精準對焦與穩定度。
- 通過 `3.17.3` Release 編譯、`vr_math_tests`、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機雙眼出圖、對焦感與穩定度待頭顯上機確認。
- 3.17.2 回退檔位於 `artifacts/rollback/3.17.2`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.2（2026-12-08）

- 修正 `3.17.1` 同幀真雙眼立體模式下的 **雙眼對焦偏移** 與 **切換渲染模式／場景轉換時的 `0xC0000005` 崩潰**（`src/vr_math.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/vr_math_tests.cpp`）：
  - **徹底修正雙眼對焦感**：兩台獨立離屏雙眼相機改以涵蓋左右眼全非對稱視錐的精算對稱視野（`RequiredSymmetricVfovDegrees`）搭配實際左右眼 IPD 位置與旋轉渲染，再由 D3D11 合成器依各眼真實 OpenXR `XrFovf` 做精準非對稱光軸對齊（`BlitSrvToRtv`），完全避開 Endfield `HGRenderPipeline` 內部 TAA 重建對稱投影導致的左右眼光軸偏差。
  - **修復雙眼 SRV 跨執行緒釋放競爭與載入保護**：切換渲染模式時保留已建立的離屏雙眼 RT／相機池，並改於 D3D11 Present 執行緒透過 `dualEyeClearPending` 安全釋放 SRV；於無主控角色或場景切換期間暫停離屏 `Camera.Render()`，同時補上 Swapchain 索引邊界檢查。
- 通過 `3.17.2` Release 編譯、`vr_math_tests`（新增全覆蓋對稱視野覆蓋驗證）、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機雙眼對焦感與長時間穩定度待頭顯上機確認。
- 3.17.1 回退檔位於 `artifacts/rollback/3.17.1`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.1（2026-12-08）

- 修正 `3.17.0` 同幀真雙眼立體模式下的 **瞳距／光軸偏移** 與 **奇數解析度／主相機渲染管線崩潰（`0xC0000094`）**（`src/vr_math.h`、`src/vr_openxr_runtime.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/diagnostic.cpp`、`src/vr_math_tests.cpp`）：
  - **獨立離屏雙眼相機（比照 GF2VR 隔離架構）**：建立兩組獨立隱藏 `Camera` 物件並透過 `Camera.CopyFrom(Camera.main)` 同步設定、各自常駐綁定雙眼 `RenderTexture`，不再反覆切換主相機的 `targetTexture` 與投影矩陣，同時將雙眼 Swapchain 與 `RenderTexture` 寬高對齊為 16 的倍數，避免 `HGRenderPipeline` 因奇數高度或解析度切換觸發整數除以零崩潰。
  - **修正雙眼瞳距與光軸對齊**：為每眼同步設定完整 `Transform`（保留各眼頭顯校準旋轉）、`Camera.fieldOfView`、`Camera.worldToCameraMatrix`（`BuildUnityViewMatrix`）、`Camera.projectionMatrix`（`BuildUnityAsymmetricProjection`）與 `Camera.ResetCullingMatrix()`，並於首幀自動回讀 `Camera.get_projectionMatrix` 檢查管線是否保留非對稱投影——若被管線覆寫為對稱投影，則自動改走非對稱視錐裁切 Blit 路徑，確保左右眼光軸與 FOV 精準對齊。
- 通過 `3.17.1` Release 編譯、`vr_math_tests`（新增視圖矩陣與 16 倍數解析度對齊驗證）、`panel_layout_tests`、`language_tests` 與部署檔案 SHA-256 核對；暫存建置目錄已移至 `artifacts/trash/`。實機雙眼瞳距與穩定度待頭顯上機確認。
- 3.17.0 回退檔位於 `artifacts/rollback/3.17.0`（排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.17.0（2026-12-08）

- 實作 **同幀真雙眼立體渲染（True Same-Frame Dual-Eye Stereo）並設為 VR 模式預設**，同時整合 **左／右食指板機點擊進遊戲** 與 **VR 專屬 1～9 動畫快捷欄**（`src/vr_math.h`、`src/vr_openxr_runtime.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/overlay_panel.h`、`src/overlay_panel.cpp`、`src/diagnostic.cpp`、`ui/index.html`）：
  - **同幀真雙眼立體（預設）**：每幀透過 Unity `Camera.main` 搭配兩張 `RenderTexture` 與各眼實際 OpenXR 非對稱投影矩陣（`BuildUnityAsymmetricProjection`）呼叫 `Camera.Render()`，於同一毫秒同時繪製左眼與右眼並透過 `GetNativeTexturePtr()` 直接提交至 OpenXR 雙眼 Swapchain，兼顧 GF2VR 級別的真實立體深度與防抖動表現（附「雙眼上下翻轉 (D3D11 RT)」開關，預設開啟；不支援時自動安全回退單眼 6DoF）。
  - **左／右食指板機直接進入遊戲**：浮空面板未開啟時，扣下左或右食指板機依雷射指向送出 Win32 滑鼠左鍵點擊，無須碰實體滑鼠即可點擊主畫面「進入遊戲」與遊戲內 2D 選單。
  - **VR 專屬 1～9 動畫快捷欄**：浮空 EAI 面板左側新增緊貼主面板的 1～9 格縱向動畫快捷按鈕（顯示編號、動作名稱與播放高亮），以板機直接點擊即可開始／停止對應的小鍵盤 1～9 配對動作（僅於 VR 浮空面板顯示，不影響桌面模式）。
- 通過 `3.17.0` Release 編譯、`vr_math_tests`（含 Unity 非對稱投影矩陣驗證）、`panel_layout_tests`、`language_tests` 與 6 項部署檔案 SHA-256 核對；暫存建置目錄（`eai-build-3.16.0`、`eai-build-3.17.0`）已移至 `artifacts/trash/`。同幀真雙眼實機立體效果與快捷欄操作待頭顯上機確認。
- 3.15.2 回退檔位於 `artifacts/rollback/3.15.2`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.15.2（2026-12-08）

- 修正進入 3D 世界後畫面劇烈抽蓄抖動，並新增雙手常駐 3D 雷射光束與專用浮空面板點擊處理（`src/vr_math.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/overlay_panel.cpp`、`src/diagnostic.cpp`）：
  - **消除畫面抽蓄**：VR 模式預設切換為最穩定的「單眼 6DoF 頭追」（避免遊戲內 TAA／DLSS 與交替眼幀序衝突），並移除每幀重複寫入相機的呼叫，改為僅在 `CinemachineBrain.PushStateToUnityCamera` 之後寫入一次（透過 `vr_schema=2` 自動套用至舊設定，仍可在面板手動切回立體模式）。
  - **常駐 3D 手把指示雷射**：在左右眼 OpenXR Swapchain 直接繪製雙手立體雷射光束（平常為亮青色、扣下左右食指板機變為亮橘色，指向浮空 EAI 面板時自動截斷停在準心位置）。
  - **修正浮空面板左右板機無法點擊**：浮空面板貼圖改由 D3D11 Dynamic Staging Texture 經 `CopyResource` 上傳至 OpenXR Quad Swapchain，並新增面板專用 `WM_APP+11` 指標與點擊訊息處理，不依賴 Windows 視窗焦點與 `SetCapture`，確保左／右食指板機可穩定點選按鈕、切換分頁、循環切換下拉項目與拖曳滑桿。
- 通過 `3.15.2` Release 編譯、`vr_math_tests`、`panel_layout_tests` 與 3 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.15.2`。頭顯實機雷射顯示、面板點擊與 6DoF 穩定度待上機確認。
- 3.15.1 回退檔位於 `artifacts/rollback/3.15.1`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.15.1（2026-12-08）

- 修正 VR 模式在主畫面／載入畫面卡住進不去與日誌洗版的問題（`src/diagnostic.cpp`、`src/vr_camera_runtime.inc`）：
  - 在 `Squad()` 與 `PumpVrRuntime()` 加入主控角色存在檢查（`Call(Main)`），於主畫面或載入畫面尚未進入遊戲世界前不存取未初始化的 `SquadManager.get_slotCount`，也不提早接手主畫面相機與 UI；進入 3D 世界後自動啟用 6DoF 自由相機、手把移動與右手 A 鍵浮空面板。
- 通過 `3.15.1` Release 編譯、`vr_math_tests` 與 3 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.15.1`。主畫面進入流程與 VR 實機體驗待上機確認。
- 3.15.0 回退檔位於 `artifacts/rollback/3.15.0`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.15.0（2026-12-08）

- 新增 VR 浮空 EAI 面板操作、修正下拉選單自動收起與立體模式掉幀問題（`src/overlay_panel.h`、`src/overlay_panel.cpp`、`src/vr_math.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/diagnostic.cpp`、`ui/index.html`）：
  - **VR 浮空 EAI 面板（OpenXR `XrCompositionLayerQuad`）**：
    - 按 **右手 A 鍵** 於右手位置產生面向使用者的浮空 EAI 面板（再按一次關閉）。
    - **左／右手手把指向面板** 會即時高亮懸停列並繪製發光準心（瞄準為青色空心環、點擊為亮橘色實心點）。
    - 扣下 **左／右板機鍵** 即可點擊按鈕、切換下拉項目與拖曳滑桿；指向面板時推左搖桿可上下捲動列表。
  - **修正下拉選單馬上收起**：為所有 `TrackPopupMenuEx` 呼叫加入開啟保護，避免面板每 100ms 定時更新呼叫 `SetWindowPos` 造成下拉選單立刻被關閉。
  - **修正同步成對立體／快速交替眼嚴重掉幀**：
    - 修正左右眼在每幀被重複翻轉兩次的 Bug（改為每幀只在 `PumpVrRuntime` 推進一次），並快取 `Camera.set_fieldOfView` 避免每幀重複反射寫入。
    - 精簡 Blit 著色器取樣次數（由 9-tap 降至 1-tap＋4-tap RCAS），並新增 **VR 渲染倍率**（預設 `0.85`，範圍 `0.50～1.20`）兼顧清晰度與流暢度。
- 通過 `3.15.0` Release 編譯、`vr_math_tests`（含射線與浮空面板交點測試）、`panel_layout_tests`、`language_tests` 與 6 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.15.0`。VR 浮空面板實機操作與立體幀率待頭顯上機確認。
- 3.14.0 回退檔位於 `artifacts/rollback/3.14.0`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.14.0（2026-12-08）

- 升級 VR 模式為完整自由相機＋GF2VR 手把移動體驗，並大幅改善轉頭同步與畫質（`src/vr_math.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`、`src/overlay_panel.cpp`、`ui/index.html`）：
  - **預設使用自由相機**：以 VR 模式進入場景後，預設採用「自由觀賞（自由相機預設）」錨點，可直接環繞與靠近角色觀賞。
  - **GF2VR 風格 OpenXR 手把移動**（相容 Quest／VDXR／Pico 4／Valve Index）：
    - **左搖桿**：沿頭顯視線方向自由移動（抬頭／低頭推動可同步上下移動）。
    - **右搖桿**：30° 段落轉向（可切換平滑轉向）。
    - **右握鍵（Grip）**：抓空氣拖動世界，輕鬆做近距離立體微調。
    - **左搖桿下壓**：視角置中並回到原始相機參考點（同 F7）。
    - **左握鍵（Grip）**：快速切換隱藏／顯示遊戲 UI。
  - **改善轉頭雙眼不同步**：為左右眼各自保存渲染當下的 `XrPosef` 供 OpenXR ATW 獨立重投影，並在同步成對立體模式鎖定同對頭姿以降低轉頭重影與抖動。
  - **畫質升級**：修正 `R8G8B8A8_UNORM` 寫入 `UNORM_SRGB` 造成的雙重 Gamma 發灰問題、升級 5-Tap Catmull-Rom 雙三次超採樣與 RCAS 抗振鈴銳化，並於 Num0／網頁面板新增 **1:1 方形高畫質視窗**（1440／1800／2160，關閉 VR 自動還原）、移動速度與轉向／抓世界開關及三語翻譯。
- 通過 `3.14.0` Release 編譯、`vr_math_tests`（含手把移動／段落轉向／抓世界單元測試）、`panel_layout_tests`、`language_tests` 與 6 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.14.0`。手把實機操作與畫面品質待頭顯上機驗證。
- 3.13.3 回退檔位於 `artifacts/rollback/3.13.3`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.13.3（2026-12-08）

- 修正 VR 模式下未手動點「連接遊戲入口」時只顯示 2D 平面畫面的問題（`src/diagnostic.cpp`、`src/vr_camera_runtime.inc`）：
  - 以啟動器 VR 模式啟動後，模組自動定時嘗試連接遊戲入口，無需手動點「連接遊戲入口」即自動接手 `Camera.main` 的 6DoF 頭追、左右眼立體視差與頭顯廣角 FOV，並於日誌記錄 `[VR] 6DoF VR camera active`。
- 通過 `3.13.3` Release 編譯、`vr_math_tests` 與 3 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.13.3`。頭顯實機 6DoF 沉浸效果待上機確認。
- 3.13.2 回退檔位於 `artifacts/rollback/3.13.2`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.13.2（2026-12-08）

- 修正 VR 雙眼無法聚焦／光學中心錯位問題（`src/vr_openxr_runtime.cpp`）：
  - `BlitSrvToRtv` 改以各眼實際 OpenXR 非對稱視場角（`XrFovf`）對映 Unity 對稱渲染畫面，使左右眼在正前方光學軸中心完全重合，並於著色器針對視場外圍補黑邊，消除原本約 10° 的雙眼水平重影。
- 通過 `3.13.2` Release 編譯、`vr_math_tests` 與 3 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.13.2`。頭顯實機合焦效果待上機確認。
- 3.13.1 回退檔位於 `artifacts/rollback/3.13.1`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.13.1（2026-12-08）

- 修正 VR 模式啟動後未自動接入 OpenXR 頭顯與 F8 快捷鍵未觸發的問題：
  - 以啟動器 VR 模式進入遊戲時自動啟用 OpenXR 連線，不再需要先手動點「連接遊戲入口」才開始串流。
  - 同時掛鉤 `IDXGISwapChain::Present` 與 `IDXGISwapChain1::Present1` 並過濾小尺寸副視窗，且在 Present 內直接響應 **F8** 切換串流、記錄首次 Present 與 OpenXR 狀態診斷日誌；進遊戲連接入口後自動同步接手 6DoF 立體相機追蹤。
- 通過 `3.13.1` Release 編譯、`vr_math_tests` 與 `panel_layout_tests` 驗證及 3 項部署檔案 SHA-256 核對；建置暫存目錄已移至 `artifacts/trash/eai-build-3.13.1`。頭顯實機連線與立體畫面待上機確認。
- 3.13.0 回退檔位於 `artifacts/rollback/3.13.0`（330 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.13.0（2026-12-08）

- 新增原生 OpenXR VR 模式支援：
  - **啟動器新增「VR 模式（OpenXR）」切換按鈕**（`EAI.Launcher.exe`）：開啟後以 VR 模式啟動遊戲並記住偏好，同時於啟動前確認 `openxr_loader.dll` 就緒並寫入 VR 啟動旗標；未勾選時完全不載入 OpenXR 或 DX11 掛鉤，與一般模式行為完全一致。
  - **OpenXR D3D11 串流與相機追蹤（`src/vr_math.h`、`src/vr_openxr_runtime.h`、`src/vr_openxr_runtime.cpp`、`src/vr_camera_runtime.inc`）**：以與 EFMI 相容的底層原生 `ID3D11Device` 建立 OpenXR Session 與雙眼 Swapchain，支援同步成對立體（防抖動）、快速交替眼、單眼 6DoF 頭追，以及跟隨相機（第三人稱）、第一人稱（角色頭部）、自由觀賞三種視角模式，並內建中心裁切與可調銳化著色器。
  - **Num0 面板與網頁面板整合**：於「自由相機」分頁新增「VR 串流（OpenXR）」區塊（含 F8 啟動／關閉、F7 視角置中、立體渲染模式、視角模式、隱藏遊戲 UI、跟隨俯仰角、世界縮放、瞳距倍率、銳化強度）與繁中／英／日三語翻譯；隨附官方 Apache-2.0 `openxr_loader.dll` 與 `OPENXR-LICENSE.txt`。
- 通過 EAI `3.13.0` Release 編譯、16 項 CTest 原生測試（含新增 `vr_math` 座標轉換／瞳距／置中／FOV 測試）、10 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入確認；建置暫存目錄已移至 `artifacts/trash/eai-build-3.13.0`。VR 頭顯實機串流與畫面表現尚待實機驗證。
- 3.12.5 回退檔位於 `artifacts/rollback/3.12.5`（328 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.12.5（2026-12-07）

- 變更個人資料保存位置：自本版起，玩家個人的配對動畫、設定、匯入動畫庫（`Animations/`）、`overlay-settings.json`、`launcher.json`、`ui-language.txt`、`Exports/`、`FbxImports/`、`SkeletonReferences/` 與 `Standalone/` 改存於 `%LOCALAPPDATA%\AnimationImporter\Endfield`（原為 `%LOCALAPPDATA%\BetterEndfield\Interaction`），由共用模組 `src/app_data_paths.h` 統一管理。
- 啟動器新增舊資料偵測與遷移精靈（`EAI.Launcher.exe`）：開啟啟動器時會檢查 `%LOCALAPPDATA%\BetterEndfield\Interaction` 是否仍有非空檔案並詢問是否遷移（支援繁中／英／日三語）：
  - 選擇「**是**」時自動將全部舊資料移至 `%LOCALAPPDATA%\AnimationImporter\Endfield`（若新目錄已有同名檔案則先備份至 `_MigrationBackup`），並清理空的舊 `Interaction` 目錄（保留 `BetterEndfield` 下其他無關資料夾）。
  - 選擇「**否**」時明確彈窗告知後果：新版將無法讀取舊路徑的配對動畫、九組預設、聲音／表情設定與已匯入動畫，啟動器遊戲路徑與語言設定也會重設，且日後產生新設定後再遷移會觸發衝突備份。
- 同步更新三語使用手冊（`README.md`、`README.en.md`、`README.ja.md` 與 `docs/` 對應檔）及 `README.preview*.md` 中的備份資料夾名稱說明。
- 通過 EAI `3.12.5` Release 編譯、15 項 CTest 原生測試（含 `runtime_simulation` 新增之空白與衝突合併遷移回歸測試）、8 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入確認；建置暫存目錄已移至 `artifacts/trash/eai-build-3.12.5`。啟動器實機彈窗互動待實際執行驗證。
- 3.12.4 回退檔位於 `artifacts/rollback/3.12.4`（243 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.12.4（2026-12-07）

- 修正群P模式（多P）下主控與分身（或相鄰分身）距離過近時互相干涉的問題：
  - 收緊 EFMI 空間辨識合併半徑：`third_party/efmi/Core/EFMI/SpatialIdentification.ini` 將 `$cfg_spatial_base_radius` 由 `3` 調為 `2`、`$cfg_spatial_cell_size` 由 `0.125` 調為 `0.0625`（60 FPS 下合併半徑由 `0.75 m` 縮小為 `0.25 m`），避免近距離的兩個主控模型被誤併為同一個 `MergedSkeleton` 槽位而互搶骨骼姿勢。
  - 收緊並隔離多實例陰莖追蹤緩衝配對：XXMI `d3d11.dll`（`third_party/efmi/patch_live_buffers.py`）將 `best_dist2` 搜尋半徑由 `2.5 m` 收緊為 `0.65 m`，並新增 `passthrough` 位置標記支援；EAI `group_playback.inc` 的 `PumpGroupPairs` 會於群P播放期間為主控本體（非單人播放時）與未啟用追蹤的群P分身送出零位元組 `passthrough` 排除標記，使最近鄰配對優先回傳未修改基準緩衝，避免靠近分身時誤借用他人的陰莖追蹤角度。
- 通過 XXMI `d3d11.dll` 編譯與 7 項 `Eai*` 匯出符號核對、EAI `3.12.4` Release 編譯、15 項 CTest 原生測試、7 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入確認；建置暫存目錄（`eai-build-3.12.4`、`xxmi-build-3.12.4`）已移至 `artifacts/trash/`。遊戲內近距離多P實機隔離效果尚待確認。
- 3.12.3 回退檔位於 `artifacts/rollback/3.12.3`（243 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.12.3（2026-12-07）

- 於 Num0「聲音設定」與網頁面板新增「免插入自動累積高潮」開關（`auto_climax_no_insert`，預設關閉，會自動保存）：開啟後，即使未啟用主控角色或未偵測到插入，只要自訂動畫正在播放就會自動累積高潮值，並同步驅動高潮表情連動、喘息人聲與高潮音效（嘴部吸附啟用時不重疊播放喘息）。
- 於 Num0「聲音設定」與網頁面板新增「人聲音量（%）」滑桿（`voice_volume`，0～100%，預設 100%，會自動保存），即時控制口交人聲（`oral.wav`）、喘息（`moan.wav`）與高潮人聲（`climax.wav`）音量，調為 0% 時靜音；同步補齊繁中／英／日三語翻譯。
- 通過 EAI `3.12.3` Release 編譯、15 項 CTest 原生測試、8 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入確認；建置暫存目錄已移至 `artifacts/trash/eai-build-3.12.3`。遊戲內實機表現尚待確認。
- 3.12.2 回退檔位於 `artifacts/rollback/3.12.2`（243 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.12.2（2026-12-07）

- 修正口部吸附（如佩麗卡）在陰莖仍貫穿口內時嘴巴反覆開合的問題：`RetainLipContact` 在已進入狀態下新增 `currentOpening` 參數，將垂直保持盒依實際張嘴幅度（`opening * 0.75 + 4 mm`）擴展，避免角色頭部或陰莖上下微幅晃動超出靜止唇高（~5.5 mm）時誤判脫離而閉嘴。
- 通過 EAI `3.12.2` Release 編譯、15 項 CTest 原生測試（含新增張嘴垂直偏移保持回歸測試）、5 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/eai-build-3.12.2`。遊戲內佩麗卡口部吸附穩定度尚待實機確認。
- 3.12.1 回退檔位於 `artifacts/rollback/3.12.1`（328 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.12.1（2026-12-07）

- 修正群P模式（多P）生成的配角胸部物理不會晃動的問題：為每個 `GroupPair` 新增獨立的 `BreastRuntime` 狀態，`BindBreast` 與 `PumpBreast` 於 `GroupScope` 中直接綁定各組 `groupPartnerModel` 並每幀更新，`BreastAnimationDetour` 亦同步透過 `ReplayGroupBreasts` 在動畫回呼重播所有群P組別的胸部目標旋轉與側躺位移；移除群P組別時會先還原並釋放胸部骨架控制權。
- 通過 EAI `3.12.1` Release 編譯、15 項 CTest 原生測試、5 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/eai-build-3.12.1`。遊戲內群P多組胸部晃動尚待實機確認。
- 3.12.0 回退檔位於 `artifacts/rollback/3.12.0`（328 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.12.0（2026-12-06）

- 新增高潮音效（射精泡泡）：將 `resource/audio/射精泡泡.mp3` 轉檔為 44.1kHz 16-bit 立體聲 PCM `native/windows-x64/audio/climaxBubble.wav`，於高潮結束時自動播放（支援單組與群P各組獨立播放，不受人聲開關限制），並於 Num0「聲音設定」與網頁面板新增可保存的「高潮音效音量（%）」滑條（含繁中／英／日語系）。
- 同步更新繁中／英文／日文三份使用手冊（`README.md`、`README.en.md`、`README.ja.md` 與 `docs/` 對應檔）之「聲音設定」說明。
- 通過 EAI `3.12.0` Release 編譯、15 項 CTest 原生測試、12 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/eai-build-3.12.0`；3.11.11 回退檔位於 `artifacts/rollback/3.11.11`（324 檔，排除 `mod/`、快取與日誌）。遊戲內高潮泡泡音效與音量調整尚待實機確認。

## 3.11.11（2026-12-06）

- 徹底修正群P主控分身於遠離鏡頭時切到 LOD1 導致消失的問題：`KeepGroupAppearance` 改於生成當下直接停用主控分身的 `LODGroup`（`set_enabled(false)`）並關閉所有 `lod1/lod2/lod3` `SkinnedMeshRenderer`、僅保留 `lod0` 常駐啟用，同時移除 `3.11.9 / 3.11.10` 的每幀 `ForceLOD(0)` 與每 1.5 秒渲染器排查輪詢（零每幀開銷）。
- 修正每 5 秒週期性卡頓：`fbx_import.inc` 的 `BlenderDisplayFolder()` 移除每 5000 ms 於持有 `gate` 鎖時重新掃描磁碟的計時器，改為僅在首次或設定變更時檢查。
- 改為每次啟動遊戲時自動清空重建 `Interaction.Diagnostics.log`（`std::ios::out | std::ios::trunc`），避免日誌無限累積至數百 MB。
- 通過 EAI `3.11.11` Release 編譯、15 項 CTest 原生測試、5 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/`。遊戲內主控分身遠距不消失與 5 秒卡頓消除尚待實機確認。
- 3.11.10 回退檔位於 `artifacts/rollback/3.11.10`（324 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.11.10（2026-12-06）

- 針對 `3.11.9` 實機日誌確認的「群P主控分身於玩家走到前景時 `vis` 由 `19` 切為 `30`、`max_inst` 掉為 `0`」現象，於 `group_playback.inc` 改為在 `PumpGroupPairs` 每幀對主控分身持續呼叫 `LODGroup.ForceLOD(0)`（防止遊戲自身 LOD 控制覆寫初始設定）。
- 修正 `Group main components` 的 `copy_managed_string` 回傳值判斷，並在 `Group main visibility` 細分輸出 `l0/l1/l2/l3` 各層可見渲染器數量，以利進一步核對。
- 通過 EAI `3.11.10` Release 編譯、15 項 CTest 原生測試、5 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/`。遊戲內主控分身遠離鏡頭是否不再消失尚待實機確認。
- 3.11.9 回退檔位於 `artifacts/rollback/3.11.9`（324 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.11.9（2026-12-06）

- 優化多實例陰莖吸附渲染效能：XXMI `d3d11.dll`（`third_party/efmi/patch_live_buffers.py`）改為每個追蹤槽位維護獨立動態 GPU 頂點緩衝（`D3D11_USAGE_DYNAMIC` + `MAP_WRITE_DISCARD`，每幀最多上傳 1 次，未追蹤實例直接沿用原始基準緩衝，不再於 draw call 之間覆寫共用 `DEFAULT` 緩衝）；同時快取 `ResourceOriginal_VS_CB`、`draw_call_instance_id` 指標（F10 重載自動失效）與 `CustomResource` 正規化路徑，消除每 draw call 全表掃描與 `GetFullPathNameW` 呼叫。
- 新增群P主控分身（`g->main`）消失排查診斷：`KeepGroupAppearance` 於首次生成時列出分身掛載的 Unity 元件類型與數量；`PumpGroupPairs` 於狀態變動時記錄各分身 `activeInHierarchy`、`SkinnedMeshRenderer.enabled` 與 `isVisible` 數量；`Attachment follow` 追蹤日誌新增 EFMI 單幀最大實例編號 `max_inst`，用以區分 Unity 端隱藏／近距透明與 EFMI 端繪製漏失。
- 通過 XXMI `d3d11.dll` 編譯與 7 項 `Eai*` 匯出符號核對、EAI `3.11.9` Release 編譯、15 項 CTest 原生測試、6 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/`。遊戲內效能改善與分身消失診斷紀錄尚待實機確認。
- 3.11.8 回退檔位於 `artifacts/rollback/3.11.8`（324 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.11.8（2026-12-06）

- 修正群P模式多實例陰莖吸附仍未生效的根本原因：XXMI `d3d11.dll`（`third_party/efmi/patch_live_buffers.py`）原本查表 `resource\efmiv1\original_vs_cb` 與 XXMI 實際註冊鍵名不符，且重複加上 `cb.offset / 4` 偏移，導致第二個分身生成後 `gpu_updates` 凍結；改為以後綴比對 `original_vs_cb`／`draw_call_instance_id`、直接以 `instance_id * 64` 讀取 `GetCachedData()`，並新增 `EaiSetMeshFollowCamera` 同時比對世界座標與 HDRP 相機相對座標，以及 `EaiGetMeshFollowDebug` 輸出追蹤命中診斷。
- 修正群P模式主控分身在特定角度或移動後整批消失的問題：EFMI `Core/EFMI/MergedSkeleton.ini` 的 `$merged_skeleton_instance_id` 直接取用大小為 `$max_instance_count * 4`（32 槽）的 `Pool_ObjectSpatialIdentity->Index`，當槽位編號 `>= 8` 時讀寫 `ResourceMergedSkeletonDataRW`（8 槽）越界導致骨骼矩陣全零而整隻消失；現已加入 `% $instance_count` 限界，`KeepGroupAppearance` 亦補上 `Renderer.set_localBounds` 後備解析。
- 通過 XXMI `d3d11.dll` 編譯與 7 項 `Eai*` 匯出符號核對、EAI `3.11.8` Release 編譯、15 項 CTest 原生測試、7 項部署檔案 SHA-256 核對及 `EAI.OfflineHost.exe` 載入驗證；建置暫存目錄已移至 `artifacts/trash/`。遊戲內群P多實例吸附與遠距離／移動不消失尚待實機確認。
- 3.11.7 回退檔位於 `artifacts/rollback/3.11.7`（324 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.11.7（2026-12-06）

- 修正多P模式分身陰莖吸附失效問題：於 XXMI `d3d11.dll`（`third_party/efmi/patch_live_buffers.py`）新增多實例空間配對追蹤接口（`EaiSubmitMeshFollowInstance`／`EaiSetMeshFollowBaseline`），繪製每個實例前依 EFMI `ResourceOriginal_VS_CB` 實例世界座標對應各自追蹤緩衝，未追蹤的實例由記憶體基準還原中性網格；`mouth_contact_runtime.inc` 移除多P分身跳過提交的短路並改用逐實例槽位送出。
- 修正多P模式主控分身於遠距離或特定角度消失的問題：`KeepGroupAppearance` 同步套用 `SkinnedMeshRenderer.set_updateWhenOffscreen(true)`、放大 `localBounds`（`±50 m`）、`Animator.set_cullingMode(AlwaysAnimate)` 與 `LODGroup.ForceLOD(0)`；`git-release/mod/Ryu Endmin EFMI/mod.ini` 的 `identification_min_components` 調降為 `1`（本機部署依規則未覆蓋 `mod/`）。
- 修正日文鍵盤（JIS）／微軟日文 IME 退出自由鏡頭後 `FreeCameraInput::blocked` 永久卡死導致 EAI 所有快捷鍵失效的問題：`AllReleased()` 改為僅檢查自由鏡頭實際控制鍵與快捷鍵，排除日文 IME／鎖定／修飾鍵碼，並於 `StopFreeCamera()` 加入 `600 ms` 保底解鎖逾時。
- 通過 XXMI `d3d11.dll` 編譯與 4 項匯出符號核對、EAI `3.11.7` Release 編譯、16 項 CTest 原生測試（含新增 JIS／IME 鍵碼不鎖死回歸測試）、4 組前端與多語系測試、11 項部署檔案 SHA-256 核對及隔離 `EAI.OfflineHost.exe` 啟動驗證；建置暫存目錄已移至 `artifacts/trash/`。遊戲內多P分身吸附、遠距離顯示與日文環境退出自由鏡頭尚待實機確認。
- 3.11.6 回退檔位於 `artifacts/rollback/3.11.6`（234 檔，排除 `mod/`、快取、個人工作台設定與日誌）。

## 3.11.6（2026-12-05）

- 群P模式移除吸附造成的主控全身旋轉，生成的主控會維持動畫原本的站位與朝向。對主控外型的 Unity LODGroup 固定使用第一層模型，避免距離拉遠時切到隱藏層。
- 16 項原生測試與離線主機檢查通過；遠距離顯示尚待遊戲實測。部署備份：`artifacts/rollback/3.11.5-before-3.11.6`。

## 2026-12-05 還原至 3.11.5

- 已還原 3.11.5，核對 233 個部署檔案。回退前備份在 `artifacts/rollback/3.11.3-before-restore-3.11.5`。

## 2026-12-05 回退至 3.11.3

- 已從原版備份回退並核對 233 個執行檔與資源，3.11.5 備份在 `artifacts/rollback/3.11.5-before-restore-3.11.3`。

## 3.11.5（2026-12-05）

- 保留 VMD 鞋頭與腳趾校正，移除播放時的腳踝補償。EAI 和 Blender 匯入恢復 3.11.3 的腳踝計算。若片段在 3.11.4 匯入，需重新匯入原始 VMD 才會更新已保存的腳踝軌道。
- 51 Hand job 兩個角色的左右腳踝已逐鍵對照 3.11.3；EAI、Blender 與 16 項原生測試通過。部署後核對 6 個檔案與離線主機，備份在 `artifacts/rollback/3.11.4-before-3.11.5`。

## 3.11.4（2026-12-05）

- VMD 播放保留角色鞋型，校正腳踝與腳趾旋轉。EAI 與 Blender 匯入都會保存腳趾基準；舊版 VMD 的固定腳趾軌道可直接播放。
- 已用 51 Hand job 的主控與配角 VMD 驗證 EAI 與 Blender 匯入；16 項原生測試、網頁測試與離線主機檢查通過。部署後核對 6 個檔案；回退備份為 `artifacts/rollback/3.11.3-before-3.11.4`。遊戲內外觀尚待確認。

## 3.11.3（2026-12-04）

- Num0 恢復原本的八分頁，啟動器移除版面選單。骨架、外部模型與吸附滑條保留正負微調按鈕。
- 已部署並核對 8 個檔案。15 項原生測試、網頁操作與語言測試及離線主機檢查通過。遊戲內尚待實測。回退位置為 `artifacts/rollback/3.11.2-before-3.11.3`。

## 3.11.2（2026-12-04）

- 骨架、外部模型及吸附 XYZ 滑條新增 −／＋ 微調按鈕，每次 0.1；整數服裝選項每次一格。支援兩種 Num0 面板與網頁面板。
- 已部署並核對 8 個檔案。15 項原生測試、網頁操作與語言測試、離線主機檢查通過；遊戲內尚待實測。回退位置為 `artifacts/rollback/3.11.1-before-3.11.2`。

## 3.11.1（2026-12-04）

- 啟動器可選新版四分頁或舊版八分頁，並記住選擇。新版 Num0 面板將操作集中在播放、角色、外型及工具，播放頁可直接選擇配對及操作時間軸。
- 已部署並核對 8 個檔案。15 項原生測試及離線主機檢查通過，尚未在遊戲內驗證。回退備份為 `artifacts/rollback/3.11.0-before-3.11.1`。

## 3.11.0（2026-12-04）

- 「已配對動畫」可將全部配對、各角色調整及所需來源片段匯出成 ZIP。匯入會追加配對，保留現有配對及快捷鍵。
- 「模組設定」新增群P模式，可在玩家所在位置逐組生成配對，切換互動角色後繼續新增，或倒序刪除。各組分開播放動畫、音效與高潮連動。生成組的貼合會繞接觸根部微調管理員模型朝向。
- 已部署至 EndfieldAnimationImporter 並核對 8 個檔案；回退備份為 `artifacts/rollback/3.9.5-before-3.11.0`。14 項原生測試及網頁測試通過。已模擬兩組匯入動畫持續循環、更換角色與倒序移除；已驗證 ZIP 跨資料夾匯入及 ID 衝突處理。遊戲內多人外型、貼合與混音尚待實測。

## 3.9.5（2026-12-03）

- 啟動器、Num0 與網頁面板加入日本語，語言選擇可保存。新增日文使用手冊。
- 14 項原生測試、網頁語言與介面測試通過。已核對 8 個部署檔案，並以離線宿主驗證三種語言跨啟動保存。回退檔位於 `artifacts/rollback/3.9.4-before-3.9.5`。遊戲內日文字形與版面尚待目視確認。

## 3.9.4（2026-12-03）

- 短暫脫離接觸時，呻吟聲延續 0.5 秒。外部模型面板新增全域外型快捷鍵開關，可繼續使用服裝滑條。

- 通過 14 項原生測試及網頁與語系測試，核對 17 個部署檔，離線驗證快捷鍵開關可跨啟動保存及還原。3.9.3 備份位於 `artifacts/rollback/3.9.3-before-3.9.4`。遊戲內聽感與快捷鍵尚待實測。

## 2026-12-03 回退至 3.9.3

- 已撤回 3.10.x 液體特效，恢復 3.9.3 執行檔及共用 EFMI 設定。3.10.3 回退檔位於 `artifacts/rollback/3.10.3`。

## 3.10.3（2026-12-03）

- 液滴由 EAI 依配對角色骨架定位，改在共用 EFMI 的 Present 階段畫到最終畫面。飛行液滴沿移動方向延伸，落地時變為扁平液滴。所有角色共用，無須修改外型 INI。

- 15 項測試通過；Direct3D 11 軟體繪製測試讀回兩種液滴各 60 個像素，清除後皆為 0。已核對 18 個部署檔及離線設定讀寫。3.10.2 回退檔位於 `artifacts/rollback/3.10.2`。遊戲內遮擋與外觀待確認。

## 3.10.2（2026-12-03）

- 液滴改用互動角色外型的渲染層，讓顯示該層的相機都能繪製。日誌新增液滴生成數、繪製提交數及骨架綁定狀態。

- 14 項原生測試通過，已核對部署的 15 個檔案及離線設定讀寫。回退檔位於 `artifacts/rollback/3.10.1`。遊戲畫面待驗證。

## 3.10.1（2026-12-03）

- 修正遊戲缺少內建球體或材質時，乳汁與潮吹完全無法顯示的問題。

- 14 項原生測試通過，含資源缺失時取得網格及材質、移除暫時球體的回歸測試。已部署並核對 15 個檔案，離線宿主設定讀寫通過。3.10.0 回退檔位於 `artifacts/rollback/3.10.0`。遊戲畫面待驗證。

## 3.10.0（2026-12-03）

- 表情連動新增乳汁與潮吹開關，液體跟隨角色與快感階段，停止或切換動作時清除。

- 已部署並核對 15 個檔案，14 項原生測試、網頁與語系測試通過。離線宿主已確認兩個開關可獨立保存。回退檔在 `artifacts/rollback/3.9.3`。遊戲內噴發位置與材質待目視確認。

## 3.9.3（2026-12-02）

- 側身時左右胸骨隨胸腔傾角向地面位移，最多 3 公分。回正時恢復原姿勢，胸部物理診斷顯示世界座標高度變化。
- 通過 14 項原生測試。以伊馮骨架模擬確認左右側躺及暫停時的位移、回正還原與重播無累積。2026-12-03 已部署並核對 15 個檔案及離線宿主設定讀寫。部署前回退檔位於 `artifacts/rollback/3.9.2-20261203`。遊戲內外型待目視確認。

## 3.9.2（2026-12-02）

- 胸部物理加入姿勢重力。角色側身時胸部朝地面下垂，暫停可保留該姿勢的下垂幅度，回正後恢復站姿。
- 14 項原生測試通過，含左右側身、暫停與回正；部署後核對 15 個檔案並驗證離線宿主。3.9.1 回退備份位於 `artifacts/rollback/3.9.1`。遊戲內幅度待實機確認。

## 3.9.1（2026-12-02）

- 將工作台「1-2 羞憤忍耐」的唇部前後與下排牙齒偏移設為保存的微調值。
- 九槽預設與保存的 JSON 逐欄一致。14 項原生測試通過，部署後核對 15 個檔案及離線宿主設定讀寫。3.9.0 回退檔位於 `artifacts/rollback/3.9.0`。

## 3.9.0（2026-12-02）

- 全域聲音設定新增兩套人聲，分別隨口部接觸、骨盆插入與高潮播放。
- 上下鍵調整播放速度，進度條顯示倍率；互動連動可調高潮門檻。表情微調工作台預設收合，1-1、1-2 與 2-2 採用本次保存的微調值。

- 驗證：14 項原生測試及網頁介面、雙語測試通過；已核對八個音檔與離線宿主的跨次啟動設定保存。遊戲內混音與快捷鍵待實機確認。
- 九個表情槽已和保存的 JSON 逐欄比對；部署後已核對 15 個檔案，並確認設定重啟後成功讀回。
- 3.8.1 回退目錄：`artifacts/rollback/3.8.1-20261202`。

## 3.8.1（2026-12-02）

- 修正使用者於 `3.7.10` 遊戲內匯入祀（`chr_0036_jsspsi`）動畫仍回報 `Target partner (chr_0036_jsspsi): Missing humanoid bind bone: Bip001_L_Thigh` 的問題（同步涵蓋 EAI 原生與 Blender 匯入管線）：
  - 已核實預製體靜態綁定關係的角色（`chr_0011_seraph` 骨盆連結、`chr_0036_jsspsi` 四肢 `*_bend_jnt`、`chr_0039_mimino` 與 `chr_0040_sweetpie` 的 `*_SP_twist_0`）直接由 `AddVerifiedBindLinks` 與匯入端靜態連結重建綁定矩陣，不再以遊戲當下動畫姿勢的世界座標 `0.1 mm`（`1e-4`）位置重合攔截，消除待機／地形 IK 對彎曲輔助骨的微幅位移及大世界座標 `float32` ULP 量化誤差；其餘未列管角色的通用輔助骨改優先以局部空間 `local_position`（`≤ 0.5 mm`）判別。
  - `CaptureMeshBindposes`、EAI 原生匯入與 Blender `retarget_fbx.py` 排除／降序排列 `Shadow_Proxy`（`*shadowProxy*`／`*hairshadow*`／`*eyeshadow*`）渲染器，讓 `*_body_*_lod0` 權威蒙皮矩陣穩定優先；間接主骨與直接主骨一致，每個輔助子骨皆取最高優先級有效蒙皮 Palette，避免次要布料 LOD 或陰影代理位移否決主體綁定姿勢。
- 通過 Release 編譯、14 項 CTest 原生測試、擴充後的 `native_animation_import_tests.py`（含祀彎曲骨位移＋`Shadow_Proxy` 與次要布料偏移壓力測試）、36 份角色預製體共 72 次 EAI 原生匯入、Blender 5.2 骨架解析與壓力測試、MMD／VMD 測試、4 組前端與雙語測試，以及部署後 10 項檔案 SHA-256 核對與隔離離線宿主啟動驗證。回報者的遊戲內實機匯入待確認。
- 3.8.0 回退檔位於 `artifacts/rollback/3.8.0-20261202`（227 檔，排除 `mod/`、快取、個人工作台設定與日誌；保留舊有 `artifacts/rollback/3.8.0` 不覆蓋）。

## 3.8.0（2026-12-02）

- 對調遊戲內 `EAI面板(Num0)` 與啟動器網頁介面的「外部模型調整」與「自由相機」分頁位置（目前順序：`動畫匯入` → `模組設定` → `外部模型調整` → `表情設定` → `自由相機` → `胸部晃動` → `生成角色`）。
- 依最新分頁結構與實際介面控制項重整中英文使用手冊（`README.md`、`README.en.md` 與 `docs/` 鏡像），將「表情設定」（自動連動進度條、簡易表情、Num0 表情微調工作台）獨立成章並補齊常見排錯說明。
- 通過 Release 編譯、14 項 CTest 原生測試、4 組網頁與雙語測試、部署後 9 項檔案 SHA-256 核對及隔離離線宿主啟動驗證。遊戲內分頁切換待目視確認。
- 3.7.24 回退檔位於 `artifacts/rollback/3.7.24`（228 檔，排除 `mod/`、快取與日誌）。

## 3.7.24（2026-12-02）

- 遊戲底部的連動進度條改為單行玫瑰粉漸層，百分比靠右顯示，網頁表情分頁同步更新外觀。
- 啟動時自動開啟互動高潮連動，選用「迷離沉淪」。已從部署後的離線宿主讀回並確認預設值與起始進度；遊戲內外觀待目視確認。
- 回退檔位於 `artifacts/rollback/3.7.23`。

## 3.7.23（2026-12-02）

- 播放配對動畫並啟用互動自動連動時，遊戲畫面底部顯示粉紅色高潮進度條；網頁表情分頁也可查看進度。
- 嘴部以入口內側的網格接觸判定，小穴以部件實際長度是否穿過調整後的定位點判定。靠近、手部吸附、暫停或拖曳時間軸時均不累積。
- 已通過接觸幾何、表情與執行模擬測試、網頁及雙語測試、部署檔案核對與離線啟動。回退檔位於 `artifacts/rollback/3.7.22`。

## 3.7.22（2026-12-02）

- 表情工作台保留 1-1～3-3 九個階段，以目前儲存的數值作為發布預設；移除自訂 1～4。舊工作台檔案仍可載入九個階段。
- 表情頁最上方是「互動連動與重置」。「簡易表情」收納眼神與眉毛、嘴部與舌頭、原生臉紅測試三個可展開的子選單。Num0 的微調工作台移至底部。
- 九槽內建值逐欄比對、表情測試、網頁與雙語測試、部署檔案雜湊及離線宿主啟動通過。回退資料夾為 `artifacts/rollback/3.7.21`。

## 3.7.21（2026-12-01）

- 將目前保存的「迷離沉淪」3-1、3-2、3-3 設為發布版內建預設，供新安裝、工作台單槽還原及三階段播放使用。載入舊設定時，已自訂的槽位保留個人數值。
- 三槽的內建參數已與原工作台 JSON 逐欄比對。Release 編譯、表情測試、部署檔案雜湊及離線宿主啟動通過。回退檔位於 `artifacts/rollback/3.7.20`。

## 3.7.20（2026-12-01）

- 「嘴角與唇齒微雕」的九項雙向參數擴大為正負對稱範圍，兩端各取舊範圍較大絕對值的兩倍。唇弓合成支援新增範圍，下顎微調支援負角度並可疊加在原生母音上。
- Release 編譯、表情測試（含新端點的 JSON 往返與嘴型合成）、部署檔案雜湊及離線宿主啟動通過。遊戲內效果尚未驗證。回退檔位於 `artifacts/rollback/3.7.19`。

## 3.7.19（2026-12-01）

- 於遊戲內 `EAI面板(Num0)`「表情設定」分頁新增「表情微調工作台」（`Expression Tuning Studio`），支援即時拉動滑桿雕琢表情、角色專屬修正與單一 JSON 儲存／匯出：
  - **13 組可編輯槽位**：直接對應「預設高潮表情」三組 × 三階段共 9 槽（`1-1～1-3 羞憤忍耐`、`2-1～2-3 嬌羞愉悅`、`3-1～3-3 迷離沉淪`）以及 4 組獨立自訂槽（`自訂 1～4`，其中 `自訂 4` 為全歸零空白畫布；修改過的槽位自動標記 `*`，並可直接於「預設高潮表情」選單選用 `自訂表情 1～4`），支援槽位複製、貼上與單槽還原預設。
  - **5 大分組完整滑桿（點擊滑桿右側數值可鍵盤直輸精確數字）**：
    - `全域與角色專屬上限`：全域翻白眼／鬥雞眼／迷離角度上限，並可針對當前角色（如弭弗 `chr_0031_mifu`）一鍵開啟「角色專屬修正」，獨立儲存該角色的翻白眼角度上限、鬥雞眼倍率、上眼瞼下壓倍率與嘴型幅度倍率。
    - `眼神、眼瞼與眉毛`：眼球上翻、內聚（支援負值外擴）、下垂、縮瞳、微顫、上眼瞼半閉、笑眼／下眼瞼、銳利瞇眼、八字困擾眉、生氣皺眉與眉毛整體高低。
    - `母音口型 A/I/U/E/O` 與 `嘴角與唇齒微雕 (mm)`：5 組母音（`SMC` 原生與無 `SMC` 骨骼空間同步合成生效）疊加下唇上下、上唇上下、嘴角上揚／下撇、嘴角寬窄、唇弓圓窄、下唇 V 字收尖、唇部前後、下排牙齒上下、下顎張角與喘息呼吸起伏。
    - `舌頭與臉紅設定`：貼唇微吐舌強度、舌頭前後／高低毫米微調、單槽臉紅通道（`臉紅／噁心／害羞`）、臉紅濃度與單槽臉紅上限。
  - **一鍵儲存與啟動自動載入**：點擊「儲存工作台 JSON」即寫入模組根目錄 `expression_studio.json`（亦支援「另存工作台 JSON」與「重新載入 JSON」），下次啟動自動讀取套用。
- 通過 Release 編譯、14 項 CTest 原生測試（含 13 槽位合成、外擴眼神、微雕疊加、嘴部吸附讓位與 `expression_studio.json` 角色修正往返序列化驗證）、4 組前端與雙語測試，以及全數 9 項執行檔／DLL／介面資源部署後 SHA-256 核對與隔離離線宿主啟動驗證。遊戲內實機微調操作待確認。
- 3.7.18 回退檔位於 `artifacts/rollback/3.7.18`（227 檔，排除 `mod/`、快取與日誌）。

## 3.7.18（2026-12-01）

- 調整「阿黑顏／翻白眼」全域上翻上限與逐角色眼眶幾何自適應校準，修正弭弗（`chr_0031_mifu`）等狹長眼型角色虹膜完全翻入上眼瞼只剩眼白的問題：
  - 全域上翻角度上限調降至原版的 `60%`（`EyeRollUpDegrees` 由 `11.5°` 調整為 `6.9°`），鬥雞眼內聚角收斂至 `4.2°`，並同步調降手動「阿黑顏」（`0.28 → 0.17`）與「迷離沉淪」階段 3（`0.38 → 0.25`）的上眼瞼半閉權重，讓一般角色虹膜下半部清晰露出。
  - 新增逐角色眼眶幾何與眼球力臂動態校準（`CalibrateEyeSocketFrame`／`EffectiveUpperLidScale`）：於綁定時量測角色 `Bip001_Head` 空間下的眼球軸心至虹膜距離（`eyeLfJoint → faceLfIrisJoint`）與上下眼瞼開合間隙（`eyeLf03Joint ↔ eyeLf07Joint`，含眨眼瞬間保護回退）；針對弭弗（`chr_0031_mifu`，眼裂僅約 `20.6 mm`、眼球力臂達 `70.6 mm`）等狹長鳳眼角色自動將上翻角度上限收斂至約 `3.1°`、上眼瞼下壓比例縮減至約 `0.58x`，確保瞳孔與粉紅虹膜下半部穩定保留於上眼瞼下方。
  - 消除骨骼空間回退中上眼睫毛與虹膜陰影子骨骼（掛載於 `eyeLf01..05Joint`／`eyeRt01..05Joint` 底下的 `*EyelashJoint`／`*IrissdJoint`）的重複位移，避免雙倍下壓遮擋瞳孔。
- 通過 Release 編譯、14 項 CTest 原生測試（含 `60%` 上翻角度區間驗證、佩麗卡與弭弗眼眶幾何自適應校準與虹膜露出餘裕測試、睫毛子骨骼去重模擬測試）、4 組前端與雙語測試，以及全數 9 項執行檔／DLL／介面資源部署後 SHA-256 核對與隔離離線宿主啟動驗證。遊戲內實機視覺效果待確認。
- 3.7.17 回退檔位於 `artifacts/rollback/3.7.17`（227 檔，排除 `mod/`、快取與日誌）。

## 3.7.17（2026-12-01）

- 導入遊戲原生 `SkeletalMorphCore`（`SMC`）臉部表情驅動架構（方案 A），並結合微雕修整重新校準「預設高潮表情」三組共 9 張參考圖神態與手動表情通道：
  - 新增原生 `SkeletalMorphCore` 動態結構驗證與評估器（`src/smc_expression_driver.inc`）：透過 EML hook 鏈與組件掃描自動綁定互動角色的 `FSkeletalMorphBoneData`／`FSkeletalMorphMappingData`／`AvatarData.morphMappingNames`，以保留原始旋轉分支的 Maya XYZ 歐拉角轉換（`MayaRotationDelta`）直接驅動官方美術製作的 5 組母音口型（`A／I／U／E／O`）、原生半閉眼與睫毛／虹膜陰影（`eye_thinkcloseeyes_a`）、笑眼／水潤下眼瞼（`eye_relax_a`）、銳利瞇眼瞪視（`eye_attack_a`）、生氣皺眉（`brow_attack_a`）、八字困擾眉（`brow_relax_a`）與眉毛上下位移（`brow_offset_u/d`），並於半閉眼期間平順暫停原生自動情緒／眨眼抽動、結束或重置時完整還原。
  - 重新精雕三組三階段參考圖配方（原生 `SMC` 通道疊加 `1～2.6 mm` 嘴角／唇尖微雕）：
    - `羞憤忍耐`（圖 1～3，`噁心` 通道 `1`，臉紅上限 `≤ 50%`）：`階段 1` 原生皺眉瞪視＋`E+A` 梯形微張露虎牙＋嘴角下撇 → `階段 2` 深皺眉＋`U+O` 緊縮驚喘小圓口 → `階段 3` 緊瞇忍耐＋縮瞳微顫＋原生 `I` 寬一字咬牙露齒＋嘴角下壓。
    - `嬌羞愉悅`（圖 4～6，`臉紅` 通道 `0`）：`階段 1` 原生 `35%` 微醺半閉眼＋閉口貓嘴上揚壞笑 → `階段 2` 笑眼＋原生 `A+E` 歡愉大張露虎牙與粉紅舌面 → `階段 3` 滿幅八字困擾眉＋水潤半閉眼＋原生 `I+E` 羞怯露齒破防。
    - `迷離沉淪`（圖 7～9，`害羞` 通道 `3`，眼神 `迷離 → 翻白眼`）：`階段 1` 原生 `36%` 迷離半閉眼下看＋`A+E` 寬弧 D 字歡喘 → `階段 2` 八字困擾眉＋水潤半閉眼微抬＋原生 `O+U` 配合嘴角內收塑出豎長窄圓 `O` 字嬌啼 → `階段 3` 滿幅困擾眉＋`38%` 魅惑半閉上眼瞼遮住上緣虹膜同時眼球高幅上翻（`翻白眼`）＋`A` 口型下唇尖 V 字收束＋貼合下唇內緣微吐舌。
  - 升級無 `SMC` 環境（如僅載入視覺預製體的直接生成角色）之骨骼空間回退：補齊上眼瞼（`eyeLf01..05Joint`／`eyeRt01..05Joint`）、睫毛與虹膜上緣陰影骨（`*IrisSdJoint`）的半閉眼弧線下移；原生臉紅材質掃描新增 `_UseEmotionMap > 0.5` 情緒貼圖集判別以精準鎖定臉部材質；全程維持 `嘴部吸附 > EAI 表情 > 遊戲預設表情` 優先級。
- 通過 Release 編譯、14 項 CTest 原生測試（含 Maya 歐拉角往返與分支增量驗證、SMC 母音正規化、9 張參考圖配方驗證、上眼瞼與虹膜陰影半閉模擬測試及完整還原檢查）、4 組前端與雙語測試，以及全數 9 項執行檔／DLL／介面資源部署後 SHA-256 核對與隔離離線宿主 RPC 驗證。遊戲內實機 `SMC` 視覺效果待確認。
- 3.7.16 回退檔位於 `artifacts/rollback/3.7.16`（227 檔，排除 `mod/`、快取與日誌）。

## 3.7.16（2026-12-01）

- 於「表情設定 → 互動連動與重置」新增「預設高潮表情」（`Climax Preset`）三組三階段漸進風格選單（遊戲內 `EAI面板(Num0)` 與網頁介面同步支援中英文雙語），未開啟「互動高潮自動連動」時可直接透過「預覽階段」（`階段 1～3`）預覽各階段神態，開啟自動連動時則依快感累積至高潮爆發平滑過渡三階段：
  - `羞憤忍耐`（`Reluctant Endurance`）：鎖定使用 `噁心` 通道（`_EmotionIndex = 1`）且臉紅混合上限嚴格限制為 `≤ 50%`；實作皺眉（內眉下壓內聚、外眉微揚）與忍耐瞇眼下眼瞼，三階段依序由「羞憤梯形微張露齒 → 瞪視驚喘小圓口 → 咬牙一字露齒忍耐」演進（咬牙階段鎖定齒距避免舌頭穿模）。
  - `嬌羞愉悅`（`Playful Bliss`）：使用 `臉紅` 通道（`_EmotionIndex = 0`），三階段依序由「微醺俏皮抿笑（嘴角上揚） → 歡愉大張露虎牙 → 羞怯八字眉露齒破防」演進。
  - `迷離沉淪`（`Dazed Ecstasy`）：使用 `害羞` 通道（`_EmotionIndex = 3`），眼神隨階段由「迷離微垂眼 → 水潤微抬困擾眉 → 翻白眼微顫」平滑過渡；針對三階段嘴型獨立雕琢頭骨空間參數曲線（`階段 1` 甜美寬弧 D 字歡喘 → `階段 2` 嘴角內收豎橢圓窄圓 O 字嬌啼 → `階段 3` 倒三角／心形高潮深張＋貼合下唇內緣微吐舌），並確保全數 9 種嘴型於兩側嘴角完全重合不撕裂。
- 通過 Release 編譯、14 項 CTest 原生測試（含 9 種雕琢嘴型嘴角重合不變量、噁心通道 50% 上限、皺眉方向、迷離轉翻白眼漸進與嘴部吸附讓位驗證）、4 組前端與雙語測試，以及全數 9 項執行檔／DLL／介面資源部署後 SHA-256 核對與隔離離線宿主 RPC 驗證。遊戲內三組三階段實機視覺效果待確認。
- 3.7.15 回退檔位於 `artifacts/rollback/3.7.15`（227 檔，排除 `mod/`、快取與日誌）。

## 3.7.15（2026-12-01）

- 精簡「表情設定 → 原生臉紅測試」的通道選擇，移除 `0～7` 索引滑桿，改為僅保留 `_EmotionIndex` 有效通道 `0／1／3` 的「臉紅通道」下拉選單（遊戲內 `EAI面板(Num0)` 與網頁介面同步更新，並支援中英文雙語顯示）：
  - `0`：`臉紅`（`Blush`）
  - `1`：`噁心`（`Disgust`）
  - `3`：`害羞`（`Shy`）
  - 原生執行期與設定驗證同步收斂非 `1／3` 的通道值回退至 `0`（`臉紅`）。
- 通過 Release 編譯、14 項 CTest 原生測試（含臉紅通道正規化與中英翻譯目錄驗證）、4 組前端與雙語測試，以及全數 9 項執行檔／DLL／介面資源（含 `EAI.Launcher.exe` 與 `Endfield.Interaction.dll`）部署後 SHA-256 核對與隔離離線宿主 RPC 驗證。遊戲內實機選單切換待確認。
- 3.7.14 回退檔位於 `artifacts/rollback/3.7.14`（227 檔，排除 `mod/`、快取與日誌）。

## 3.7.14（2026-12-01）

- 修正「胸部晃動」（`Breast Physics`）在部分角色與切換情境下失效的問題：
  - 啟用伊馮（`chr_0017_yvonne`）原本在預設表中被設為 `"enabled": false` 的胸部物理參數，並補齊湯湯（`chr_0027_tangtang`）、祀（`chr_0036_jsspsi`）預設及通用胸部骨架（含 `breast_base_*`／`breast_R_base_*`／`xiong_*`）動態回退，節點搜尋上限由 `1,400` 提升至 `4,096`。
  - 修正目標角色解析：自動模式在透過小鍵盤快捷鍵觸發預設動畫時優先跟隨實際場上互動角色（`pose.targetModel`），不再卡在草稿列舊角色；若手動指定角色已移除不在場、兩種自動開關皆未勾選且未選角色，或主控切換為男性管理員播放雙人互動時，自動回退至當前場上互動角色，避免切換角色後整場無晃動。
  - 消除 `BeginPose` 重設胸部綁定後的 `500 ms` 掃描等待，於動畫啟動首幀立即完成綁定；生成角色存活檢查改直接核對生成實例不再每幀呼叫隊伍介面；遊戲內 `EAI面板(Num0)`「胸部晃動」區塊改為預設展開以直接顯示開關與狀態。
- 通過 Release 編譯、14 項 CTest 原生測試（含擴充後的 `breast_physics` 24 位角色預設檢查，以及 `runtime_simulation` 伊馮晃動、手動目標離場回退與快捷鍵目標跟隨模擬測試）、網頁雙語測試，以及全數執行檔／DLL 部署後 SHA-256 核對與離線宿主啟動驗證。遊戲內實機晃動待確認。
- 3.7.13 回退檔位於 `artifacts/rollback/3.7.13`（227 檔，排除 `mod/`、快取與日誌）。

## 3.7.13（2026-12-01）

- 修正「表情設定」張嘴在多段唇骨角色（如洛茜／小刻 `chr_0040_sweetpie` 的單側 `lip*2..8Joint`）產生鋸齒狀拉扯，以及原版短片口腔舌頭網格往外推穿模的問題：
  - 嘴部改採參考自 `efmi-touch-physics-liquid`（`FaceAddon`）的頭骨空間平滑鐘形曲線（`smoothstep`）純位移演算法：自動掃描 `Bip001_Head` 子樹下全數上下唇骨（涵蓋 `1～8` 段唇骨與單嘴角 `lipL1Joint`／`lipR1Joint`）、下排牙齒與下巴骨骼，依各骨頭實際水平比例座標平滑插值（下唇中段下移 `-7.2 mm` 並微向內收圓、上唇微提 `+1.2 mm` 自然露出虎牙尖、兩側嘴角收斂至 `-1.4 mm` 不撕裂、下排牙齒純平移 `-5.6 mm` 不壓扁縮放、下巴柔和跟隨 `-3.2 mm`），消除跨角色局部旋轉軸差異與漏綁唇段造成的尖刺變形。
  - 保留「伸出舌頭」開關並改為貼合原版口腔網格結構的微吐表現：一般張嘴時，全數舌頭根骨（含並列 `TongueMd01..04Joint` 或串聯舌骨鏈自動去重）留在口腔內同步下移 `-3.8 mm` 自然露出粉紅舌面；開啟「伸出舌頭」時，依張嘴幅度微幅前移貼在下唇內緣（淨前移約 `+3.6 mm`、不施加大幅下折旋轉），避免舌片穿出牙齒或下唇外皮。
- 通過 Release 編譯、14 項 CTest 原生測試（含洛茜 8 段唇骨單調平滑弧線與下唇內緣微吐舌模擬測試）、網頁與雙語測試，以及全數 9 項執行檔／DLL／介面資源部署後 SHA-256 核對與隔離離線宿主啟動驗證。遊戲內實機視覺效果待確認。
- 3.7.12 回退檔位於 `artifacts/rollback/3.7.12`（226 檔，排除 `mod/`、快取與日誌）。

## 3.7.12（2026-12-01）

- 修正「表情設定」在直接生成的角色與 `chr_0014～chr_0040` 系列幹員（如弭弗、祀、萊萬汀、伊馮、大潘、安塔爾、小刻等）回報「角色缺少眼睛或嘴部骨架，無法套用表情設定」的問題：
  - 泛化 `Bip001_Head` 子樹臉部骨骼解析，支援位於 `face_Head`／`Face_Head`／`face_head` 或旋轉中間節點（如 `head_mid_jnt`／`head_dn_jnt`）下的眼、眉、下眼瞼、嘴唇、下顎與舌頭骨骼，以及 `L_eyeball_01_jnt`／`jawDn_01_jnt` 與單嘴角 `lipL1Joint`／`lipR1Joint` 等命名變體；並在未選定隊伍目標時自動回退至場上已生成的互動角色。
  - 修正臉部座標軸建立在部分角色上因眼口前後深度差造成垂直軸傾斜或前後軸翻轉的問題，統一以頭骨軸向建立正上／正前／左右座標，並轉換至各骨骼直屬父節點局部空間。
  - 原生臉紅材質掃描在模型存在臉部渲染器（如 `*_face_*`）時僅綁定臉部材質並排除 `Shadow_Proxy` 與身體網格，避免非臉部皮膚混入情緒混合。
- 通過 Release 編譯、15 項 CTest 原生測試（含以實機 36 位角色骨架資料核對的座標軸驗證，以及直接生成 `face_Head` 角色 200+ 幀無累積漂移與完整還原模擬測試）、兩項網頁與雙語測試，以及全數執行檔（含 `EAI.Launcher.exe` 與 `Endfield.Interaction.dll`）部署後 SHA-256 核對與離線宿主啟動驗證。遊戲內生成角色實測待確認。
- 3.7.11 回退檔位於 `artifacts/rollback/3.7.11`（226 檔，排除 `mod/`、快取與日誌）。

## 3.7.11（2026-12-01）

- 將臉部表情功能移出「外部模型調整」，於遊戲內 `EAI面板(Num0)`（雙排七分頁導覽）與網頁介面新增獨立的「表情設定」（`Expressions`）分頁，導入參考自 `efmi-touch-physics-liquid`（`FaceAddon`）的多通道表情控制（依指示排除原版無法支援的程序化愛心眼）：
  - 眼神與眉毛：支援眼神姿態（`正常`／`翻白眼`／`鬥雞眼`／`阿黑顏（翻白＋鬥雞）`／`迷離（微垂眼）`）、`瞳孔失神縮小`、`視線鎖定 HOLD`（鎖定眼球基底旋轉並保留自然眨眼）、`眼球微顫`（雙正弦高頻震顫）與 `困擾眉／下眼瞼`。
  - 嘴部與舌頭：支援 `喘息張嘴`（`關閉`／`微張呼吸`／`高潮張嘴`，含呼吸頻率正弦起伏）與 `伸出舌頭`（常開時自動撐開嘴部防穿模）。
  - 原生臉紅測試：透過 Unity `MaterialPropertyBlock` 掃描互動角色模型中含 `_EmotionBlend` 的材質，提供 `臉紅／潮紅`（`關閉`／`微紅`／`潮紅`）與 `臉紅通道索引`（`0～7` 對應 `_EmotionIndex`）即時測試，關閉時還原原有 `PropertyBlock` 狀態。
  - 互動連動與重置：支援 `互動高潮自動連動`（依互動播放或接觸累積快感並觸發高潮爆發與怠速消退）及一鍵 `重置全部表情`；全程維持優先級 `嘴部吸附 > EAI 表情 > 遊戲預設表情`。
- 通過 Release 編譯、15 項 CTest 原生測試（含擴充後的 `ahegao_expression` 多通道狀態機、呼吸調變與優先級測試）、兩項網頁與雙語測試，以及部署後隔離離線宿主啟動與 `expression_get`／`expression_set`／`expression_reset` RPC 及 SHA-256 核對（註：部署時 `EAI.Launcher.exe` 開啟中未覆蓋，其餘執行檔、DLL 與網頁資源皆已更新至 3.7.11）。遊戲內各通道視覺幅度與大世界角色原生臉紅材質效果尚待實測。
- 3.7.10 回退檔位於 `artifacts/rollback/3.7.10`（226 檔，排除 `mod/`、快取與日誌）。

## 3.7.10（2026-12-01）

- 修正骨架擷取與動畫匯入的 10 項問題（涵蓋 EAI 原生與 Blender 兩條匯入管線）：
  - 過濾隱藏／零縮放／鏡像的次要 `SkinnedMeshRenderer` palette（擷取端 `bind_reference.inc` 與匯入端 `native_animation_import.cpp`、`retarget_fbx.py` 皆跳過無效 palette），避免無關隱藏部件拖垮整次匯入。
  - EAI 原生 VMD 匯入改在 IK 骨祖先或髖部鏈有位移時同樣啟用腿部／腳尖 IK（不再因 `左足IK`／`左つま先IK` 本身無關鍵幀而略過 IK），並容錯 `(0,0,0,0)` 零四元數與檔尾 1–3 bytes `0x00` 補齊位元組。
  - EAI 原生 FBX 匯入支援 `Pelvis` 與 `Spine` 同層並列的骨架結構（如 MMD／Maya／Biped 匯出），統一由單一 `BindPose` 搭配局部靜止變換重建未蒙皮骨（不再混用 `bind_pose` 與 `node_to_world`），且別名撞名時改為繼續嘗試其他別名並回報重名骨。
  - 泛化 `_SP_twist_0`／`_bend_jnt` 輔助骨重建：保留 0.1 mm 位置重合檢查與既有三個驗證角色白名單，其餘角色在待機旋轉 `≤ 15°` 時亦可重建，大角度錯位（如 `45°`）仍拒絕；同步支援選配核心骨重建。
  - Blender `retarget_fbx.py` 僅對人形骨架、其直接輔助骨與祖先鏈做剛體與重名驗證，不再被無關的 `Bip001*` 武器／配件／衣服骨誤擋。
  - 匯入主控（actor 0）動畫時不再強制要求場上必須存在唯一互動角色；`WalkBones` 與 `FindBodyHead` 節點上限由 1,200 提升至 4,096；匯入後組合 `clip.id`（`≤ 80`）與 `clip.name`（`≤ 160` bytes）改為先安全截斷 UTF-8 再驗證。
- 通過 Release 編譯、15 項 CTest（含擴充後的 `native_animation_import` 回歸測試）、Blender 5.2 實跑 `retarget_fbx.target_reference` 測試、MMD／VMD Python 測試、網頁與雙語測試，以及部署後隔離離線宿主啟動與 SHA-256 核對。遊戲內匯入與播放尚未實測。
- 3.7.9 回退檔位於 `artifacts/rollback/3.7.9`（226 檔，排除 `mod/` 與日誌）。

## 3.7.9（2026-12-01）

- 遊戲內與網頁面板的「外部模型調整」頁籤新增「表情測試 → 啊黑顏（測試）」開關，作用於互動角色，提供平滑淡入淡出與可還原的臉部骨架疊加（眼球上翻微鬥雞眼、高光／瞳孔縮小、下眼瞼微抬、八字困擾眉、22 根校準嘴骨張嘴與舌頭伸出）。
- 嚴格遵守優先級：`嘴部吸附 > EAI 表情 > 遊戲預設表情`。嘴部吸附介入追蹤或接觸張嘴時，啊黑顏立即讓出嘴部與舌頭控制權，保留眼部與眉毛表情；關閉後完整還原遊戲預設表情。
- 通過 Release 編譯、15 項 CTest 原生測試（含新增的 `ahegao_expression` 優先級與臉部座標／方向驗證）、兩項網頁與雙語測試，以及部署後隔離離線宿主啟動與 `ahegao_get`／`ahegao_set` RPC 驗證。遊戲內臉部視覺效果與各角色舌頭幅度的實測尚待確認。
- 3.7.8 回退檔位於 `artifacts/rollback/3.7.8`（排除 `mod/` 與日誌）。

## 3.7.8（2026-12-01）

- 修正米米諾的上臂，以及小刻的上臂、大腿和小腿在擷取時因輔助骨旋轉而可能無法匯入動畫的問題。
- 對 36 份角色骨架的彎曲與扭轉輔助骨施加 0.3° 旋轉，EAI 的 VMD、FBX 離線匯入共 72 次通過。Blender 的目標骨架解析亦全數通過。
- 回退檔位於 `artifacts/rollback/3.7.7`。

## 3.7.7（2026-11-30）

- 修正祀的腿部輔助骨在擷取時旋轉，導致匯入動畫回報缺少大腿綁定骨的問題。修正適用於 EAI 與 Blender 匯入。
- 本機重現樣本通過兩種匯入器的 VMD、FBX 測試。36 份角色骨架共 72 次 EAI 離線匯入通過。尚未驗證回報者的遊戲內播放。
- 以 3.7.3 為基底更新，回退檔位於 `artifacts/rollback/3.7.3`。

## 本機回退至 3.7.3（2026-11-30）

- 結束 3.8 系列的 VMD 表情實驗，本機程式及 git-release 原始碼還原至 3.7.3。
- 使用 3.7.3 備份還原 9 個不同的部署檔案。222 個檔案雜湊核對、隔離環境離線啟動、DLL 編譯、兩項原生測試及兩項網頁測試通過。
- 3.8.6 執行檔備份位於 `artifacts/rollback/3.8.6`，原始碼備份位於 `artifacts/rollback/3.8.6-source`。

## 3.8.6（2026-11-30）

- VMD 嘴型可把佩麗卡原生錄到的開合變化轉用到骨架相容的其他角色。位移依目標嘴寬換算，旋轉和縮放套在目標骨骼當下的變換上。角色無須錄台詞。
- 模型已有對應的表情形變時優先使用。通用骨架轉用仍使用共用的張嘴姿勢。
- Release 編譯、14 項原生測試與部署後離線啟動通過。模擬驗證不同基準位置與嘴寬的角色可播放並還原。
- 3.8.5 回退檔位於 `artifacts/rollback/3.8.5`。

## 3.8.5（2026-11-30）

- 佩麗卡的 VMD 張嘴改用實測的原生嘴型，同步調整嘴唇、下顎及牙齒的位置、旋轉與縮放。常見母音用不同強度驅動這個張嘴姿勢。
- 已核對 22 根骨骼的校準資料。Release 編譯、14 項原生測試與部署後離線啟動通過。遊戲內以同一段 VMD 複測，確認正常張嘴且無破圖。
- 3.8.4 回退檔位於 `artifacts/rollback/3.8.4`。

## 3.8.4（2026-11-30）

- 原生表情取樣預設角色改為佩麗卡。可按幹員 ID 指定其他角色。
- Release 編譯、14 項原生測試及部署後的離線啟動通過。遊戲內取得 5 段佩麗卡樣本，涵蓋 81 根臉部骨骼。樣本包含原生嘴型開合及睫毛動作。音素對應與遊戲內重播尚待驗證。
- 3.8.3 回退檔位於 `artifacts/rollback/3.8.3`。

## 3.8.3（2026-11-30）

- 新增弭弗原生表情取樣。取樣器讀取嘴唇、下顎、牙齒、眼球、眼皮與睫毛等骨骼的局部變換，供後續比對原生表情。
- Release 編譯、14 項原生測試及隔離的離線宿主啟動通過。測試確認取樣讀取局部變換且不寫入模型。實際對話取樣、音素權重及重播仍待驗證。
- 3.8.2 回退檔位於 `artifacts/rollback/3.8.2`。

## 3.8.2（2026-11-30）

- VMD 表情新增唇部骨骼對應。支援常見 A、I、U、E、O 嘴型，包括 Ah 與 Oh。已匯入的表情關鍵幀可直接播放。嘴部吸附接觸時有優先控制權。
- 14 項原生測試及離線保存回讀通過。模擬驗證嘴唇位移、接觸優先和停止還原。遊戲內嘴型尚未實測。
- 3.8.1 回退檔位於 `artifacts/rollback/3.8.1`。

## 3.8.1（2026-11-30）

- 修正匯入 VMD 表情後，缺少眨眼形變的角色可能出現眼珠和睫毛穿插。眨眼與瞇眼使用角色對應的形變，沒有對應時保留遊戲原生眼部動作。眉毛備援及已匯入的關鍵幀保留。
- VMD 表情軌上限由 128 提高至 1,024。以 147 條表情軌驗證匯入和存檔。
- 14 項原生測試及離線保存回讀通過。回歸測試確認有對應形變的眨眼仍可播放，無對應時不會帶動眼皮。遊戲內眼部效果尚未重測。
- 3.8.0 回退檔位於 `artifacts/rollback/3.8.0`。

## 3.8.0（2026-11-30）

- 遊戲面板與網頁的動畫匯入新增「匯入 VMD 表情」，預設關閉，EAI 和 Blender 皆可使用。勾選後表情隨角色動畫時間軸播放，裁剪後保留該區間的表情。
- 配對角色先使用可對應的形變，常見眨眼、單眼眨眼和眉毛動作也能使用支援的臉部骨骼。無對應的表情軌仍保存在動畫內。
- 通過 14 項原生測試、網頁測試、兩種匯入器的開關比對、播放模擬和離線保存回讀。遊戲內角色表情尚未實測。
- 3.7.3 回退檔位於 `artifacts/rollback/3.7.3`。

## 本機回退至 3.7.3（2026-11-29）

- 本機與 git-release 原始碼回到 3.7.3。保留自由相機快捷鍵修正，以及 3.7.2 的嘴部接觸維持行為。
- 使用 3.7.3 備份還原執行檔，225 個檔案雜湊核對、離線啟動、還原後的原始碼編譯、嘴部與自由相機測試均通過。遊戲內尚未重測。
- 回退排除 mod 資料夾。回退前的 3.7.6 保存在 `artifacts/rollback/3.7.6`。

## 3.7.6（2026-11-29）

- 嘴部吸附優先使用獨立唇緣骨骼。上唇和下唇沿截面寬度及高度形成橢圓，支援的骨架會保留原動畫的下顎姿勢。
- 核對佩利卡模型的 18 個唇緣骨骼。14 項 CTest、兩項網頁測試及部署後離線啟動通過，遊戲內嘴型尚未實測。
- 3.7.5 回退檔位於 `artifacts/rollback/3.7.5`。

## 3.7.5（2026-11-29）

- 嘴部吸附會量測實際截面的左右邊緣，上下唇兩側隨粗細和偏心位移貼合，並平滑過渡。短暫漏測時沿用上一筆寬度。
- 已確認佩利卡在前一版的遊戲日誌中綁定四個唇部骨骼。14 項 CTest、兩項網頁測試與部署後離線啟動通過，遊戲內貼合尚未實測。
- 3.7.4 回退檔位於 `artifacts/rollback/3.7.4`。

## 3.7.4（2026-11-29）

- 嘴部吸附沿用原本的中央開度，另外微調上下唇兩側，讓使用唇部骨架的角色呈現較圓滑的橢圓開口。分離時隨開度平滑還原。
- 已從佩利卡的模型資料核對上下唇左右四個控制骨骼。14 項 CTest、兩項網頁測試與部署後離線啟動通過，遊戲內輪廓尚未實測。
- 3.7.3 回退檔位於 `artifacts/rollback/3.7.3`。

## 3.7.3（2026-11-29）

- 自由相機快捷鍵同時支援遊戲原始鍵盤事件與 Windows 按鍵輪詢。兩路收到同一次按鍵時只切換一次，保留遊戲焦點和面板編輯中的輸入限制。
- 通過 14 項 CTest、兩項網頁測試與部署後離線啟動。回歸測試涵蓋 X 的原始輸入、輪詢備援、延遲送達、重複按鍵與焦點限制。遊戲內快捷鍵尚未實測。
- 3.7.2 回退檔位於 `artifacts/rollback/3.7.2`。

## 3.7.2（2026-11-29）

- 嘴部吸附首次張嘴仍需從正面進入口內。張嘴後，嘴口與網格重疊就維持開度，修正斜角轉動時重複檢查進入方向造成的誤判。
- 調整已張嘴時的接觸維持範圍，短暫漏判沿用上一筆開度，分離後平滑回到原動畫表情。
- 通過 14 項 CTest、兩項網頁測試及部署後離線啟動。回歸測試涵蓋斜角重疊、內側維持、分離及重新接觸，遊戲內效果尚未實測。
- 3.7.1 回退檔位於 `artifacts/rollback/3.7.1`。

## 3.7.1（2026-11-29）

- 嘴部吸附在網格從正面進入嘴唇內側的範圍時才開始張嘴。外側觸碰仍可觸發循環音效。
- 張嘴幅度隨嘴邊當下的網格截面平滑變化，大幅開口受上限約束。分離後逐步回到原動畫表情。
- 通過 14 項 CTest、兩項網頁測試及部署後離線檢查。回歸測試涵蓋外側接觸、正面進入、反向接觸、厚度變化及分離。遊戲內嘴型尚未實測。
- 3.7.0 回退檔位於 `artifacts/rollback/3.7.0`。

## 3.7.0（2026-11-29）

- 遊戲內與網頁面板的骨架設定將互動角色移到上方，主控骨架移到下方。
- git-release 的 Windows 套件與來源封裝附上男管理員的 Ryu EFMI 外型。回退檔不含 mod 資料夾。中英文手冊同步更新骨架選單與外型使用步驟。
- 通過 14 項 CTest、網頁與 MMD 測試、封裝完整性核對及離線啟動。在乾淨解壓的套件中確認 Ryu 可由 EAI 辨識，遊戲內載入尚未實測。
- 3.6.20 回退檔位於 `artifacts/rollback/3.6.20`。

## 3.6.20（2026-11-29）

- Ryu 根部完全固定的區段縮到 0.5 cm，接縫仍以平滑權重過渡到旋轉區段。
- 嘴部吸附在實際接觸後保持開度。短暫漏判或未量到截面厚度時沿用前一次量測，確認分離後才平滑閉合。循環音效也沿用穩定後的接觸判定。
- 14 項 CTest、兩項網頁測試與部署後離線檢查通過。已用實際 Ryu 網格核對固定段，遊戲內效果尚未實測。
- 3.6.19 回退檔位於 `artifacts/rollback/3.6.19`。

## 3.6.19（2026-11-29）

- 縮短 Ryu 根部完全固定的區段，由模型縱向跨度的 20% 改為 8%，並提早進入整段剛性旋轉。保留貼身接縫的平滑過渡。
- 以實際 Ryu 網格測試兩軸 35° 旋轉，固定區段約由 3.78 cm 縮至 1.51 cm，兩軸的第 99 百分位邊長變化皆降低。14 項 CTest、兩項網頁測試及部署後離線檢查通過，遊戲內效果尚未實測。
- 3.6.18 回退檔位於 `artifacts/rollback/3.6.18`。

## 3.6.18（2026-11-29）

- 已配對動畫的名稱、重新命名、刪除維持同列，欄寬比例為 2:1:1。
- Ryu 嘴部吸附允許較大的側向偏移，並以模型原長朝嘴部定位點旋轉。開嘴與音效仍以實際接觸判定。
- 通過 14 項 CTest、兩項網頁測試及部署後離線啟動。已用日誌中的偏移量重現原規則拒絕轉向，並驗證新規則維持原長轉向。實際遊戲畫面尚未重測。
- 3.6.17 回退檔位於 `artifacts/rollback/3.6.17`。

## 3.6.17（2026-11-29）

- 停止或播放動畫時清除上一段吸附旋轉。切換動畫的同一個畫面更新收到新的吸附資料時，XXMI 先繪製還原後的網格，再套用新的吸附資料。
- 已配對動畫新增「刪除」，與「重新命名」並排等寬。確認刪除後清除該配對指派的快捷鍵，原始動畫仍可在動畫庫使用。
- 通過 14 項 CTest、兩項網頁測試、渲染更新順序測試及部署後離線啟動。離線確認刪除後重啟仍生效，其他配對與原始動畫保留。遊戲內切換畫面尚未實測。
- 3.6.16 回退檔位於 `artifacts/rollback/3.6.16`。

## 3.6.16（2026-11-29）

- 快捷鍵播放時拖動吸附點會顯示綠點。播放中的配對與角色跟編輯項目一致時，XYZ 會即時套用；其他配對的調整維持各自獨立。
- 綠點層可蓋過遊戲內面板。Ryu 骨盆定位點超出模型長度時會顯示提示，日誌另外記錄旋轉後末端與定位點的距離。
- 通過 14 項 CTest、兩項網頁測試、部署後離線幾何載入與設定回讀。快捷鍵播放的調整與綠點請求已用模擬測試驗證，遊戲內畫面尚未重測。
- 3.6.15 回退檔位於 `artifacts/rollback/3.6.15`。

## 3.6.15（2026-11-29）

- 修正 Ryu 吸附把 Mat06 的前端誤當成完整網格的問題。使用已核對的 Mat06 與 Mat07 幾何計算實際根部與末端，兼容合併與相符的分開繪製格式。
- 以遊戲日誌重算，原本的 8.38 cm 探針因 13.29 cm 的距離被拒絕。修正後的探針約長 20.21 cm，既有 1.3 倍判定可涵蓋該筆記錄。
- 通過 14 項 CTest、兩項網頁測試、部署後離線幾何載入與設定回讀。修正版尚未在遊戲內重測。
- 3.6.14 回退檔位於 `artifacts/rollback/3.6.14`。

## 3.6.14（2026-11-29）

- 四種吸附支援 Ryu Mat06。對已核對的 Mat06_07 合併網格，只使用 Mat06 的獨立索引範圍。用該網格的頂點計算根部、末端與接觸範圍。
- 各配對動畫、互動角色的 Ryu 吸附方式、XYZ 偏移與音量獨立保存。首次使用 Ryu 時吸附關閉，偏移為零。
- 通過 14 項 CTest 和兩項網頁測試。部署後使用現有 Ryu 外型離線確認 Mat06 的 2,974 個頂點、約 8.38 cm 的根部到末端長度，以及兩套吸附設定重啟後各自保留。遊戲內吸附效果尚未實測。
- 3.6.13 回退檔位於 `artifacts/rollback/3.6.13`。

## 3.6.13（2026-11-29）

- 遊戲內和網頁面板的互動角色列改用青綠色，與下方頁籤區分。可操作欄位使用較亮的滑鼠移入色。
- 通過原生編譯、文字對比檢查、兩項網頁測試與部署後離線啟動。遊戲內畫面尚未實測。
- 3.6.12 回退檔位於 `artifacts/rollback/3.6.12`。

## 3.6.12（2026-11-29）

- 外部模型掃描支援 EFMI 1.5 外型的 Draw object 網格標記。Ryu 等沒有持久服裝參數的外型也能依網格資料列出。
- 首次掃描重建舊格式的磁碟快取。已重現 3.6.11 漏列 Ryu，並在 3.6.12 使用現有 Ryu 外型確認 9 個網格在重建及重用快取時均可辨識。
- 通過 14 項 CTest、兩項網頁測試和部署後離線掃描。遊戲內變形效果尚未實測。
- 3.6.11 回退檔位於 `artifacts/rollback/3.6.11`。

## 3.6.11（2026-11-29）

- 互動角色列加上三欄分隔線。時間軸滑塊限制在列內，整組骨架還原按鈕移至骨架參數底部並縮排。
- 新增「還原吸附預設」，將目前配對角色的吸附方式、XYZ 與音量還原為關閉、零偏移和 100%。
- 「可用參數」改名為「服裝設定」，移除「配件／網格」清單和兩條網格變形註解。
- 內建 EFMI 升級至 1.5.1，XXMI 升級至 1.3.3，並在新版重新編譯 EAI 即時網格與參數預覽擴充。
- 新增米米諾及小刻的胸部晃動預設，左右骨名取自兩位角色的遊戲模型資料。
- 14 項 CTest、兩項網頁測試、EFMI 載入器介面測試與離線啟動均通過。確認吸附還原可保存並在重啟後讀回。遊戲內的 Ryu 外型、即時網格和兩位角色的晃動效果尚未實測。
- 3.6.10 回退檔位於 `artifacts/rollback/3.6.10`。

## 3.6.10（2026-11-29）

- 遊戲內與網頁面板將連接／更新隊伍、主控和互動角色排成三等分，維持在所有頁籤上方。
- 主控與配角的時間軸在滑條右側顯示目前秒數和總長。區間標記、長度、循環、重設和片段保存收進預設摺疊的「動畫裁剪」。
- 骨架設定下新增預設摺疊的「吸附設定」。吸附方式、XYZ 偏移與音量隨配對動畫及互動角色保存。舊配對沿用原有偏移和音量作為初始值，吸附方式預設關閉。
- 修正首次開啟面板時未選主控動畫造成配對保存失敗。
- 通過 14 項 CTest、兩項網頁測試及部署後離線驗證。已在重啟後確認兩位角色的設定各自保存，切換到另一段動畫會使用該動畫的設定。尚未在實際遊戲內驗證。
- 3.6.9 回退檔位於 `artifacts/rollback/3.6.9`。

## 3.6.9（2026-11-28）

- 支援同位置、同骨軸且綁定矩陣一致的蒙皮彎曲子骨，修正祀的腿部控制骨匯入。
- 賽希的骨盆從左右大腿和脊椎的三份蒙皮綁定矩陣及已核對的靜止姿勢連結重建。三路結果必須一致。
- 駿衛等角色若附有重名裝備骨架，匯入及播放優先識別角色主骨架，保留舊動畫的骨名相容。
- 用目前遊戲資產的 36 個世界 Prefab 重跑 72 次 EAI FBX／VMD 匯入。36 名角色的 Blender 骨架檢查、祀／賽希／駿衛的 6 次 Blender 匯入、14 項 CTest、兩項網頁測試及部署後離線啟動通過。遊戲內姿勢尚待驗證。
- 3.6.8 回退檔位於 `artifacts/rollback/3.6.8`。

## 3.6.8（2026-11-28）

- EAI 與 Blender 匯入可使用同位置、同骨軸且跨網格矩陣一致的蒙皮扭轉子骨，重建未直接參與蒙皮的核心控制骨綁定姿勢。匯入失敗時會標示來源或目標角色。
- 新匯入及裁切的動畫會保留骨架路徑。播放優先核對同角色的路徑，舊動畫可用角色骨架中的唯一骨名。無法定位時顯示角色與骨名，日誌列出同名候選。
- 核對 7 名角色的 91 份實際快照。364 次 EAI FBX／VMD 匯入、182 組 Blender 骨架檢查、小刻的 Blender FBX／VMD 匯入、14 項 CTest、兩項網頁測試及部署後離線啟動通過。另 29 名可選角色缺少本機快照，實際遊戲內姿勢仍待驗證。
- 3.6.7 回退檔位於 `artifacts/rollback/3.6.7`。

## 3.6.7（2026-11-26）

- 遊戲內「自由相機」頁籤新增啟用與關閉按鈕。啟用時收起面板並將焦點交還給遊戲。沿用原本保存的快捷鍵。
- 記錄自由相機啟用請求的來源與失敗原因，方便區分快捷鍵、入口連線和相機取得問題。
- 14 項 CTest、兩項網頁測試、原生面板開關事件及部署後離線啟動通過。實際遊戲視角尚待確認。3.6.6 的回退檔位於 `artifacts/rollback/3.6.6`。

## 3.6.6（2026-11-25）

- 根部接觸音效的進入門檻從 2.2 提至 3.2 cm，離開門檻從 3.2 提至 4.2 cm。音效仍使用固定骨盆定位點，沿用目前音量。
- EFMI 在呈現完成後採用待更新的 DIH 頂點，讓下一幀的深度與材質繪製讀取同一份網格，避免同一幀內改寫頂點造成畫面不一致。
- 14 項 CTest、兩項網頁測試、Direct3D 11 WARP 的同幀一致性／重建緩衝區／原始與即時外型資料還原，以及部署後離線啟動通過。遊戲內閃黑和音效仍待同段動畫確認。3.6.5 的 223 個回退檔位於 `artifacts/rollback/3.6.5`。

## 3.6.5（2026-11-25）

- 移除 EFMI 開場的外型相容性提示。外型安裝指南改在 EAI 啟動器第一次開啟時顯示，支援繁體中文與英文，可用右上角 X 關閉，也可從左側重新開啟。
- 啟動器左側可切換繁體中文與英文。啟動器、遊戲內面板與網頁面板使用同一份語言偏好。
- 中英文 README 同步整理為使用手冊，包含啟動、外型安裝、語言及設定保存的操作流程。
- 14 項 CTest、兩項網頁測試、啟動器指南關閉與重開、雙語切換與重啟保留，以及部署後離線啟動與語言保存皆通過。3.6.4 回退檔位於 `artifacts/rollback/3.6.4`。

## 3.6.4（2026-11-25）

- DIH 靠身體的一段頂點維持原位，接到前端剛性旋轉以減少接縫露出。調整套用於吸附期間的記憶體網格。
- 啪啪聲依原始骨盆定位點和原始接觸範圍判定。XYZ 滑條控制吸附位置。
- 拖動吸附滑條時，遊戲視窗會顯示綠色定位點，最後一次調整後 5 秒隱藏。四種吸附的 Y、Z 可調 ±10 cm，X 可調 ±5 cm。
- 14 項 CTest、網頁滑條範圍、離線設定遷移／重啟和部署後離線啟動通過。接縫、綠點與音效尚未在遊戲內重測。3.6.3 的回退檔位於 `artifacts/rollback/3.6.3`。

## 3.6.3（2026-11-25）

- EAI 預設解除角色的近距離相機淡出。透過 CameraMono 的淡出入口於原本相機更新後清除效果，遊戲入口就緒後自動連接。
- 核對本機客戶端的相機方法名稱。14 項 CTest、相機回呼順序／失敗復原及部署後離線啟動通過。遊戲畫面尚未重測，舊著色器模組失效的原因尚未確認。
- 3.6.2 的 223 個回退檔位於 `artifacts/rollback/3.6.2`。

## 3.6.2（2026-11-25）

- 嘴部、小穴、左手與右手吸附各新增 XYZ 定位偏移。每軸 −5 至 +5 cm，跟隨各自的骨架局部方向，Num0 與網頁即時套用，放開滑條後保存。
- 舊版小穴前後偏移沿用至小穴 Z 軸，音量設定照原值讀取。
- 14 項 CTest、網頁滑條、離線升級／重啟和部署後啟動通過。尚未在遊戲內確認各外型的視覺效果。3.6.1 的回退檔位於 `artifacts/rollback/3.6.1`。

## 3.6.1（2026-11-25）

- EAI 原生 VMD 改採限制膝關節彎曲方向的迭代求解，分別處理腳踝與腳尖 IK。既有動作可重新匯入以更新骨骼資料。
- 使用同一份 VMD 和角色骨架離線比對 Blender。這次回報的動畫，小腿最大局部角差從 82.5° 降至 1.0°，大腿最大差 2.4°、腳踝最大差 1.1°。第二段樣本腿部最大差約 4.5°。
- 14 項 CTest、網頁測試、部署後離線啟動及原生匯入回歸通過。尚未進行遊戲內重測。3.6.0 的回退檔位於 `artifacts/rollback/3.6.0`。

## 3.6.0（2026-11-25）

- Num0 和網頁的「動畫匯入」新增 EAI／Blender 處理器選擇。選項會保存，預設沿用 Blender。EAI 處理 VMD 和單一人形 FBX 動畫，不需要 Blender，使用目前選取角色的 Mesh.bindposes。
- 14 項 CTest、網頁切換、離線重啟保存、部署後離線啟動與原生轉換通過。本機 VMD、約 93 MB 的 FBX 皆以主控及配角骨架轉換成功，原有 Blender 流程也通過兩個格式的匯入。比對發現部分 VMD 腳部 IK 角度仍有差異，尚未在遊戲中驗證播放。
- 新增的原生處理器約 0.99 MB。3.5.3 回退檔位於 `artifacts/rollback/3.5.3`。

## 3.5.4（2026-11-25）

**已回退至 3.5.3。** 遊戲日誌確認測試用的陳千語及佩麗卡外型缺少所需形變鍵。回退後 221 個執行包檔案雜湊均符合 3.5.3 備份，離線啟動通過。3.5.4 回退檔位於 `artifacts/rollback/3.5.4`。

- 小穴吸附可驅動模型專用的 Unity 開口形變鍵。定位點進入 DIH 實際網格剖面後依剖面粗細套用權重，分離後恢復原權重。缺少相容形變鍵的模型維持現有吸附。
- 13 項 CTest 和部署後離線啟動通過，涵蓋實際長度與吸附延長範圍的區別、垂直剖面及權重上限。未在遊戲中確認現有外型的形變效果。
- 3.5.3 的 221 個回退檔位於 `artifacts/rollback/3.5.3`。

## 3.5.3（2026-11-25）

- 小穴定位採用前兩版偏移的中間值。Num0 與網頁的吸附區新增前後偏移滑條，範圍 −5 至 +5 cm。
- 新增啪啪聲音量滑條，範圍 0–100%。調整套用於 papaAudio，放開滑條時保存兩項設定。
- 13 項 CTest、網頁滑條、PCM 音量縮放與離線重啟讀回設定均通過。實際遊戲定位與音效尚未重測。3.5.2 回退檔位於 `artifacts/rollback/3.5.2`。

## 3.5.2（2026-11-25）

- Num0 和網頁的「寫入橋接」改名為「保存設定」，保存的原生 INI 設定仍於下次載入時套用。
- 在本機 EAI 資料目錄建立外型清單與網格探測結果的磁碟快取。每次掃描用 INI 和相關頂點／索引檔的大小及修改時間比對，沿用未變動的外型。已保存的調整值每次從原有設定讀取。
- 快取只保存清單與探測資訊，使用同一個檔案原子更新。快取無法讀取時重新掃描。
- 13 項 CTest、網頁介面與離線啟動測試通過。以本機 19 個 INI 離線驗證，首次掃描 25656 ms，跨程序快取掃描 109 ms，快取約 666 KiB。尚未實測遊戲內面板卡頓。3.5.1 回退檔位於 `artifacts/rollback/3.5.1`。

## 3.5.1（2026-11-25）

- 小穴定位以角色的身體朝向校正骨盆前方，並將估算點往前移，減少在抬腿姿勢下對到骨盆後方的情況。
- papaAudio 改以 DIH 前進方向的根部區段估算表面接觸。定位點到根部區段的距離進入 2.2 cm 時播一次，離開 3.2 cm 後重新等待接觸。
- 診斷日誌新增根部接觸距離、接觸狀態和音效啟動次數。
- 幾何與執行期模擬測試、部署後離線啟動通過。驗證定位朝前、根部區段可觸發音效，以及分離後才能重觸發。實際遊戲畫面與聲音尚未重測。3.5.0 回退檔位於 `artifacts/rollback/3.5.0`。

## 3.5.0（2026-11-25）

- 嘴部吸附在配對動畫播放時，使用現有嘴口網格接觸判定循環播放 mouthAudio，分離或暫停即停止。
- 小穴吸附以骨盆定位點與 DIH 根部的距離觸發 papaAudio。進入 2.2 cm 時播一聲，離開 3.2 cm 後重新等待接觸。
- 使用者提供的兩個 MP3 轉為 PCM WAV，納入 git-release 與本機模組的音效資源。
- 驗證兩個 PCM WAV 可讀、13 項 CTest、音效播放路由模擬與部署後離線啟動通過。確認根部接觸持續時只觸發一次，分開後才重新觸發。遊戲內音效未重測。3.4.1 回退檔位於 `artifacts/rollback/3.4.1`。

## 3.4.1（2026-11-25）

- 小穴吸附的啟動與放開距離調整為 DIH 長度的 1.3 倍。DIH 維持原長，定位點稍微超出末端時仍會朝定位點旋轉。
- 幾何與執行期模擬測試、部署後離線啟動通過。驗證 1.3 倍邊界內會繼續轉向且維持原長，超過邊界會釋放。尚未在遊戲內重測。3.4.0 回退檔位於 `artifacts/rollback/3.4.0`。

## 3.4.0（2026-11-25）

- 內建 EFMI 已載入的原生持久參數可在 Num0 與網頁滑條拖動期間即時預覽。XXMI 在繪製執行緒套用最新值，以完整命名空間區分不同外型的同名變數。
- 「寫入橋接」可保存覆寫；目前未載入的參數仍可用原來的橋接與 EFMI 重載套用。
- 13 項 CTest、網頁滑條拖動與語系測試、XXMI 變數登錄與渲染套用測試、部署後離線啟動均通過。截圖中的外型尚未在遊戲內重測。3.3.9 回退檔位於 `artifacts/rollback/3.3.9`。

## 3.3.9（2026-11-25）

- 小穴吸附以根部到骨盆定位點的距離判斷可達性。固定長度夠得到時，每幀對準定位點，讓軸線持續通過該點。超出長度後放開並逐步回到原角度。
- 接觸點估算後固定於互動角色的骨盆局部座標，跟隨骨盆轉動，減少抬腿與脊柱彎曲造成的漂移。日誌加入定位點到根部的距離與部件長度。
- 13 項 CTest、網頁介面與語系測試及部署後離線啟動通過。離線驗證不同可達位置都落在旋轉後的固定長度軸段，超過長度即釋放。尚未在原遊戲場景重測。3.3.8 回退檔位於 `artifacts/rollback/3.3.8`。

## 3.3.8（2026-11-25）

- 配合「穿越甚大蘑境與你相逢」新增小刻（Kay）與米米諾（Mimino），可從「生成角色」清單選擇遊戲內建模型。
- 以本機新版遊戲的 NPC 資源及路徑索引核對兩名幹員的場景模型。離線宿主已驗證兩名幹員均能列出及選取。
- 13 項 CTest、網頁介面與語系測試及部署後離線啟動通過。新版遊戲實測日誌顯示 EFMI 載入回傳成功，EAI 有遊戲內動畫執行紀錄。啟動器曾顯示宿主載入失敗，單一外型的渲染與兩名幹員的實際生成尚待畫面驗證。3.3.7 回退檔位於 `artifacts/rollback/3.3.7`。

## 3.3.7（2026-11-25）

- Num0 與網頁的「外部模型調整」新增小穴、左手與右手吸附。每次只追蹤一個選定的目標，啟用時會沿用既有外型掃描，不需要寫入橋接。
- 小穴位置由互動角色的大腿根部與脊柱估算，手掌位置由手腕與中指根估算。DIH 只繞根部旋轉，依接近距離進入或離開追蹤。
- 通過 13 項 CTest、網頁介面與語系測試、離線宿主切換與部署後啟動檢查。遊戲內接觸位置尚未驗證。3.3.6 回退檔位於 `artifacts/rollback/3.3.6`。

## 3.3.6（2026-11-24）

- 獨立啟動器依目前套件位置建立宿主索引。搬移或改名後可以直接啟動，同版本在不同資料夾的索引與日誌各自保存。
- 啟動器的日誌面板和「開啟日誌」會開啟目前套件位置的日誌。
- 資料夾改名與同版本並存的索引回歸測試、13 項 CTest、介面與語系測試，以及部署後的離線宿主啟動皆通過。尚未啟動實際遊戲驗證。3.3.5 執行檔備份保存在 `artifacts/rollback/3.3.5`。

## 3.3.5（2026-11-24）

- 依遊戲日誌修正嘴部吸附。上下唇及兩側唇骨界定嘴口座標，DIH 的實際三角網格碰到唇口的薄碰撞盒後才補足開口。
- 接觸後沿垂直於 DIH 軸線的截面量厚度，避免斜角把長度算成厚度。較厚截面的張開量仍有變化，整體幅度採溫和曲線，並降低下顎角度上限。
- 離線驗證碰撞盒有間隙時維持零、相交及完全包覆時能觸發、斜角不會放大厚度。用本機 weap 網格驗證取樣張開量約 9–26 mm，尚未在遊戲內重測。

## 3.3.4（2026-11-24）

- 將嘴部追蹤與張開分開。剛性旋轉沿用動畫當前的進入深度，EAI 在 DIH 三角網格穿過唇口平面且截面進入唇口時才補足開口，分離後停止接觸層。
- 從實際交會截面量測垂直厚度，前端與後段的尺寸直接影響張開量。擴展下顎角度上限以保留較厚截面的差異。
- 用本機 `Component 9 / weap` 網格離線試切，於不同位置量到約 12–57 mm 的截面高度，沒有交會時讀值為零。遊戲內畫面尚未重測。

## 3.3.3（2026-11-24）

- 依 3.3.2 的遊戲日誌修正嘴部吸附。剛性轉向改瞄準上下唇的開口，減少瞄準點向嘴內的偏移，未辨識唇骨時用頭部方向估計嘴口。
- 穩定跟隨時用唇口附近的實際截面判斷斜角接觸，避免只因根部略在唇平面後方就跳過張嘴。沒有張嘴形變的臉部，獨立的下唇與下排牙齒會和下顎共用鉸鏈轉動，避免個別被接觸位置拖動。
- 離線測試確認斜角唇口接觸、臉頰與間隙排除，以及下唇和牙齒共用轉軸時維持間距。新版遊戲內的實際對位與張合尚未重測。

## 3.3.2（2026-11-24）

- DIH 追蹤改成以骨盆根部為支點的剛性旋轉，所有目標頂點共用一組旋轉，保持長度與截面。嘴口超出固定半徑時，末端沿原有半徑對準方向。
- 取消唇骨位移。上下唇仍提供定位與現有開口，只有實際交會才計算接觸剖面。臉部以張嘴形變或有上限的下顎轉動補足開口。
- 離線測試確認旋轉前後的根部、長度和截面寬度，以及有間隙時的接觸排除、淺入與深入口的開口差異、下顎角度上限。遊戲內畫面尚未重測。

## 3.3.1（2026-11-24）

- 依 3.3.0 遊戲日誌調整嘴部吸附的近距離判定。允許嘴部傾斜時開始追蹤，目標略超出可達距離時跟隨到可達邊界，近唇時可先產生張嘴反應。
- 增加接觸拒絕原因、嘴部正面距離、臉部寫入與 GPU 更新計數，便於確認遊戲執行時卡在哪一段。
- 近距離斜角、接近嘴唇時的張開量、超距邊界與側面排除通過離線測試。3.3.1 的遊戲內效果尚未重測。

## 3.3.0（2026-11-23）

- 依本機男管理員的逆綁定矩陣修正 DIH 網格座標。新增陳千語骨架實際使用的下顎與上下唇辨識，嘴部定位優先取當前上下唇與眼部位置。
- 「嘴部吸附」新增末端跟隨。從正面接近並在可達範圍內時，DIH 末端會跟隨嘴口，根部維持在骨盆。離開範圍會逐步還原。即時頂點資料透過遊戲程序內的 XXMI 傳遞，停用後回到原本的網格或已保存的靜態調整。
- Direct3D 11 離線測試確認兩次連續頂點更新、其他資源保持原值，以及撤回後恢復原有靜態調整。尚未在遊戲內驗證陳千語張嘴與末端對位。
- 13 個原生回歸測試及網頁測試通過，涵蓋末端追蹤的起始、放開、座標反推及根部權重。

## 3.2.0（2026-11-23）

- 在外部模型調整新增「嘴部吸附」實驗開關，每次啟動預設關閉。以男管理員的 DIH 或 weap 網格與骨盆建立接觸範圍，依播放後的姿勢判斷是否從互動角色嘴部正面進入。
- 有可辨識的張嘴形變時優先使用，否則嘗試使用下顎骨。解除接觸後平滑還原。此功能於遊戲執行時套用，MMD 原始檔與轉換後動畫維持原樣。
- 通過 13 個原生測試與網頁回歸測試。接觸測試涵蓋正面進入、退出、粗細變化、側面擦過與反向進入。遊戲內的臉部綁定及畫面效果尚未實測。

## 3.1.2（2026-11-23）

- 外部模型調整固定掃描啟動器同層的 `mod`，首次開啟面板會自動掃描。「掃描模組」與「更新清單」合併為「重新掃描」。
- 移除實驗性的 Unity 單網格預覽、設定檔載入、形變測試和預覽診斷入口。即時網格滑桿、INI 參數、寫入與停用橋接仍可使用。
- 13 個原生測試與網頁回歸測試通過。尚未在遊戲內重測。

## 3.1.1（2026-11-23）

- 修正內建 EFMI 網格滑桿必須先寫入橋接並按 F10 的限制。首次拖動與切換部件時，XXMI 會在原來的 GPU 緩衝更新該部件。調整值依外型自動保存。
- 即時網格資料存成獨立檔案並核對原始資料的時間與大小。停用後可還原原始頂點。原生 INI 變數與外接 EFMI 仍沿用寫入及重載流程。
- 14 個原生測試和網頁回歸測試通過。Direct3D 11 離線驗證首次更新、切換到第二個部件和停用後還原。另以本機 DIH 資料驗證四個繪製段可產生變形頂點。遊戲內畫面尚未實測。

## 3.1.0（2026-11-23）

- 內建 EFMI 的網格變形新增即時更新。先寫入橋接並重載一次，之後拖曳已加入橋接的網格滑桿會更新正在使用的 D3D11 緩衝。原生 EFMI 變數維持寫入後重載的流程。
- 外部模型調整支援直接掃描獨立版啟動器同層的 `mod`，並修正其跨 INI 資源名稱。
- 以本機 Endmin D-Out! 資料驗證可掃描並變形 Component 9 的四個 DIH 繪製段。原生測試確認連續滑桿更新會寫入同一緩衝，D3D11 離線測試確認 XXMI 可在兩次畫面呈現之間更新 GPU 頂點資料。尚未在遊戲場景觀察 DIH 的畫面。

## 3.0.0（2026-11-22）

- 依使用者指定更新第一碼，版本為 3.0.0。同步模組、啟動器、初始化日誌與中英文手冊的適用版本。
- 補齊獨立啟動的中英文 README：頁首明確說明已內建宿主與 EFMI；同步面板疑難排解、日誌位置與 docs 副本，修正舊版外部 EML 安裝指引。
- 移除內建 EFMI 首次指南、更新提示與版本錯誤提示中的 Discord／GameBanana 社群導流連結。首次指南改用 EAI 啟動器同層 mod 資料夾的安裝方式。
- 驗證包括 Release 編譯、封裝通知文字與版本檢查、既有 Web／語言與封裝宿主回歸。此次未重新執行遊戲內畫面驗證。
- 2.8.1 ZIP 保留供退版。

## 2.8.1（2026-11-22）

- 修正啟動後 EFMI 等待失敗時，啟動器清理流程會結束已繼續執行的遊戲程序。現在成功 ResumeThread 後即交還遊戲程序生命週期；載入失敗回報原因，並維持官方父程序直到遊戲退出。
- 根據本機先前 XXMI 的啟動紀錄，外型載入改用 XXMI Inject 接口指向本次遊戲 PID；外型啟用時補上 -force-d3d11，取代全域 HookLibrary 等待。
- 新增 launch.log，記錄遊戲 PID、啟動階段、EFMI 直接載入回傳碼、EAI 宿主載入及遊戲退出碼。啟動器日誌區同時顯示 launch.log 與 host.log。
- 新增受控程序回歸，刻意提供無效 DLL，驗證回報錯誤後程序仍存活，最後以測試事件正常結束。直接載入 ABI 與無效 PID 拒絕、正常宿主載入、封裝離線與 Web 回歸通過。
- 實際遊戲測試使用原有外型 Mod：EFMI 直接載入回傳 0，EAI 與 optional engine helpers 就緒；遊戲持續執行約 37 秒後以退出碼 0 結束，使用者確認為手動關閉。本次未逐一檢查外型或動畫效果。
- 保留 2.8.0 ZIP 供退版。

## 2.8.0（2026-11-22）

- 新增啟動器同層 `mod` 資料夾與開啟按鈕、INI 數量顯示；保留外型模組原本的子目錄、資源與外部依賴結構。
- 內建 EFMI 1.4.8 與 XXMI 1.2.2 完整渲染元件。偵測到啟用的外型 INI 後，透過 XXMI 公開 HookLibrary／WaitForInjection／UnhookLibrary 接口隨遊戲啟動，並確認載入結果。遊戲啟動流程維持內建 EAI 宿主。
- INI 使用 runtime/efmi 的 Core 與同層應用程式 mod 目錄；保留 native EFMI 的條件、材質、LOD、shader 與形態處理。關閉遊戲後可將子目錄改名 DISABLED_ 前綴停用。
- 封裝保留 EFMI／XXMI 授權與原始 manifests，來源包附官方 v1.4.8／v1.2.2 對應來源壓縮檔。模組資料夾初始為空。
- Release 編譯、EFMI 載入接口建立／釋放／再次建立、缺檔拒絕與停用目錄掃描測試通過。封裝宿主與既有受控載入回歸通過；完整角色外型與目前遊戲客戶端相容性待遊戲內驗證。
- 保留 2.7.1 ZIP 供退版。

## 2.7.1（2026-11-22）

- 啟動器改為深色側欄布局，採用橘色啟動按鈕。標題列、主內容與側欄顯示 EndfieldAnimationImporter／EAI 名稱與版本，版本由 module.json 在建置時帶入。
- 提供遊戲路徑、選擇遊戲、啟動、資料目錄與日誌目錄入口。下方顯示啟動結果與當前版本宿主日誌，支援視窗調整大小及 DPI 字體縮放。
- Release 編譯與封裝宿主回歸通過。桌面工具確認新版視窗標題，但視窗綁定失敗，截圖與按鈕操作尚未驗證。遊戲內啟動效果仍待實測。
- 保留 2.7.0 ZIP 供退版。

## 2.7.0（2026-11-22）

- 納入本機 EML 開源原生載入元件、遊戲內 Host、IL2CPP 接口、Hook 服務、具驗證的本機訊息、官方啟動入口及 XInput 元件。套件提供獨立 EAI 啟動流程。
- EAI.Launcher.exe 保存遊戲路徑，按啟動後配置 EAI 專用索引並呼叫內建載入元件，依遊戲需求處理 UAC。遊戲內操作入口維持 Num0 與手動連接。
- 宿主固定只接受 EAI ID；保留現有 EAI 設定／動畫目錄。舊 EML 自啟動指向其他模組庫時提示先卸載該自啟動。
- 保留 EML 的 AGPL-3.0 與第三方授權，另提供對應來源 ZIP 與建置入口。
- 驗證包括 Release 編譯、受控程序 Host 載入與驗證通訊、Hook 鏈、XInput ABI 轉接、封裝 EAI 的離線載入與 RPC、原生／Web／語言回歸。實際遊戲啟動與當前客戶端相容性仍待遊戲內驗證。
- 2.6.0 ZIP 保留供退版。

## 2.6.0（2026-11-22）

- 參考 EML OfflineHost 的生命週期與 EAI 現有 ABI，新增 EAI 專用離線宿主。執行檔與 EAI DLL 同置於 `native/windows-x64`，固定使用 EAI。透過 JSON 行處理命令及回覆，另將宿主日誌送到標準錯誤。
- 離線宿主使用指定的測試設定目錄，並以無遊戲環境初始化。遊戲內 Unity、Hook 與顯示功能仍使用現有遊戲宿主。
- Windows x64 Release 編譯、自有離線宿主、設定保存與重載、Web UI／語言及 EML OfflineHost 相容測試均通過。這版驗證範圍為離線宿主與封裝。
- 2.5.0 ZIP 保留供退版。

## 2.5.0（2026-11-22）

- 新增 Windows `EAI.Launcher.exe`。同一個視窗提供遊戲路徑、選擇遊戲與啟動。可帶入 EML 已保存的遊戲路徑，並記住後續選擇。
- 啟動前核對現有 EML 自啟動收據、代理 DLL 雜湊、宿主與已啟用的 EAI。若同一遊戲有指定官方啟動器，使用該入口。模組載入由已安裝的 EML 自啟動處理。
- Windows x64 Release 編譯、隔離的啟動前檢查、Web UI／語言及 EML OfflineHost 通過。實際遊戲啟動與自啟動載入待在遊戲內驗證。
- 2.4.0 ZIP 保留供退版。關閉遊戲後在 EML 重新匯入舊 ZIP，即可改用舊版 EAI。

## 2.4.0（2026-11-22）

- 新增實驗性 EFMI 網格預覽。EAI 直接讀取指定的 EFMI INI 繪製段落與位置／索引緩衝，以 Unity 網格暫時替換指定角色的一個 renderer。支援 16／32 位元索引、選填 float2 UV，以及單槽位置差量或測試用縮放形變。
- 原生面板與 Web UI 可列出綁定資料、載入設定檔、即時指定形變權重及還原原網格。預覽一次只綁一根骨頭，使用選定 renderer 的材質與 bind pose。預覽生命週期限於當前遊戲執行階段。
- 保留 2.3.3 發布 ZIP 供退版。若需退版，關閉遊戲後在 EML 重新匯入 2.3.3 ZIP，再啟動遊戲。
- 驗證涵蓋 Windows x64 Release 編譯、14 項原生 CTest、Web／語言、MMD／VMD 及隔離 EML OfflineHost。使用本機 EFMI 樣本解出 23,375 個頂點與 43,862 個三角形。遊戲內 renderer 綁定、形變效果與原網格還原待實測。

## 2.3.3（2026-10-28）

- 校準區右側按鈕依目前角色切換：未支援時為「新增支援當前角色」，已支援時為「更新當前角色參數」。原生面板與 Web UI 同步。
- 更新會保存目前互動角色對應的雙方骨架、手部與支撐參數；其他角色專屬設定不變。更新原始角色時同步更新原始回退參數，維持保存格式一致。
- 配對 ID、名稱與快捷鍵引用不變，下次快捷鍵播放解析更新後的參數。保存失敗沿用回滾處理。
- 同步中英文介面、使用手冊及版本號。
- 驗證：Release 編譯、原生回歸、中英文介面與隔離 EML OfflineHost；新增覆蓋雙方參數、原始回退一致性、其他角色保留、保存／重新載入與按鈕狀態測試。尚未遊戲內驗證。
## 2.3.2（2026-10-28）

- 校準模式選擇「已配對動畫」時保留目前選定的互動角色，包含尚待處理的角色切換；不再切回最初保存角色。
- 已支援角色載入該角色的雙方參數；未支援角色套用原始雙方參數，可繼續校準後新增支援。手動切換同一配對的角色亦遵循此規則。
- 快捷鍵的角色動畫互用與回退規則不變；切換角色時既有停止／還原流程不變。
- 同步中英文使用手冊與版本號。
- 驗證：Release 編譯、13 項原生回歸、中英文與介面測試、隔離 EML OfflineHost 通過。涵蓋已支援／未支援角色參數、待處理角色切換與實際配對選取 RPC；尚未遊戲內驗證。
## 2.3.1（2026-10-28）

- 配對預設名稱改為「主控動畫前 5 字x互動動畫前 5 字x互動幹員名稱」，以動畫顯示名稱取代內部 clip ID；字數按 UTF-8 字元計算，避免截斷中文。沒有主控動畫時使用預設姿勢名稱，來源缺失時顯示動畫缺失。
- 已配對動畫列表右側新增「重新命名」，原生面板與 Web UI 均可使用，名稱保存為自訂名稱。
- 自動修正舊版遷移留下的 clip: 內部 ID 名稱與舊自動格式；保留可辨識的自訂槽位名稱及明確重新命名。修正前沿用設定備份流程，配對 ID、動畫綁定、角色參數與快捷鍵不變。
- 本版沒有改變切換互動角色時停止／還原姿勢的流程。
- 中英文 README 與介面同步更新。
- 驗證：Release 編譯、13 項原生回歸、中英文／重新命名 UI 與隔離 EML OfflineHost 通過。測試涵蓋中文與 emoji 字數截取、名稱修復、自訂名稱保護、實際重新命名保存、空白名稱拒絕及 ID／角色支援保留。尚未遊戲內驗證命名對話框。

## 2.3.0（2026-10-28）

- 新增「已配對動畫」資料庫：同一主控與雙方動畫可保存多位互動幹員各自的主控＋互動角色參數，包含骨架、手部、支撐設定。已支援角色的專屬參數優先於互用開關；未支援時，互用關閉使用原角色，互用開啟使用當前角色與原參數。
- 校準區新增「已配對動畫」摺疊清單；選取會載入雙方動畫與參數，未支援角色切回最初保存角色。手動選擇相同雙方動畫也會辨識既有配對。
- 「準備匯出」改為「匯出成配對動畫」；「另存參數設定」改為「新增支援當前角色」。相同配對停用新增配對，已有該幹員支援時停用新增支援。快捷鍵槽位直接選擇配對動畫。
- 生成頁上方加入男女兩欄白名單，預設全開，可勾選後儲存；生成與互動角色選單只列出勾選幹員。選擇不在隊伍中的互動角色時自動生成模型。
- 舊快捷鍵預設會在載入後先備份 overlay-settings.json.before-pairs-*.json，再遷移並保留槽位。相同動畫的不同角色設定合併為支援清單；同角色不同參數的舊設定分開保留。參數檔異常或備份／儲存失敗時保留原檔。
- 保留現有設定路徑與模組 ID；允許生成與主控同名的獨立模型，仍排除主控本體作為互動對象。修正舊槽位更換來源動畫後留下配對參照的相容問題。
- 更新中英文使用手冊、介面與版本號。
- 驗證：Release 編譯、13 項原生回歸、中英文／生成／配對 UI 通過。原生測試涵蓋角色參數優先順序、互用回退、JSON 往返、無損遷移、白名單、快捷鍵與手動來源辨識。隔離 EML OfflineHost 驗證實際舊設定備份／遷移、白名單保存、配對槽位寫入與關閉；未使用玩家設定進行測試。本版尚未遊戲內驗證。

## 2.2.0（2026-10-28）

- 生成頁改為幹員選單與右側「生成」、下方「移除角色」；列出目前已知幹員，包含祀。來源資料中的內部管理員占位 ID 不列入生成。
- 生成資源路徑依所選幹員組合，僅接受內建清單的 ID，並檢查回傳模型名稱；每次保留一位，生成不同幹員會先移除原模型。
- 生成後自動設為互動角色，接入校準播放、快捷鍵預設、骨架掃描、匯入所需 bindposes 及胸部物理角色查找（仍需既有物理預設）。
- 統一互動對象枚舉，生成模型與隊伍同名時優先生成模型；生成模型不冒充 Gameplay Entity，移動狀態接口不接收模型物件。
- 移除生成角色前停止對應動畫並還原／釋放骨架控制權，清除骨架列表，保留原有互用與角色綁定規則。
- 2.1.0 的祀生成已由使用者確認成功；其他幹員資源及本版實際遊戲互動尚未逐一驗證。
- 驗證：Release 編譯、13 項原生測試、中英文與生成選單 UI、EML OfflineHost 載入／RPC／關閉通過。模擬測試涵蓋無隊伍 Entity 的生成角色播放匯入動畫／校準／快捷鍵、同名優先及移除後清理。

## 2.1.0（2026-10-28）

- 最右側新增「生成角色」頁（原生與 Web UI，中英文），提供生成祀與移除角色。
- 新增純視覺模型生成原型：使用遊戲資源接口在執行時解析 chr_0036_jsspsi_postmodel，嘗試在主控前方 2 公尺建立模型；未寫入隊伍或帳號資料。
- 模型建立／移除僅在遊戲主執行緒執行；主控或模型變更會清理；接口／資源不匹配時拒絕生成並顯示狀態。
- 祀的 conventional postmodel 路徑仍需目前客戶端實測驗證；上游既有角色預設將祀標為 incomplete model/sit chain，未將之誤認為可用生成證據。
- 本版尚未接入生成模型的互動動畫、隊伍選單或骨架校準。關閉時若沒有遊戲 tick，無法在主執行緒刪除模型，會記錄日誌並等待場景卸載清理。
- 驗證：Release 編譯、13 項原生回歸、中英文 UI 及 EML OfflineHost 載入／RPC／關閉通過；新增無接口拒絕生成與空移除測試。未執行遊戲內成功生成驗證，不保證目前客戶端能顯示模型。

## 2.0.0（2026-10-13）

- 正式版 2.0.0，移除 Alpha 版本後綴。
- 自由相機操作時可按 Esc 關閉；按住不重複觸發，關閉後保留按鍵釋放隔離，避免觸發遊戲操作。
- 自由相機下允許主鍵盤與小鍵盤 1～9 播放／停止／切換互動預設，沿用預設角色互用規則；面板編輯時不觸發動畫。
- 數字键由 EAI 讀取，原遊戲輸入仍受攔截；普通模式維持小鍵盤快捷鍵。
- 同步中英文使用手冊版本與相機操作說明。
- 驗證：Release 編譯、13 項原生測試、中英文 UI、EML OfflineHost 封裝載入／關閉通過；實際遊戲內按鍵行為待驗證。

## 1.6.7-Alpha（2026-10-13）

- 快捷鍵匯入動畫預設：關閉角色動畫互用時，使用預設保存的互動角色，不再因目前選定角色不同而拒絕播放；開啟時使用目前選定角色。
- 原預設角色與來源動畫綁定保持不變；保存角色未在隊伍中時仍提示缺少角色。
- 同步中英文 README 操作說明與版本號。
- 驗證：Release 編譯、13 項原生測試、中英文 UI 通過；包含互用關閉／開啟、保存角色存在／缺少的測試。尚未遊戲內驗證。

## 1.6.6-Alpha（2026-10-13）

- 胸部物理的角度反應與幅度上限增加為 1.6.5 的 2 倍，套用於走路與動畫播放。
- 保留局部座標方向、頻率、阻尼、速度滯後與不連續動作重設。
- README 中英文僅同步版本號。
- 驗證：Release 編譯、13 項原生測試及中英文網頁檢查通過；實際遊戲晃動效果待測試。

## 1.6.5-Alpha（2026-10-13）

- 匯入動畫加入與胸腔移動速度相反的平滑滯後，與加速度彈簧回彈合併，讓持續上下動作也有相對晃動。
- 速度與加速度使用同一短時間窗估算；速度滯後不再經過彈簧重複延遲，避免接近共振頻率時方向反轉。
- 速度項只在動畫播放／校準路徑使用，保留走路、角色互斥及原有幅度上限；暫停時自然收斂。
- README 中英文僅同步版本號。
- 驗證：Release 編譯、13 項原生測試、中英文網頁與 EML OfflineHost 載入／關閉通過；23 度傾斜的週期上下動作，比原加速度模式有更強反應，平均方向與身體速度相反，且幅度受限、暫停後收斂。尚未遊戲內驗證 Lap sitting。

## 1.6.4-Alpha（2026-10-13）

- 胸部物理改用約 120ms 的位置取樣窗，以二次曲線估算世界加速度，避免相鄰幀二次差分放大卡頓、插值節點與位置跳動。
- 取樣暖機、暫停／繼續及不連續位置重設不再把初始速度當成加速度脈衝。
- 胸腔方向只在綁定時校準，再跟隨胸腔骨頭旋轉，避免頭部／肩部獨立動作反覆重建方向、製造假加速度。
- 保留方向性慣性、停止後走路及主控／互動角色互斥選項；README 僅同步版本號。
- 驗證：Release 編譯、13 項原生測試、中英文網頁與 EML OfflineHost 載入／關閉通過；含不均勻幀率、穩定週期上下動作、單幀位置異常及頭部獨立動作不製造胸腔加速度。尚未實際遊戲驗證 Lap sitting。

## 1.6.3-Alpha（2026-10-13）

- 世界加速度轉至由頭部／肩部骨架建立的胸腔座標，以有方向的阻尼彈簧計算旋轉，再依左右胸骨的實際世界朝向轉成各自局部旋轉；移除固定週期振盪。
- 停止一方動畫後，胸部物理不再因整組動畫狀態保留而退出，改使用實際移動反應；主控與互動角色各自判定暫停／停止。
- 新增「自動套用到主控角色」，與互動角色自動套用同列、互斥；設定保存，手動選擇關閉兩種自動模式。
- 同步中英文介面、README 操作與版本號。
- 驗證：Release 編譯、13 項原生測試、中英文網頁與 EML OfflineHost 載入／關閉通過；包含上下加速度無側向輸出、旋轉胸骨方向轉換、一方停止／全部停止後恢復走路、主控骨架與時間軸，以及兩種自動模式互斥。尚未實際遊戲驗證。

## 1.6.2-Alpha（2026-10-12）

- 針對走路有效、匯入動畫幾乎無晃動的回報，新增動畫動作強度驅動：完整胸腔平移與旋轉速度驅動角色預設擺幅、上下幅度、頻率與進入／收斂時間。
- 匯入動畫不再只依賴跳躍慣性係數；FBX／VMD 校準與快捷鍵播放共用此路徑。保留非匯入動畫的既有走路反應。
- 動作停止與暫停時收斂；逐幀、拖曳、傳送、循環及角色切換清除動畫物理歷史，回呼仍只重播一次計算的絕對結果。
- 中英文 README 僅同步版本號，操作方式不變。
- 驗證：Release 編譯、13 項原生測試與中英文網頁測試通過；動畫小幅移動／純旋轉的預設擺動、暫停收斂與靜止零輸出通過；實際 EML OfflineHost 載入與關閉通過。尚未實際遊戲驗證。

## 1.6.1-Alpha（2026-10-12）

- 對照原模組 README 修正胸部物理寫入時機：加入 AnimatorMono.PreLateTick、NPCCPUAnimator.LateTick 與 ScriptAnimationJobSyncMono.CalcLayerMainStream 回呼。
- EAI 動畫／校準後計算一次絕對姿勢，動畫回呼只重播快取，不重複積分或累加角度；快取超過 150ms、角色切換、停止或控制權失效時停止重播。
- PreLateTick 以 AnimatorMono.m_animator 選取目標角色；缺少必要入口時提示並停止套用，不影響其他動畫功能。
- 新增動畫回呼數、重播次數與實際角度，以及骨架綁定／入口狀態日誌，供遊戲內確認。
- 驗證：Release 編譯、13 項原生測試與中英文網頁測試通過；覆蓋後重播、不累加、快取逾時與待重設時停止重播通過；實際 EML OfflineHost 載入與關閉通過。尚未實際遊戲驗證。

## 1.6.0-Alpha（2026-10-12）

- 新增「胸部晃動」頁：總開關、自動跟隨互動角色、手動指定隊伍角色；設定保存，總開關關閉時子控制停用。
- 內建原模組 20 個角色的骨架／軸向／預設資料；不作用於主控，缺少預設或骨架時提示。
- 以胸腔位移與旋轉變化驅動阻尼擺動，在動畫與校準後套用；暫停收斂、時間跳轉／循環／傳送與角色切換重設。
- 同步中英文介面與手冊，加入原模組致謝及預設資料授權聲明。
- 驗證：Release 編譯成功；13 項原生測試、網頁操作及中英文測試通過；實際 EML OfflineHost 載入 ZIP、取得 20 個角色預設、回覆與關閉通過。尚未遊戲內驗證視覺效果。

## 1.5.0-Alpha（2026-10-10）

- 骨架控制權改由 EAI 內部管理，移除對 BetterEndfield.Host.dll 與其 PoseLease 匯出的依賴；內部控制權不協調其他模組。
- 保留取得／檢查／釋放控制權與停止還原流程，新增過期 token、不同擁有者及並行取得測試。
- 檢查 EML V1 的遊戲入口、必需方法與 Hook 結果；重試時清除舊方法資訊，日誌記錄各能力就緒狀態。
- 安裝入口、介面提示與中英文手冊改為 EML；既有資料位置維持不變，不搬移資料。
- 驗證：Release 編譯、12/12 原生測試、中英文網頁測試通過；入口測試使用 EML SDK 頭文件編譯。由 EML 實際 OfflineHost 載入打包 DLL，初始化、訊息回覆、離線入口未就緒回報及關閉均通過；EML Hook 測試通過。
- 實機證據：既有 EML 日誌顯示 1.4.0 的遊戲更新與相機 Hook 已連接，播放失敗訊息為缺少 pose contracts 或 pose leases；本版解除外部 pose leases 依賴。新版遊戲動畫、骨架校準與自由相機視覺效果尚未實機驗證。

## 1.4.0-Alpha（2026-10-10）

- 校準動畫選擇下方新增小紅字：目前角色與初始匯入綁定角色不同時，提示骨架風險及重新匯入方式。
- 互動預設頂端新增「啟用角色動畫互用」，預設關閉並保存選項；勾選後才允許其他角色校準的設定套用到目前配角，顯示身高與位置偏移紅字。
- 「讀取設定 JSON」改為「讀取參數設定JSON」，與「套用已準備設定」同列。
- 移除小鍵盤啟用選項，快捷鍵固定啟用；Num Lock 仍需開啟。
- 同步中英文介面與使用手冊。未加入自動身形補償，保留 1.3.6 的骨架播放方式。
- 驗證：Release 編譯、10/10 原生測試、網頁 UI 與中英文測試通過；ZIP 內容與版本驗證通過。未進行遊戲內驗證。

# 退回 1.3.6-Alpha — 2026-10-10

- 依使用者要求撤回 1.3.7 的身形／局部位移補償，原始碼、轉換器、介面版本與中英文手冊還原到 1.3.6。
- 保留 1.3.6 的跨互動角色播放實驗，並保留 1.3.7 歷史紀錄與 ZIP。使用既有 1.3.6 ZIP，不覆蓋或重新發布同版本。
- 還原後 Release 重新編譯、10/10 原生測試及網頁操作／語言測試通過；原始碼與保存的 1.3.6 備份一致，DLL 版本已核對。

# 1.3.7-Alpha（跨角色局部位移補償實驗）— 2026-10-10

- 新匯入 FBX／VMD 的共用轉換器保存每條軌道的 reference_position（來源角色 Mesh.bindposes 推導的局部位置），並為骨盆保存骨盆－小腿－腳的平均鏈長 reference_length。
- 跨角色配角播放時，以目標播放前局部位置作基準，套用「目標基準＋（動畫位移－來源基準）×比例」。骨盆優先使用雙腿鏈長比例，其餘帶位移軌道使用局部骨長比例；退化或過大比例退回 1。
- 只在来源與目標角色不同時補償；同角色、主控及舊式相對動畫維持原路徑。旋轉、身體寬度各軸縮放及接觸 IK 尚未處理；目前轉換器主要為骨盆輸出位移軌道。
- 舊動畫沒有新參考欄位時維持原方式並寫入日誌，需重新匯入才能測試。來源參考隨保存／另存片段保留；不把動畫第一幀誤當靜止骨架基準。
- 保留 1.3.6 ZIP 與 artifacts/eai-1.3.6-before-proportion 原始碼備份，可退版。中英文手冊同步實驗說明及版本。
- 驗證：Windows x64 Release 編譯、10/10 原生測試、網頁操作／語言測試通過；新增比例位移計算及裁切參考欄位保留檢查，轉換器 Python 語法檢查通過。ZIP 版本／DLL／完整性／排除項檢查通過。未進行 Blender 端到端轉換及遊戲內驗證；目標局部基準取自播放前姿勢，不宣稱等於目標 Mesh.bindposes。

# 1.3.6-Alpha（跨互動角色實驗版）— 2026-10-10

- 匯入的 FBX／VMD 配角動畫在校準播放時保留目前選擇的互動角色，不再強制切換到來源幹員；播放互動預設時使用面板目前選擇的角色，覆寫僅作用於此次播放的設定副本。
- 放寬配角動畫的來源角色身分檢查；仍要求角色存在於隊伍、唯一骨架名稱對應及有效骨架／支撐／租約。主控角色與主控動畫綁定維持原規則；舊式相對診斷動畫不套用此實驗路由。
- 保留原動畫 JSON、來源綁定與保存的預設目標，不作跨角色重新轉換或骨架尺寸補償。不同角色可能有局部位置、身形及接觸偏差；本版用於測試。
- 可重新安裝 artifacts 的 1.3.5-Alpha ZIP 退版；修改前來源備份位於 artifacts/eai-1.3.5-before-cross-character。未覆蓋舊 ZIP。
- 驗證：Windows x64 Release 編譯、10/10 原生測試、網頁操作與語言測試通過。新增另一角色校準／預設啟動、未修改來源與保存預設、缺少隊伍目標仍拒絕等測試。ZIP 版本／DLL／完整性／排除項檢查通過。未遊戲內驗證，測試不代表所有角色骨架均相容。

# 1.3.5-Alpha — 2026-10-09

- 修正同步主控／配角動畫時，「繼續／暫停時間軸」未讓另一方持續播放：對齊時間的延後 seek 原本在下一次遊戲更新強制設為暫停，現在保留最新播放／暫停狀態。
- 直接拖曳／逐幀仍會暫停；同步繼續播放會對齊兩方時間後一起播放，兩邊的暫停切換均保持一致。
- 驗證：Windows x64 Release 編譯、10/10 原生測試、網頁操作／語言測試通過；新增經過 Gameplay 更新後主控與配角雙向繼續／暫停檢查，並保留独立播放與時間拖曳回歸測試。ZIP 完整性／版本／DLL／排除項檢查通過。未遊戲內驗證。

# 1.3.4-Alpha — 2026-10-09

- 移除原生與網頁自由相機的啟用勾選框，面板保留快捷鍵設定、隱藏遊戲UI選項、重設位置及狀態；使用已設定快捷鍵切換相機。
- 動畫匯入改回主控在上、互動角色在下；列表分成主控動畫列表與互動動畫列表，依既有綁定角色分類，保留排序及刪除操作。
- 同步中英文翻譯、README 操作說明與版本號。
- 驗證：Windows x64 Release 編譯、網頁操作與語言測試通過，包含兩種動畫分流與啟用勾選框移除。ZIP 完整性、版本、DLL 路徑及排除項檢查通過。未遊戲內驗證。

# 1.3.3-Alpha — 2026-10-09

- 自由相機頁新增「啟動相機時隱藏遊戲UI」，預設不勾選並保存本機偏好；原生與網頁中英文介面同步。
- 相機啟用且勾選時，掃描並停用遊戲 Unity Canvas；記錄原本狀態，退出相機或取消勾選時還原。每 250ms 掃描新出現的 Canvas；已销毀物件跳過。EAI 原生面板與 GPU 等獨立疊加資訊不變。
- 按住左／右 Shift 將自由相機移動速度加倍，不更動滑鼠轉向速度。
- 驗證：Windows x64 Release 編譯、10/10 原生測試、網頁操作／語言測試通過；新增 UI 原本啟用／停用狀態還原及二倍速度檢查。ZIP 完整性、版本、DLL 與排除項檢查通過。未實際遊戲內驗證；Canvas 掛鉤不可用時記錄日誌並保留 UI。

# 1.3.2-Alpha — 2026-10-09

- 動畫匯入頁改為主控左欄、互動角色右欄：第一列左右分別匯入主控／配角 FBX/VMD；第二列為主控預設姿勢／配角 JSON。
- 原生面板與網頁介面同步，Blender 路徑與動畫列表保持共用；中英文手冊同步位置說明與版本號。
- 驗證：Windows x64 Release 編譯及網頁操作／語言測試通過；ZIP 完整性、版本與執行資源检查。未遊戲內驗證。

# 1.3.1-Alpha — 2026-10-09

- 修正自由相機 WASD 仍控制角色及切換快捷鍵無效的輸入路徑：移除低階鍵鼠回呼依賴，使用獨立按鍵輪詢；在 GetRawInputData／GetRawInputBuffer 擷取原始鍵鼠，再清除遊戲收到的操作。
- 啟用時停用遊戲 InputManager 的輸入群組並確認結果；關閉時還原原有啟用狀態。必要輸入／相機掛鉤或輸入群組不可用時拒絕啟用並記錄原因。
- 在 Cinemachine 最後寫入 Unity 相機後重新套用自由相機位置與角度，避免 TailLateTick 的輸出被後續遊戲更新覆蓋；退出還原最新遊戲視角。
- 增加啟用與輸入封包診斷日誌，保留使用者保存的快捷鍵。
- 驗證：Windows x64 Release 編譯、10/10 原生測試及網頁操作／語言測試通過。測試包含原始鍵鼠攔截、快捷鍵按下／放開、原有輸入狀態還原、最後相機更新覆蓋後重新套用。未進行實際遊戲內驗證；1.3.0 的遊戲內輸入／相機問題由使用者回報，模擬測試不能代替遊戲驗證。

# 1.3.0-Alpha — 2026-10-09

- EFMI 左邊新增自由相機頁籤：面板開關、可保存快捷鍵（預設 F9）、WASD 移動、E/Q 升降、右鍵拖曳及回角色附近。
- 攔截 InputManager 動作派送、鍵盤／手把按鍵讀取、Rewired 移動軸與按鍵，並捕捉 Win32 鍵鼠；必要輸入掛鉤缺失時拒絕啟用。
- 相機在原遊戲更新後寫入；退出還原遊戲視角，按鍵放開後恢復輸入；面板開啟時暫停操作，失去焦點或相機／主控變更時自動退出。
- 中英文原生／網頁介面與使用手冊同步。
- 驗證：Release 編譯、9/9 原生測試、網頁操作與語言測試通過；FBX/VMD 轉換器與 1.2.3 基準一致；ZIP 執行檔／版本／排除項檢查通過。實際遊戲中全量快捷鍵與相機 ABI 尚未驗證。

# 1.2.7-Alpha — 2026-10-09

- 骨架參數右側數值可點擊輸入負數與小數，保存前檢查範圍；英文介面同步。
- 移除 EFMI 即時網格調整 UI、控制命令與 GPU 掛鉤；保留掃描、網格參數及寫入橋接後重載功能。
- 驗證：Release 編譯、原生與網頁回歸測試及 ZIP 封裝檢查；未進行遊戲內驗證。

# EndfieldAnimationImporter 更新紀錄

## 1.2.6-Alpha（2026-10-09）

- 主控與配角 FBX／VMD 選檔視窗分別記住上次接受匯入的資料夾；成功排入匯入時保存到本機 overlay-settings.json，重啟遊戲後恢復。取消、檔案無效或忙碌拒絕不更動紀錄。
- 原生／網頁開啟的原生選檔視窗共用紀錄。開啟時取得最新設定；資料夾不存在時回到預設 examples 位置。兩方資料夾獨立，支援 UTF-8 路徑。
- 舊設定缺少 animation_import_folders 欄位時保留原行為；匯入資料夾屬於本機偏好，不因 BEM 基本設定變更而丟失。
- 同步中英文 README 的操作說明與 1.2.6-Alpha 版本號。Windows x64 建置、原生 9/9 與 UI／語言測試通過；尚未手動驗證 Windows 選檔視窗。

## 1.2.5-Alpha（2026-10-09）

- FBX／VMD（主控與配角）匯入完成只加入動畫列表，不自動選取動畫、切換主控姿勢或排入校準預覽，避免第一支匯入後立即取得骨架控制而擋住後續匯入。
- 動畫 JSON 匯入本來即只更新列表，保留其行為；校準區手動選取動畫仍建立暫停預覽。正在播放時匯入所需的即時骨架掃描限制仍保留，本版未實作播放中背景匯入。
- 完成提示改為請至校準區選擇動畫，同步英文提示及中英文手冊的匯入流程與適用版本。版本號避開已撤回的 1.2.4，不覆蓋既有 ZIP。
- 保留恢復後 1.2.3 的 FBX／VMD 轉換器；不包含 1.2.4 的腿部 IK 覆寫。
- 驗證：Windows x64 建置、9/9 原生測試與 UI／語言回歸；新增連續主控／配角加入列表時保留校準選擇、不排預覽、不取得骨架控制的檢查。尚未遊戲內驗證。

## 2026-10-09：撤回 1.2.4，恢復 1.2.3-Alpha

- 使用者回報睡girl 未解決且原本正常的 onthefloor 出現扭曲，撤回 1.2.4 的膝蓋平面／來源 FK 扭轉覆寫，不把單一動作的數值測試視為通用相容性證明。
- git-release 的 FBX／VMD 轉換器、module.json 與 UI 已從原 1.2.3 ZIP 還原；版本顯示及中英文 README 適用版本回到 1.2.3-Alpha。沿用原 1.2.3 ZIP，不覆蓋、不重新產生同版本產物；1.2.4 ZIP 保留歷史但不建議使用。
- 1.2.3 的骨名別名合併與初始站位扣除保留。原本大腿問題仍未解決，目前沒有經遊戲內及多種 VMD 證實的通用修正。
- 1.2.4 已重新匯入的動畫含有錯誤轉換結果；回到 1.2.3 後需重新匯入原始 VMD，才會替換動畫庫的同 ID 資料。既有手動骨架參數不自動修改。

## 1.2.4-Alpha（2026-10-09，已撤回）

- VMD 腿部重定向新增雙骨 IK 彎曲平面修正：用來源 FK 大腿姿勢決定膝蓋方向，避免 Blender 無限制髖部 CCD 為追蹤腳部而將膝蓋扭向兩側；軸向扭轉也以來源 FK 為基準。
- 保留 MMD 已求值的腳踝／腳趾位置、腿長與 IK 開關；IK 關閉／部分影響不覆寫，伸直或彎曲平面退化時使用原求值平面。沒有加入角色專用固定角度，FBX 匯入不套用此修正。
- 轉換報告新增 leg_ik_plane；需重新匯入 VMD 才更新既有動畫 JSON。仍使用近似標準 MMD 骨架，不能保證與原模型比例完全相同。
- 實際睡girl 首幀來源膝蓋高度從約 0.874 改為 1.024（骨盆約 0.836，來源 Blender 座標）；轉換到遊戲的大腿／小腿方向與修正後來源一致。完整 52.67 秒動畫轉換並通過原生解析，317 個抽樣姿勢驗證腳踝／腳趾矩陣不變、腿長與有限數值。
- 回歸：雙腿對稱、伸直／退化、IK 關閉／部分影響及彎曲平面測試；實際 62 cgl pos (girl)、IK-only、30 指節、鏡頭／燈光忽略與純鏡頭拒絕測試通過。初始站位偏移測試、9/9 原生、UI／語言、骨名別名與標準 MMD 測試通過，Windows x64 建置完成。
- 中英文 README 同步適用版本號；尚未遊戲內驗證。

## 1.2.3-Alpha（2026-10-09）

- 修正 VMD 骨名全形／半形及別名正規化後重複而拒絕匯入的問題。合併同義骨名的不同幀；同幀優先保留非零動作，再依標準骨名精確拼法及來源字典序決定，保留選中鍵的插值資料。
- 忽略不受支援的骨名重複；轉換報告新增 merged_bone_aliases、overlapping_bone_keys 與衝突選擇規則，來源檔案不修改。
- 實際以 62 cgl pos (guy).vmd 測試：上半身2／上半身２、上半身3／上半身３成功合併；上半身2 有效旋轉保留。Blender 轉換成功並通過原生動畫解析（0.6 秒、53 軌、124 鍵）。
- 新增免 Blender 的 VMD 別名測試並加入 GitHub Actions；覆蓋零動作占位、不同幀合併、衝突優先順序、字典順序無關及不支援骨名。
- Windows x64 建置、9/9 原生測試、VMD 別名、標準 MMD、UI 與語言回歸測試通過。同步中英文 README 適用版本；尚未遊戲內驗證。

## 1.2.2-Alpha（2026-10-08）

- 導入頁改為左側「導入主控 FBX / VMD」、右側「主控預設姿勢」，移除姿勢選單的「自行導入」選項。匯入／選取主控動畫仍會直接啟用主控動畫，舊設定的 imported 值保持相容。
- 主控／配角校準的「循環校準動畫」右側新增「同步主控/配角動畫」，兩處共用勾選狀態並保存在面板設定；同步播放、停止、暫停、拖曳時間／逐幀及起終點標記。關閉時保留獨立控制。
- 同步時間以秒數套用並限制在各方動畫長度；起終點先檢查兩方至少 0.2 秒區間，無效時不部分修改。保存片段、支撐與循環開關仍可各自設定。
- 校準播放不自動收起介面，開啟面板時也能啟動；使用者以 Num0／Esc 關閉面板。停止維持面板開啟。
- 同步原生／網頁介面與英文翻譯、中英文 README 操作說明及適用版本。
- 驗證：Windows x64 編譯通過，9/9 原生測試通過（含雙方同步 seek、step、mark、play/pause、完整停止還原及獨立控制回歸），網頁 UI 與語言測試通過。尚未遊戲內驗證。

## 1.2.1-Alpha（2026-10-08）

- FBX／VMD 匯入以第一個實際求值動畫幀的骨盆位置作為原點，扣除來源初始 XYZ 站位偏移；主控與配角共用此規則。保留後續相對位移與旋轉，沒有鎖死骨盆。
- 此為轉換器修正：既有動畫 JSON 不會自動改寫，需重新匯入原始 FBX／VMD；校準與雙方時間軸行為不變。
- 驗證：Blender 根位移回歸確認初始 XYZ 歸零、後續 XYZ 位移保留與來源場景平移不影響輸出；實際 Rough Men 的 1058 個骨盆鍵旋轉不變且只扣固定偏移，Rough sex Girl 轉換通過解析並確認相對位移在簡化容差內保留。Windows x64 建置、9/9 原生測試、網頁 UI／語言與標準 MMD 測試通過。
- 尚未遊戲內驗證。同步中英文手冊適用版本號；舊發布 ZIP 保留。

## 1.2.0-Alpha（2026-10-08）

- 新增「導入主控 FBX / VMD」：讀取主控 Mesh.bindposes 與骨架參考，輸出綁定目前男管／女管的完整主控動畫；配角匯入路徑保留並標示角色。
- 主控預設姿勢改為選單，依序為無／自行導入／站立與既有摟腰、摸頭姿勢；自行導入使用獨立主控動畫，不疊加程序式姿勢。
- 校準模式新增可獨立收合的「配角動畫校準」與「主控動畫校準」。兩方分別選動畫、支撐、循環、播放／暫停／逐幀、區間標記與保存／另存片段；選取後建立第一幀暫停預覽。
- 共用的準備匯出到互動預設、另存參數設定、設定狀態與說明留在兩個子選單之外。雙方動畫選擇、主控姿勢與支撐隨同一份 JSON／快捷鍵預設保存。
- 動畫解析器與裁切保留 controlled／partner 角色及目標角色；預設新增可選 controlled_animation／controlled_pose／controlled_support 欄位，舊設定缺少欄位時保留舊附加姿勢行為。
- 播放時各自使用時間、暫停與區間循環狀態；停止單方只還原該方動畫覆寫，雙方都停止時還原站位並釋放控制。支撐依自己的骨架與租約執行。
- 網頁時間軸固定使用 timeline（配角）／controlled_timeline（主控），避免主控操作覆蓋配角資訊；列表按角色篩選，缺失的主控動畫在預設中顯示缺失。
- 同步中英文 UI、docs 與 repo 的兩份使用手冊版本與新操作流程、技術說明。
- 驗證：Windows x64 建置、9 項原生回歸、網頁雙角色 UI／JSON／逐幀與語言回歸、內建 MMD 骨架測試通過。新增雙方獨立時鐘、區間、還原、主控腳支撐、性別不符、JSON／插槽往返及舊格式相容測試。
- 使用本機 Rough Girl.vmd 與 FBX_107_character001.fbx 成功轉成男管動畫，約 73.3 秒／266.7 秒、各 53 軌道，通過原生解析。主控 VMD 額外驗證 30 手指、手臂、IK-only、半形骨名、忽略鏡頭／燈光與純鏡頭拒絕；私人動畫與轉換結果不封裝。
- 遊戲內的實際雙角色姿勢與 UI 排版尚需試跑確認；本次未發布到 GitHub，僅產生新版本 artifacts ZIP，不覆蓋舊版，不封裝 docs 或舊翅膀描述。

## 1.1.1-Alpha（2026-10-08）

- VMD 改為「直接選檔 → 綁定所選幹員」，移除原生／網頁的 PMX 選檔與必選檢查；舊 mmd_model 設定不再使用。
- 新增 EAI 自行建立的通用 MMD 骨架，包含身體、30 個手指關節、手臂扭轉、中心／全局位移與腳／腳趾 IK；不使用山風或其他私人模型資料。
- 統一處理全形／半形 IK、數字及常見肘／膝／人差指骨名；自訂骨骼列入轉換報告。只將骨架與 IK 資料送入動作匯入器，鏡頭、燈光、表情不匯入。
- Rough Girl.vmd 不提供任何 PMX 即成功轉換，約 73.3 秒、53 軌道。加入手臂／手指與鏡頭／燈光的複本測試、半形 IK 名稱的 IK-only 動作與純鏡頭拒絕測試通過。
- 新增無 Blender 的內建骨架／階層／30 手指／IK／無網格 PMX 往返測試至 CI；Windows x64 編譯、9 項原生測試與 UI／語言回歸通過。遊戲內姿勢尚未驗證。

## 1.1.0-Alpha（2026-10-08）

- 新增動作專用 VMD 匯入與 PMX 參考模型選檔／路徑保存；原 FBX 選檔入口改為 FBX / VMD。
- 使用固定版本 MMD Tools 在隔離的 Blender 背景程序讀取 PMX 骨架、VMD 插值、IK 與附加變換，再轉向所選幹員的 mesh bind poses。MMD 以 30 fps 取樣。
- 轉移身體、四肢與手指；不匯入鏡頭、燈光、表情、材質、模型或物理。報告列出缺少的來源骨骼與忽略的軌道；不同 PMX 對應不同動畫 ID。
- 套件包含轉換程序所需 MMD Tools（GPL-3.0-or-later）與 OpenCC（Apache-2.0）來源及授權，不包含提供測試的 VMD、PMX 或貼圖；不需使用者自行安裝 Blender 外掛。
- Rough Girl.vmd 配合山風 PMX 與小陳實際 mesh bind poses 轉換成功，73.3 秒、53 軌道，通過原生動畫格式驗證。另以複本加入手臂／手指動作及鏡頭／燈光軌道，驗證四肢運動、30 個手指關節、有限且正規化的旋轉與不受鏡頭影響的時間長度。
- Windows x64 編譯、9 項原生測試（含 VMD 排隊／PMX 必要性／並行拒絕／FBX 相容）、UI 與語言回歸通過。尚未遊戲內驗證。

## 1.0.4-Alpha（2026-10-07）

- 移除動畫啟動前的 0.4～3 公尺距離、0.25 公尺高度差與遠距離視線限制。隊伍中的已建立模型可從遠處開始動畫。
- 雙人站位依主控位置與朝向建立，不依配角原本待機位置；配角在第一幀直接定位，握手亦不繼承遠處地面高度。
- 保留隊伍成員、角色綁定、有效模型／骨架與姿勢租約檢查。未建立模型仍無法播放，未新增角色生成機制。
- 遠處直接定位寫入目標座標，避免插值終點從大座標相減產生殘留誤差；雙人放置不再播放接近過程。
- 加入遠距離／高度差、重疊位置、主控朝向與停止還原測試。Windows x64 編譯、9 項原生測試、UI 與語言回歸均通過。未新增遊戲內驗證。

## 1.0.3-Alpha（2026-10-07）

- 遊戲內面板標題列最左邊與網頁分頁列最左邊加入繁體中文／English 選單，切換後即時更新文字。
- 遊戲內語言保存於 Interaction/ui-language.txt；網頁使用 localStorage，兩者獨立保存。
- 加入英文按鈕、功能區、時間軸、支撐、骨架分類、提示及原生檔案視窗翻譯。使用者動畫名稱、ID、檔案路徑及參數資料保留。
- 翻譯來源統一為 ui/translations.tsv；tools/generate_translations.py 產生原生／網頁詞庫。Release 只附網頁執行用 JS，不附 TSV、產生器或文件。
- 新增 README.en.md，中文手冊加入英文連結與語言使用方式；保留 repo README 中使用者既有調整。
- Windows x64 編譯、9 項原生測試、原 UI 回歸與語言切換／偏好／動態更新／還原測試通過。未新增遊戲內驗證。

## 1.0.2-Alpha（2026-10-07）

- 修正 EFMI 橋接測試的路徑比較：使用 filesystem::equivalent 確認輸出位於所選實際資料夾，避免路徑正規化／Windows Junction 造成誤判。未停用橋接輸出位置檢查。
- 增加含「.」路徑的正規化檢查，並以 TEMP 指向 Windows Junction 驗證。
- 本機原生 8 項測試及 Junction 情境通過；重新編譯 DLL 與打包。GitHub 遠端需推送後再次確認，未新增遊戲內驗證。

## 1.0.1-Alpha（2026-10-07）

- git-release 整理為可獨立建置的原始碼 repo：src、CMake、測試與必要 vendored headers。
- 保留使用者既有 UI、工具與 README；舊 DLL／workflow 已備份至 artifacts 的 repo-migration-backup 目錄。
- GitHub Actions 改為 Windows x64 編譯與測試後打包，不再壓縮既有 DLL。
- 發布 ZIP 僅包含新 DLL、必要執行資源、範例與授權說明；排除原始碼、測試、建置腳本、docs 與外部模型描述。
- 發布工作保留原有預設分支自動發布行為，也支援版本標籤；舊 Release 與本機 ZIP 不覆蓋。
- CI 使用合成 EFMI 測試資料，不依賴本機 Mods 或旁邊的 BEM checkout。
- 本機 Windows x64 編譯成功，8 項原生測試與 UI 回歸測試通過；ZIP 完整性、內容排除、新 DLL 一致性及同版本禁止覆蓋驗證通過。GitHub Actions 尚未在遠端執行，未新增遊戲內驗證。

## 1.0.0-Alpha（2026-10-07）

### 發布包更新（2026-10-07）

- 遊戲內控制面板標題改為 `EAI面板(Num0)`，展開與收合一致。
- 文件僅保留於專案 `docs/`，Release ZIP 不含 docs／doc。
- Release ZIP 移除 external-models 說明資料夾與舊翅膀描述檔；通用 EFMI 掃描保留。
- 後續程式更動即更新 artifacts 套件；每版更新本紀錄，使用手冊僅按要求更新。
- 面板標題修改已編譯通過；未新增遊戲內驗證。

- 首次公開發布版本，以 0.31.1 功能為基礎。
- 名稱改為 EndfieldAnimationImporter，版本改為 1.0.0-Alpha。
- 移除寫死本機 EFMI 路徑的 perlica-wings.json；通用 EFMI 資料夾掃描保留。
- 使用手冊位於 docs/README.md；舊開發紀錄保存於本文件下方，歷史段落可能與現行功能不同。
- 發布文件僅維護於專案 docs/，不打包進 Release ZIP；明確要求 Release 時再更新發布套件。

---

# 0.29.4 Deferred Context 路徑

F10 已確認會改變模型，表示檔案橋接有效；但即時狀態仍未觀察到任何相同大小的候選。前版只從立即 Context 採集方法地址，未採集各顯卡 Deferred Context 的獨立方法地址。本版兩者一併注册，共最多十六組 next relay，重複地址去重。

延後錄製時收集綁定候選，不在 Deferred Context 做 staging Map 或即時上傳。ExecuteCommandList 執行後從立即 Context 處理讀回及待更新資料，保留完整內容匹配要求。狀態新增「提交」計數。GPU 回歸測試實際建立 Deferred Context、錄製頂點綁定、FinishCommandList、提交到立即 Context，再確認讀回與即時更新。

這修正了尚未覆蓋的渲染路徑，但使用者環境的根因仍未確認。更新重啟後照常啟用即時、寫入橋接、F10，再拖曳測試。

# 0.29.3 從實際綁定資源驗證網格

0.29.2 遊戲測試已有建立與渲染回呼，但沒有內容匹配。本版增加 VS／CS 的 Shader Resource、頂點 Buffer 綁定及複製來源候選探索，減少依賴建立時初始資料。只對與已寫入檔案相同大小的 Buffer 做非阻塞 staging 讀回；完整內容唯一匹配後才允許既有 DEFAULT Buffer 更新，不凭大小直接修改。

每次寫入最多檢查 64 個候選；失敗候選不逐幀重讀。讀回使用 DO_NOT_WAIT，不主動 Flush 等待 GPU。狀態增加綁定、尺寸候選、讀回與等待網格數量。重新寫入會清空候選與舊捕獲。

更新重啟後啟用即時、調整網格、寫入橋接、F10，模型顯示後再拖曳。GPU 測試涵蓋建立入口未觀察到的 SRV 資源：讀回完整匹配後接通並更新，拒絕同大小但不同內容的資源。實際 EFMI 遊戲效果仍待確認。

# 0.29.2 即時入口覆蓋修正

之前只使用預設顯卡的 D3D11 方法地址，且「建立」僅計算附帶初始資料的成功呼叫，0 無法區分未攔到入口與延後初始化。本版枚舉最多八個可建立 D3D11 裝置的顯卡入口、去除重複地址，各入口保存独立 next relay。新增完整 UpdateSubresource 填入資料時的精確比對，並在 CopyResource 前嘗試上傳，避免資料先被複製再更新。

仍只接通完整內容唯一匹配的可更新 DEFAULT Buffer，部分更新與未知格式不捕獲。狀態增加「填入／顯卡入口」，更新回呼計數不再依賴是否有待上傳資料，Num0 狀態分行顯示，不會截斷後半段。

更新並重啟遊戲後：啟用即時 → 調整該網格 → 寫入橋接 → F10 → 等模型顯示 → 檢查捕獲數量與再次拖曳。實際 EFMI 是否接通尚待驗證；這是針對已發現入口覆蓋與診斷缺口的修正，不是確認了使用者環境的根因。

# 0.29.1 即時接通診斷

尚未宣稱修復 EFMI 接通問題。本版補上「建立／匹配／不支援／上傳／更新回呼」計數，避免只有 0 個 GPU Buffer 無法判斷原因。啟用即時後，調整任一網格、寫入橋接、回遊戲按 F10 並等模型顯示，再查看狀態。

建立為 0：建立 Buffer 的攔截沒有觀察到初始化資料；建立大於 0 但匹配為 0：生成資料沒有匹配；不支援大於 0：資料匹配但 GPU Buffer Usage／CPU 存取格式不支援本版更新。上傳數只表示實際呼叫更新，不代表遊戲畫面驗證成功。

# 0.29.0 即時網格調整原型

外部模型調整頁提醒：BEM 與 EFMI 可以同時啟動，BEM 請選「XInput 自啟動」。仍須停用 BEM 第一人稱／相機模組並重啟遊戲。

使用步驟：啟用「即時網格調整（原型）」→ 調整要控制的網格 → 寫入橋接 → 回遊戲按 EFMI 重載鍵（通常 F10）。狀態出現已捕獲 Buffer 數量後，再拖曳大小、角度、位移或支點，可即時更新已接通的網格。新增其他部件或尚未捕獲的 LOD，需重新寫入並重載。

即時模式利用 BEM 共用 Hook 鏈辨識已生成網格的完整位置 Buffer 內容，背景重算後更新 D3D11 GPU Buffer；不更動原始模組檔案，也不修改 BEM 主機。只支援可更新的 DEFAULT Buffer；不可變 Buffer 跳過。原 INI 的形態／開關參數仍須寫入橋接並重載。未顯示捕獲数量代表尚未接通，實際 EFMI 遊戲環境仍待測試。

即時變動不自動保存；要保留請按「寫入橋接」。停用即時後按 F10 會回到最後写入的橋接資料。原型每次接通最多 128 MB 網格資料與 64 個捕獲 Buffer，與動畫資料無限制設定無關。法線與切線仍保留原值。

每個模組新增「全部還原預設值」，還原原 INI 宣告的參數，以及支援網格的大小、角度、位移和支點。參數需寫入並重載；已接通網格可即時還原。各組件的還原按鈕與調整項目使用相同子層縮排。

驗證：八組 CTest、網頁操作測試通過；WARP GPU 回讀確認可更新 Buffer 的資料修改成功，並跳過不可變與內容不符的 Buffer。實際 EFMI 即時接通尚待使用者測試。

# 0.28.5 快捷鍵播放保持至原鍵停止

小鍵盤 1～9 啟動的預設持續播放，再按同一鍵停止並還原。一般移動、滑鼠點擊、切出視窗與非自訂動作時間上限不再取消該预設。播放期間按其他插槽鍵不切換，先按原鍵停止；面板停止仍可使用。FBX 自動循環至停止，內建握手保持接觸姿勢。校準播放原有循環選項維持不變。

角色切換、模型重載、角色或骨架失效、租約失效及寫入錯誤仍停止並還原。停止時清除活動插槽，避免後續校準誤用保持狀態。七組 CTest 與網頁測試通過，新增握手時間上限／失焦保持、不同鍵不切換、FBX 結尾循環與原鍵停止測試。遊戲內效果待確認。

# 0.28.4 FBX 幹員名稱與校準自動選角

新匯入 FBX 在原動畫名稱與管理員附加動作後加上綁定幹員名稱，例如「原名稱 · 正面雙手摟腰 · 佩利卡」。既有動畫名稱保持原樣；重新匯入可取得新命名。

Num0 與網頁校準播放都先讀取動畫 target_character，驗證隊伍中有唯一有效對應角色後才切換互動對象，並同步互動角色區。角色缺席或存在歧義時，提示需要加入哪位幹員，保留原草稿選角；主控不符仍沿用原提示。互動預設不自動改寫角色。自動換角後需重新更新骨架清單，避免沿用前一角色的掃描節點。

七組 CTest 與網頁操作測試通過，涵蓋自動切換、缺席具名提示與 UI 同步。遊戲內播放待驗證。

# 0.28.3 新增 Draw Component 掃描格式

外部模型掃描同時支援 Perlica 的 [mesh:名稱] 與 Endmin D-Out! 的 ; Draw Component 編號 名稱 註解。保留子網格顯示條件、繪製索引範圍，解析 ib/vb0 的 ref Resource 引用；清單顯示 Component 編號 / 名稱，不猜測未命名部件的用途。

更新後至「外部模型調整」重新掃描，展開 Endmin D-Out! → 網格變形。沿用大小、角度、位移、支點設定與寫入後 EFMI 重載。原始模組檔案不修改，BEM 主機維持原版，使用前仍須停用 BEM 相機模組並重啟遊戲。

七組 CTest 與網頁測試通過；實際來源唯讀掃描可支援網格由 92 增加至 110。測試核對 Endmin shoes 的 18084 索引、407265 起點及 Component9_VB0 資源。實際遊戲變形外觀仍待驗證。

# 0.28.2 使用前須停用 BEM 相機模組

使用前請停用 BEM 相機模組並重啟遊戲。僅關閉第一人稱視角可能仍會佔用 CameraManager.TailLateTick，造成互動入口連接失敗。模組介紹名稱與網頁設定頁提供提示；BEM 目前不顯示 manifest description，因此名稱加上簡短提示。

本機 BEM 主機已還原為原始備份，本更新包不依賴主機修補、不包含自訂第一人稱。保留網格變形與其餘互動功能。

# 0.28.1 遊戲入口衝突診斷

本機日誌確認 0.27.0 連接失敗：BEM camera 模組先成功安裝 CameraManager.TailLateTick 獨占 Hook，互動模組的共用鏈因此不能加入。並非外部模型掃描改壞入口；同一入口的獨占與共用機制不能並存。模組不會強制覆寫相機 Hook。

面板與網頁現在區分入口衝突、Runtime 尚未就緒、契約不相容與其他失敗，日誌記錄階段及 BE_Result 編號。失敗時清空尚未有效的下一層指標。此版本只改善診斷，尚未修正主機／相機的共存機制；暫時需在 BEM 停用相機模組、重新啟動遊戲，再連接互動入口。僅關閉第一人稱功能可能仍保留 Hook。

保留 0.28.0 網格調整功能。七組 CTest 與網頁測試通過，衝突恢復需遊戲內驗證。既有握手素材納入 interaction/motions，建置不再依賴已搬動的根目錄 assets。

# 0.28.0 外部網格大小、角度與位移

Num0／網頁「外部模型調整」重新掃描後，各模組新增「網格變形」。展開配件即可調整大小 XYZ（倍）、角度 XYZ（度）、位移 XYZ（cm）及支點 XYZ（cm）。支點預設為網格包圍盒中心；希望繞翅膀或角的根部旋轉時，先把支點移到根部。座標是模型局部座標，不是遊戲世界座標。

調整 → 寫入橋接 → 回遊戲按 EFMI 重載鍵（本專案 F10）。預設同步同名網格，包含 LOD；網頁可以取消同步。按「還原此網格（含同名 LOD）」後同樣需要寫入及重載。停用橋接並重載也會回到原始網格，但 EFMI 持久形態參數仍遵循上一版的保存方式。

根據繪製索引只修改所選配件的頂點；每次從原始 Buffer 重新計算縮放、旋轉、位移，避免反覆寫入造成累積變形。同時替換相同檔案的資源別名，將支援的形態鍵位置差值做相同縮放／旋轉，使拍動仍以變形後網格為基礎。原始 INI／Buffer 不修改，新增 BEM.ExternalMesh.ini、BEM.GeneratedMeshes/<版本>/buffer*.buf 及 BEM.GeneratedMeshes/settings.json。舊產生版本保留，避免覆寫遊戲正在使用的 Buffer。

目前支援 float3 位於起始位置、stride 12／16 的位置 Buffer，以及 R16_UINT／R32_UINT 索引；形態鍵支援單槽 packed position delta 與每頂點一個 int32 的 map。不明格式、缺少資源、索引越界、未選網格共用頂點或衝突變形會拒絕寫入，不猜測布局。原有蒙皮權重保留，不會建立新骨架；大小與角度是靜態變形，拍動仍由原模組控制。

打包法線／切線暫時保留原始值，較大角度及非等比縮放可能造成光照不正確。建議先等比大小 1.1、角度 10 度、位移 5 cm 做遊戲內驗證。

七組 CTest 與網頁操作測試通過。實際 Mods 唯讀測試辨識 92 個支援網格，翅膀兩組 LOD 成功在記憶體產生四個 Buffer；沒有寫入遊戲模組資料。遊戲內外觀與重載效果仍待驗證。

# 0.27.0 外部模型調整、模組掃描與 EFMI 重載橋接

Num0 面板第三頁「外部模型調整」位於模組設定右邊；網頁同樣有第三頁。選擇 Mods 或單一模組資料夾，掃描 INI 網格註解／繪製條件與 global persist 參數。清單表示模組定義，不表示部件目前可見。名稱優先參考部件註解與描述檔，缺少名稱時保留變數名。

調整參數 → 寫入橋接 → 回遊戲按 EFMI 重載键（目前專案為無修飾 F10）。橋接將已修改參數轉成具名命名空間的 Constants post 賦值；只寫 BEM.ExternalControls.ini，不更動原始模組 INI、Shader 或 d3dx_user.ini。參數不是逐幀即時通訊，寫入也不代表遊戲已套用。自動拍動仍由原模組執行，想固定翅膀形態時同時關閉自動拍動。

只支援能讀取的持久數值變數；範圍由原檔數值、條件及形態鍵描述推導，未知範圍須實測。不能自動把任意網格變成關節骨架，也未新增不存在的尺寸／旋轉參數。停用橋接將自有 INI 改名為 .bem-disabled，需重載；已套用參數可能留在 EFMI 持久設定中，因此停用不等於還原數值。搬資料夾或改原模組後重新掃描。多個資料夾各自橋接同一變數可能衝突，建議固定掃描整個 Mods。

中文路徑、命名空間、形態連續值、未編輯參數不覆寫與原檔保留已有離線測試；遊戲內 EFMI 重載套用仍待使用者驗證。

# 0.26.0 通用外部模型描述檔原型

更新全部骨架同時載入 external-models 與本機 ExternalModels 描述檔。Unity 實際節點放入「模型骨架」，包含已註冊且在 Bip001 之外的骨架；沿用 XYZ 調整。EFMI 翅膀形態鍵只列辨識結果與橋接未接通狀態，尚不能控制大小或動作。規格與範例見 external-models/README.md。

# 0.25.3 待機姿勢造成的重播偏移

絕對局部 FBX 動畫固定只有旋轉軌道的節點位置，以及未寫入動畫的父節點參考姿勢。參考值按角色與骨架名稱保存，重播不再重新取用當下待機值；原本有位置軌道的骨盆等節點仍播放原始位移。停止後依所有權規則還原遊戲最新姿勢。舊 Bip001 快取相容，其他必要節點第一次播放時建立參考；無須重新匯入 FBX。離線測試涵蓋待機變化、重播、父節點及位移軌道，遊戲畫面仍需實測。

# 0.25.2 Num0 面板與一致骨架參考

面板改為小鍵盤 0（Num Lock 開啟），不再使用 F8。FBX 未控制 Bip001 的參考值以角色身份保存至本機 overlay-settings，重新播放沿用，避免每次擷取不同待機姿勢造成校準參考改變。不同角色各自保存，停止仍還原最近遊戲值。每次播放自動記錄位置与參考，便於排查移動後偏差。此版是針對已知參考重擷取問題的修正，不能宣稱已完全解決使用者所見 XYZ 偏差，仍需遊戲內比較同動畫同幀。更換實際骨架的模型需另行更新參考。

---
# 0.25.1 角色不符的具體提示

主控不符時顯示所需男管／女管與互動角色；預設角色未找到時提示加入指定角色並更新隊伍；動畫角色不符時提示需要的角色与目前角色。網頁与 F8 共用原生 detail。角色名稱來自本機上游 combat dictionary；未知角色退回 ID。

---
# 0.25.0 自動辨識男女管理員

Gameplay 主控自動識別 chr_0002_endminm／chr_0003_endminf。校準設定與互動預設保留當前主控識別，男女管切換清除主控骨架校準、清單与已準備快照，需重新掃描／校準再準備。已保存插槽不改寫身份，主控不符時拒絕播放。原女管 schema 2 設定仍可讀取。時間軸、骨架根穩定与配角 Y 跟隨皆沿用。男管骨架与附加姿勢外觀仍需遊戲實測。

---
# 0.24.8 雙角色骨架根穩定與恢復高度跟隨

FBX absolute-local 播放時也固定女管 Bip001 未被動畫控制的位置與旋轉。管理員附加姿勢略過已綁定骨架，避免同節點重複寫入。恢復互動角色跟隨女管 root Y，並保留互動角色自己的 Y 校準。±200 cm X Z 範圍保持。停止時兩人的固定骨架仍還原最近觀察的遊戲姿勢。

---
# 0.24.7 穩定 FBX 骨架根

針對日志證實暫停時模型 root 穩定，但 Bip001 仍被遊戲更新改動的情況，固定互動角色 Bip001 未被 FBX 控制的位置／旋轉至播放開始的參考值。FBX 提供該節點的動畫通道時保留通道，骨盆動畫仍播放；停止時還原最近觀察到的遊戲骨架值並釋放控制權。僅適用 absolute-local FBX 動畫。此版不宣稱所有遊戲渲染階段都已驗證，需測試暫停時 Y=80～90。

---
# 0.24.6 互動角色獨立高度與加大人物位移範圍

FBX 自訂互動的配角 root 世界 Y 使用互動開始時配角基準高度 + 配角自己的 Y 校準（cm），不再跟隨管理員 Y 或旋轉傾斜帶來的垂直分量。X Z 與朝向仍以管理員為參考。動畫本身骨盆位移不移除。雙角色「整個人物」root X Z 範圍由 ±100 cm 增至 ±200 cm，Y 与其他骨架範圍不變；網頁、F8、匯入匯出驗證一致。

---
# 0.24.5 雙角色高度診斷

此版增加定位紀錄，尚未宣稱修正視覺高度跳變。修改任一角色 root 位移或旋轉後，記錄 10 秒雙角色 root 世界／局部位置、父節點位置與縮放、骨盆／腳位置，包含遊戲更新後寫入前與模組寫入後；每秒最多約 10 次（即時參數修改另記錄）。舊 root audit 只記互動角色，無法判断管理員的跳變。

測試：暫停在同一幀，僅將女性管理員整個人物 Y 從 58 改到 60 再返回 58，等待約 10 秒，提供測試結果即可依日誌定位。

---
# 0.24.4 面板按鈕整理

時間軸合併為「繼續／暫停播放時間軸」，依播放狀態切換。保存動畫在左、匯出動畫片段在右；匯出仍保存所選動畫，如需指定區間先保存該區間為新動畫再選取匯出。準備按鈕改為「準備匯出到[互動預設]」。左右按鈕分開滑鼠懸停反饋，移出面板清除反饋。

---
# 0.24.3 F8 面板整理

功能區改用較大白色標題並可收合；校準操作依流程排列，播放／停止、逐格、標記、匯出／保存使用同列左右按鈕。时间與區間標記顯示一位小數，註解集中在各區下方並使用小字。移除 root XYZ 說明，互動預設与槽位改顯示動畫名稱，缺失時不露出內部 ID。保存與匯出及校準設定備份功能保留。修正上一格的 -1 索引被誤當成切換槽位。

---
# 0.24.2 分開保存與匯出動畫

F8 時間軸「保存新動畫片段至動畫庫」只輸入名稱，保存一份至模組動畫庫並加入列表。需要分享時，在選擇動畫選單選取該片段，按「匯出所選動畫 JSON」另選位置；匯出不建立新的動畫列表項目，不包含校準設定。

---
# 0.24.1 恢復動畫 JSON 導入

網頁與 F8「動畫匯入」頁新增「導入動畫 JSON」，讀取本模組轉換／時間軸另存的動畫資料，驗證後保存並加入列表。同 ID 更新既有項目；不套用校準設定，也不重新做 FBX 重定向。保留 0.24.0 取消單動畫容量與時長上限的行為。校準設定 JSON 仍從小鍵盤插槽讀取。

---
# 0.24.0 完整 FBX 動畫與取消單動畫上限

使用者確認後，取消轉換／匯入／磁碟載入／裁切的單動畫 1 MB 上限，取消 120 秒播放時長上限，以及單軌道 4096、單動畫 20000 key 上限。保留格式、有限數值、時間遞增、骨架／角色等驗證。

FBX 改成只生成一個「完整動畫」項目，不再自動輸出預覽加 30 秒分段。F8 時間軸可以在整份動畫內預覽、標記區間、Loop 及保存新片段。裁切不覆寫完整來源。既有分段仍保留；要取得完整動畫需重新匯入原 FBX，ID 使用新的 _full。

自訂動畫不再被校準模式固定 wall-clock timeout 截斷；以動畫時間到終點結束，暫停／Loop 可持續到使用者停止。角色失效、控制權遺失、適用移動／焦點與寫入失敗仍停止還原。其他內建互動原型的限制未一併移除。

長軌道取樣改用二分搜尋。沒有配置自動分頁載入或串流，動畫仍整份解析至記憶體。無人為單檔容量與播放長度上限，不代表系統記憶體、浮點精度與執行平台無限。

原始 FBX 512 MB／一小時來源限制、五分鐘轉換工作逾時、128 個動畫列表與目前骨架 track 相容範圍仍保留；這些不是這次要求取消的兩項單動畫限制。

驗證使用大於 1 MB、7200 秒、22001 個 key 的資料，以及原始 FBX 266.7 秒完整轉換。未使用 Computer Use，本版實際遊戲載入與長時間播放仍需測試。

---
# 0.23.0 F8 動畫時間軸與分段

## 使用

1. 選擇已匯入 FBX 動畫，按「時間軸播放／繼續（面板內預覽）」。此入口啟用校準播放並保留 F8 面板，預覽直接使用遊戲角色。
2. 拖曳「時間（秒）」滑桿會定位並暫停；需 Gameplay 回呼運作，畫面於下一次更新反映。
3. 用前一格／後一格精調，每格是 1/30 秒的編輯時間格，不代表所有來源 FBX 都是 30 fps，也不是來源 key 數。
4. 按「標記起點」「標記終點」，區間至少 0.2 秒。
5. 開啟「區間 Loop」從起點循環；關閉後回到原本整段播放／校準 Loop 規則。
6. 按「命名並保存為新動畫片段」，在原生保存視窗輸入檔名（名稱不含 .json），同時保存檔案並加入動畫列表。保存的是新的動畫資產，不是校準設定；列表刷新後選取即可播放。

## 範圍與原理

此版在目前所選片段內剪輯，例如第 1 段為 0–30 秒；沒有取消既有 FBX 自動分段，也不提供跨片段或整份 267 秒來源的單一時間軸。欲預覽另一段，先停止，再選該段並開始時間軸播放。

定位與寫骨架由 Gameplay 回呼處理，UI 只送出時間請求。定位強制完整預覽權重，允許停在 0 秒及最後一格，不被播放端淡入淡出或結束條件清除。播放／暫停沿用動畫時鐘。

裁切保留範圍內的原 key，起訖時間落在兩個 key 中間時插值產生新 key，時間減去起點；保留 target_character、manager_action、distance、角色軌道及位移資訊。裁切會重新經過 Clip 驗證、大小上限與動畫列表容量檢查。來源不覆寫。沒有額外收進骨架校準偏移；校準仍由設定匯出保存。

停止並重新啟動會重設編輯區間；標記尚不跨啟動持久保存。Loop 不做首尾無縫化。新片段若保留管理員姿勢，播放仍需要同樣角色與適當校準。

已通過 Release 編譯、四項 CTest、網頁測試，包含實際 native 邏輯的 seek、step、range loop、端點預覽及裁切旋轉／位移邊界。未使用 Computer Use，未驗證本版原生 UI 的遊戲內外觀。既有 FBX 不需重新匯入。

---
# 0.22.0 FBX 肢段方向重定向修正

已確認舊 global rotation delta 保留了來源與目標不同的參考肢段方向。這次實際佩利卡 bind pose 與原 FBX 的 0、1、2、5、10 秒抽查，左右上臂／前臂／大腿／小腿方向誤差最大 48.64 度、平均 27.18 度。

新版在旋轉差轉換後，以來源當前關節間方向校正目標肢段，再按目標父子階層重建局部旋轉。保留遊戲骨架長度與原重定向的翻轉方向資訊。相同抽查誤差降至 float 計算精度內；这不是蒙皮／手指／所有幀外觀正確的保證。ForeTwist 與 corrective 系統仍需後續研究。

本次輸出角色是佩利卡 chr_0004_pelica，最新日誌亦顯示播放佩利卡，不是陳。原來源 FBX 不變；不同角色需各自重新匯入。既有動畫不會因升級模組自動重算，必須停止播放後重新匯入同一 FBX；相同角色與管理員動作更新相同動畫 ID。測試先選「不添加動作」並保持校準歸零。

未修改本機設定；磁碟保存設定仍可見先前主控右臂大角度偏移，這不代表目前 UI 一定仍在套用它，請在測試時確認完整骨架還原狀態。本版不自動清除使用者參數。

---
# 0.21.3 介面精簡

網頁與 F8 移除 JSON 動畫導入入口及舊握手接觸校準。動畫以 FBX 導入，骨架調整統一使用完整九軸設定。校準設定 JSON 匯出／插槽讀取保留；原有動畫資料與已保存參數未刪除，舊動畫解析器仍為既有資料相容保留。

本版沒有改動重定向或姿勢算法。0.21.2 本次紀錄確認 dt 約 1/60、clipTime 前進、paused=false；after_write 的配角手臂／手掌取樣誤差接近零，before_write 則可見遊戲更新改動。這驗證此回呼內寫入，但不證明渲染時間的最終姿勢；扭曲仍需處理蒙皮輔助骨、參考姿勢與更新順序。

---
# 0.21.2 配角動畫靜止診斷

F8 校準頁新增配角 FBX 播放時間與暫停狀態。每秒記錄 Playback audit 的 before_write / after_write，包含目前 clip、目標角色、回呼 dt、站位時鐘、播放時間，以及配角六個手臂／手掌軌道的 sample、actual、sample_change_deg、sample_error_deg、previous_write_error_deg 和 key 數。

此版目的是查明陳第 1 段手部不動的 runtime 原因，沒有宣稱已修好。before_write 差異代表兩次本模組更新之間的改寫，可能是正常 Animator，不能獨自證明改寫發生於渲染前。after_write 可驗證此回呼內的最終 Transform，不等於已擷取實際渲染姿勢。

測試：匯入新版後，播放陳第 1 段 10 秒，確認未暫停，停止。可再測一次不添加管理員動作的版本。原 FBX 不需為診斷重新匯入；沒有清除或更改使用者設定。將觀察結果交回後可讀取日誌定位。

---
# 0.21.1 接觸方向與手腕修正

腰部接觸方向由骨盆的校準軸及當前脊椎方向重建正交座標，摸頭使用頭部方向。修正左手掌法線鏡像，手腕折彎上限 60 度、軸向翻掌上限 110 度，保留每秒旋轉速度限制。輔助扭轉骨保留捕捉的相對方向並跟隨上臂，不再套用未驗證的 50% / 75% 反向補償。這不等於已完成遊戲原生 twist／corrective 系統重建。

肩部仍維持站姿；本版先隔離接觸框架與翻掌問題，未加入鎖骨 IK。極端姿勢可能仍超出手臂範圍，不會拉長手臂。既有動畫不用重新匯入；停止後重新播放即可使用新的運算。保留使用者校準設定，建議先以 Root 旋轉歸零比較，再加入所需偏移。

未使用 Computer Use，實際外觀仍需遊戲內確認。

---
# 0.21.0 管理員雙手姿勢

FBX 匯入的管理員動作新增正面雙手摟腰、背面雙手摟腰、雙手摸頭。正面與摸頭採面對面站位，背面採同方向、管理員在後方。兩手獨立追蹤當前 FBX 的腰部或頭部，保留手腕角度限制、平滑、停止還原及失敗回復。

新選項在匯入時套用；既有舊「輕摟」動畫仍保留單手版本以相容原設定。要使用新動作，重新匯入原 FBX 並選擇動作，結果以不同動畫 ID 保存。動畫列表會標示所選姿勢。

接觸距離使用初始估值；大幅移動或不同身材可能需要校準 Root 或骨架，手臂不會為了碰到目標而拉長。未使用 Computer Use，本版尚需遊戲內確認接觸外觀。

---
# 0.20.0 動畫選單、校準 Loop 與手臂扭轉骨

F8 校準頁的「選擇動畫」現在開啟選單，包含內建及已匯入動畫；選取後再按播放。
網頁與 F8 校準頁均提供 Loop 開關。Loop 只在校準模式啟用，保留站位與參數並循環播放；關閉後播完目前這輪再還原。暫停仍保留當前時間。設定會保存，但不修改原始 FBX 或動畫 JSON。來源動畫若首尾姿勢不同，循環接點仍可能跳姿勢。

實際轉換報告的 UpperArm.L / LowerArm.L / Hand.L 對應左側骨架，右側亦對應右側，沒有左右交換。此版讓雙方的 UpArmTwist / UpArmTwist1 輔助骨隨手臂旋轉更新，並在停止或失敗時還原。暫用 50% / 75% 軸向扭轉分配，尚未由遊戲蒙皮權重確認；不修改未知的 ty corrective 骨。這是手部扭曲的修正嘗試，不能取代遊戲內外觀確認。

保留 0.19.3 的滑桿拖曳捕捉與管理員參考站位修正。最新場景紀錄的 root 位置誤差為 0，但不能由修正後紀錄單獨證明之前跳動的唯一原因。

安裝：關閉遊戲後由 BEM 匯入本版 ZIP，重新啟動模組與遊戲。既有 FBX 動畫可直接測試，不需要重新轉換。
驗證：Release 編譯、四項 CTest、網頁回饋測試通過；未使用 Computer Use，未做本版遊戲內目視驗證。

---
# 0.18.0 FBX 匯入與 bind pose 重定向

使用者可直接選擇 FBX，模組會在本機轉換為內部動畫資料；不需要自行製作 JSON。

使用方式：
1. 關閉遊戲，匯入本版 ZIP，再重新啟動。
2. 連接遊戲入口、選擇互動角色（本次為佩利卡）。停止播放並讓角色回到正常待機；建議先還原骨架參數，避免舊校準偏移混入動作。
3. 動畫匯入頁按「導入 FBX」，或 F8 → 動畫匯入 → 導入 FBX，選擇原始 FBX。
4. 返回 Gameplay，模組讀取 Mesh.bindposes 與骨架父子关系，啟動隱藏 Blender 程序做背景轉換。原生面板或網頁會顯示轉換狀態；最多等待五分鐘。
5. 成功後自動選取新預覽動畫，再按「播放動畫」。長動畫另列為每段最多約 30 秒的片段，不會自動串接。

目前支援單一動畫人形骨架，來源命名支援 Mixamo 與本次 Chocolate_rig；不支援多角色 FBX、未烘焙約束、任意命名骨架、非人形。FBX 大小上限 512 MB，來源長度上限一小時。需 Blender 安裝在 Program Files/Blender Foundation，本機已有 Blender 5.2。沒有 Blender、缺少可靠 bind pose、骨架名稱歧義或骨架縮放不支援時，明確拒絕，不以待機旋轉代替 bind pose。

新版讀取 Unity Mesh.bindposes 的逆骨架矩陣，從模型空間重建目標骨架，做左右手座標系轉換、以世界方向差重定向，再按目標父骨架重建局部旋轉。保留骨架的均勻縮放，骨盆位移依身體比例轉移。不含臉部 BlendShape、頭髮、衣物、道具或接觸 IK。模型站位錨點仍固定，骨盆位移屬視覺動畫，未處理移動碰撞與導航。部分不參與蒙皮的輔助父骨架以當次參考姿勢固定。

內部動畫 schema v2 使用 absolute_local 旋轉与可選局部 position，只操作 partner；角色 ID 綁定，不能將佩利卡轉換結果套到另一角色。既有 v1 JSON 仍可使用。v2 不再套用舊握手程序化手指校準；全部骨架的通用位移／旋轉／縮放設定仍可疊加。

轉換結果與報告：%LOCALAPPDATA%/BetterEndfield/Interaction/FbxImports/<job>/
骨架參考：%LOCALAPPDATA%/BetterEndfield/Interaction/SkeletonReferences/
正式動畫列表：%LOCALAPPDATA%/BetterEndfield/Interaction/Animations/

重複匯入相同 FBX 到相同角色會更新相同動畫 ID；正在播放的動畫持有原快照。更新角色模型或骨架後應重新匯入。匯入前會驗證全部輸出片段及 128 個動畫列表上限；磁碟保存若中途失敗，會回報已匯入數量，可重試。

測試狀態：已通過離線播放／還原、矩陣重定向、骨盆位移、座標系與錯誤拒絕測試。用本次實際 FBX 和合成測試骨架完成端到端轉換；合成動畫不供遊戲使用。尚未取得實際佩利卡的 bind pose，因此沒有聲稱已輸出或目視驗證正確的佩利卡動畫。此版在遊戲內匯入時會自動產生新的目標角色動畫；bind pose 取得和姿勢效果仍需遊戲內驗證。

---

# 0.17.3 唯讀骨架姿勢參考

停止播放、更新全部骨架後，匯出兩角色目前局部／世界位置與旋轉、父子關係至本機 SkeletonReferences 目錄。這是 current Gameplay pose，不是真正 bind pose；用於研究重定向座標軸。匯出不修改骨架。播放中拒絕輸出已覆寫的參考。網頁顯示實際檔案路徑。此版不宣稱已修好 FBX 重定向，需取得參考後繼續處理。

# 0.17.2 網頁校準播放修正

校準播放不再要求遊戲視窗在前景。BEM 網頁按播放後由下一次 Gameplay 回呼啟動；F8 原生面板仍先收起。網頁播放按鈕附近顯示執行狀態，日誌記錄啟動拒絕原因。需實際遊戲驗證；遊戲若背景停止更新，仍需回遊戲恢復更新。

# 0.17.1 校準播放修正

遊戲內按「播放動畫」會自動收起 F8 面板、啟用校準模式，等滑鼠放開再啟動，避免啟動點擊立即取消。F8 可重新開啟面板調整參數。網頁播放仍需回遊戲。啟動失敗會回報狀態；實際遊戲行為需驗證。

# 0.17.0：完整骨架節點的九軸校準

## 使用

1. 匯入新版 ZIP 並重啟遊戲，控制女性管理員，連接入口、更新隊伍並套用互動角色。
2. 展開「骨架設定」，按「更新全部骨架」，回 Gameplay 等待掃描。再開啟面板查看兩人的實際節點。
3. 選擇動畫並播放。在網頁或 F8 面板展開角色 → 部位 → 節點，調整 XYZ 位移、XYZ 旋轉、XYZ 縮放。網頁可搜尋名稱，參數在展開節點後才產生；縮放 API 不可用時停用該控制。
4. 停止播放會移除新增修正並恢復遊戲動畫；還原預設會清除該角色／全部校準。
5. 準備匯出 → 匯出 JSON 或套用小鍵盤槽位。新增骨架參數納入完整設定，舊檔沒有這些欄位時採用零修正。

## 參數語意與範圍

- 掃描已驗證 Animator 的模型根節點，以及 Bip001 骨架樹下的實際 Transform，包括附屬節點。骨骼名稱与階層取自 runtime；不硬編碼頭、腿、腰、臉部的候選名稱。
- 「整個人物」是模型根節點的局部修正，主要改變顯示模型；不改寫 Gameplay Entity 的物理／導航座標。
- 位移 XYZ：相對父節點的局部軸，-100～100 cm，預設 0。
- 旋轉 XYZ：疊加在當前動畫上的局部旋轉增量，-180～180 度，預設 0。
- 縮放 XYZ：乘上當前局部縮放，0.1～3 倍，預設 1。縮放使用上游已存在的 Transform.get_localScale／set_localScale 契約；連接時驗證可用性。
- 修正作用於正在播放的預覽，沒有播放時僅編輯設定。原有握手接觸校準仍放在相容區，可與完整骨架修正疊加。
- 自訂動畫依檔案長度播放一次。內建預覽在校準模式或遊戲面板編輯時延長至約 120 秒。
- 沒有自動全身 IK、穿模／接觸修正或 BlendShape 編輯。位移、縮放可能改變肢體長度與既有握手對齊，需要實際調整。

## 保存、驗證與限制

bone_offsets 是稀疏物件；key 使用角色索引 0／1 加上相對階層名稱及同名序號，value 為 [位移X,Y,Z,旋轉X,Y,Z,縮放X,Y,Z]。只保存非預設值，沒有記錄記憶體位址。JSON 完整功能需 0.17.0 或之後版本，舊模組不會套用新增欄位。

每個角色掃描上限 1,200 個 Transform、深度 48；校準設定最多 1,200 個非預設節點。找不到已配置節點時拒絕開始，避免套用到其他骨架。換互動對象時清除對方骨架修正並要求重新掃描。

網頁通訊含封裝上限約 220 KB；較大的單份校準檔可從遊戲面板讀取（最多 4 MB）。網頁提示超出上限時改用遊戲面板操作；原生設定副本讀取上限 32 MB。網頁 JSON 匯出仍直接寫入 Interaction/Exports，不使用 WebView2 下載介面。

編譯成功，四組 C++ 測試與網頁流程測試通過，涵蓋雙角色根節點、九軸設定 JSON／槽位往返、180 幀不累積、停止恢復、缺失骨骼／API、過期清單拒絕、按需建立控制與匯出前完成待處理更新。本次未使用 Computer Use，未自動匯入 BEM；真實遊戲骨架數量、比例變更與視覺穩定性仍需實機驗證。

以下保留舊版紀錄，請以前述說明為準。
# 0.16.2：角色、校準與骨架區域排版

網頁依「互動角色 → 校準模式 → 骨架設定 → 小鍵盤預設」排列。互動角色操作分行，套用後顯示目前角色；校準按鈕下方固定顯示最近一次成功匯出的完整路徑，儲存中與失敗也在此顯示。四個校準按鈕各有說明。骨架設定為獨立大標題，下方是粗體摺疊入口。遊戲面板同步調整校準／骨架順序，加入匯出路徑與按鈕說明。

Windows 編譯、四組 C++ 測試與網頁流程測試通過。未使用 Computer Use，實際視覺布局仍需使用者確認。
# 0.16.1：避開 WebView2 下載介面

網頁「匯出 JSON」改用原生模組保存檔案，位置為 %LOCALAPPDATA%/BetterEndfield/Interaction/Exports；成功回覆會顯示完整路徑並提供 JSON 內容。移除 Blob 下載與下載面板，避免再次觸發使用者回報的「開啟下載資料夾後網頁卡住」。遊戲面板原有另存新檔保持可用。

若網頁已一直卡在開啟畫面：先完全退出 BEM（含系統匣），執行附帶 Repair-BEM-WebView.ps1，再開啟 BEM 匯入新版。腳本僅將 third-party/webview-profile 改名備份，保留模組、預設與動畫。仍需實機確認是否恢復；尚未確認 WebView2 卡住的根本原因。
# 0.16.0：兩頁介面與校準設定工作流程

## 使用順序

1. 匯入新版 ZIP，重啟遊戲。F8 開啟／關閉面板，Esc 返回遊戲。
2. 「動畫匯入」頁導入自訂動畫 JSON；「瀏覽動畫」列表可拖曳排序或刪除。排序保存並同步選擇動畫清單，刪除前詢問確認。
3. 「模組設定」頁第一列選擇互動角色；主控固定女性管理員。首次需連接入口並等待 Gameplay 更新隊伍。
4. 在「校準模式」選擇動畫，按「播放動畫」，關閉 F8 面板後才開始播放；可再次開啟面板調整。自訂動畫依檔案長度播放一次，沒有自動循環。
5. 「骨架設定」預設摺疊，分主控與互動角色，可各自還原預設；底部可全部還原。人物位置、頭頸、腰腿仍為明確標示的未實作區域。
6. 校準完成後按「準備匯出」。右側「匯出 JSON」輸出這份快照；或將「已準備的校準設定」匯入小鍵盤槽位。再次修改角色、動畫或骨架參數時需重新準備。
7. 各槽的「讀取 JSON」接受單份校準設定檔，直接填入該槽；停止播放不會清除校準數值。小鍵盤同一鍵開始／停止，不同鍵先還原再切換。

## 保存與相容性

- 第一次升級到這版，小鍵盤 1～9 全域開關預設啟用；空白槽位保持關閉。保存後可自行停用，後續載入保留設定。Num Lock 需開啟。
- 舊版九组預設、已導入的動畫及校準資料仍可載入。網頁的「全部預設備份」摺疊區保留舊匯入／匯出功能，與單份校準 JSON 分開。
- 動畫格式維持 endfield-interaction-animation v1，只接受自訂 JSON。FBX／BVH／VMD 不能直接導入。
- 單份校準格式為 endfield-interaction-calibration v1：setting 包含 controlled、target、animation、grip_values、name、enabled；主控必須為 chr_0003_endminf。匯出引用動畫 ID，不包含動畫檔；分享時需另附動畫 JSON。
- 準備快照只在目前模組執行期間保留；需要長期保存請匯出 JSON 或填入槽位。遊戲面板匯出可選保存位置；網頁嘗試下載並同時提供 JSON 文字備份。
- 動畫排序保存於 %LOCALAPPDATA%/BetterEndfield/Interaction/animation-order.json。刪除動畫不刪除引用它的槽位，也不立刻中斷正在播放的副本；新播放會拒絕缺失動畫。

## 自訂動畫校準

手掌位置為依角色朝向換算的額外位置修正（cm），直接修正手骨，不提供完整手臂 IK；大偏移可能拉伸手腕。手腕 XYZ 為額外局部旋轉。手指依已驗證的骨架幾何取得彎曲軸，預設數值代表零額外修正；與內建握手的絕對握合角語意不同。骨骼或幾何缺失時保留原動畫並記錄日誌。停止播放後移除本模組的位置與旋轉覆寫。

## 驗證範圍

Windows 模組編譯成功，四組 C++ 離線測試及網頁流程測試通過；涵蓋設定快照、失效檢查、JSON 角色／動畫／参数完整往返、拖曳排序、刪除保留引用、自訂動畫校準不累積和停止還原。沒有使用 Computer Use，未自動匯入 BEM；遊戲面板布局、拖曳手感與新校準的視覺效果仍需實機確認。

以下為舊版紀錄；操作請以前述 0.16.0 說明為準。
# 0.15.0：F8 切換操作、明確摺疊分類、導入動畫

- F8 按一次開啟面板，再按一次或 Esc 關閉；不需要按住 F8 或 Alt。
- 開啟時面板取得鍵盤焦點、釋放游標並停用遊戲主視窗的視窗輸入；關閉、切到其他程式或卸載時還原。此方式沒有新增 Raw Input hook，遊戲若仍接收背景裝置輸入，需實機回報確認。
- 編輯時不觸發本模組的小鍵盤快捷鍵，握手編輯時間延長至 120 秒。遊戲自身的待機動畫仍可執行。
- 摺疊列顯示「展開／收起」、包含的部位摘要與階層縮排。人物根節點、頭頸、腰、腿的未實作功能仍明確標示。
- 點「導入動畫 JSON」選檔；成功後在預設動作列切換至 clip:<id>，選互動角色並儲存，再使用開始／停止或小鍵盤。
- 套件 examples/arm_rotation_test.interaction-animation.json 是雙角色前臂旋轉測試，並非完整握手動畫。
- 原生面板接受最多 1 MB，網頁接受最多 60 KB；目前只支援下方自訂 JSON，不能直接讀 FBX、BVH、VMD。
- 動畫保存於 %LOCALAPPDATA%/BetterEndfield/Interaction/Animations。預設匯出只保存動畫 ID；分享時需另外提供動畫 JSON，接收者先導入動畫再導入預設。
- 自訂動畫沒有自動重定向、IK、位移或循環；手部校準參數只影響既有握手模式。缺少或重複骨骼時拒絕播放。
- 編譯、四組 C++ 離線測試及網頁操作測試通過。沒有使用 Computer Use；視覺布局、F8 焦點與遊戲輸入隔離需實機驗證。

## 自訂動畫 JSON v1

必要欄位：format="endfield-interaction-animation"、version=1、id、name、duration、actors；distance 可選，預設 1.2 公尺。

id 使用英數、底線或連字號，最多 80 字元。duration 為 0.2～120 秒；distance 為 0.4～3 公尺。
actors 必須各包含一份 role="controlled"（女性管理員）與 role="partner"（所選角色）。各角色 tracks 為 1～64 條，不可重複 bone。

每條軌道指定實際骨骼名稱 bone（Bip001 開頭），及 keys：每個 key 包含 time 和 rotation=[x,y,z,w]。rotation 是相對開始時骨骼局部姿勢的四元數旋轉增量，不是歐拉角，也不是世界座標。應採用已確認的遊戲骨架及軸向。
每條軌道至少兩個 key，時間嚴格遞增，從 0 到 duration；全檔最多 20,000 個 key。兩角色軌道同步播放，先完成站位，再播放並淡入淡出；結束或取消後恢復遊戲姿勢。

以下保留舊版紀錄；舊版 Alt 與 F8 動畫啟用說明不適用於 0.15.0。
# 0.14.0：實驗遊戲畫面面板與骨架摺疊

## 面板操作

- 模組載入後，遊戲畫面右側出現收合的「互動面板」；點標題展開／收合，拖標題移動，滾輪捲動。
- 按住 Alt 使用遊戲游標（沿用 BEM MMD 面板的使用方式）。先以視窗／無邊框模式測試；獨佔全螢幕覆蓋尚未驗證。
- 面板是 Win32 非啟動覆蓋視窗，跟隨遊戲視窗，切到其他程式會隱藏；不是嵌入 Unity Canvas 或直接載入原網頁。
- 支援連接／更新隊伍、九組開始停止、選取預設編輯、角色／動作切換、啟用狀態、校準、快捷鍵、即時滑桿與保存。
- 九組預設清單預設摺疊。預設編輯行點擊循環切換槽位，角色／動作行點擊循環選擇；角色必須先掃描隊伍。
- 「保存目前校準到此預設」會啟用該槽並保存；「儲存全部設定」保存所有預設與當前校準。
- 滑桿更動是暫時的；保存目前校準到槽位後，下一次啟動才會使用新參數。只儲存全部設定會保存校準編輯值，不會自動覆寫每個槽的獨立參數。
- 網頁新增顯示／隱藏面板按鈕，仍保留 JSON 匯入／匯出。

## 骨架分類

遊戲面板和網頁各自依主控／互動角色分組，人物根節點、頭／頸、腰／脊椎、左右腿、右手臂／手部可摺疊。手部再分手掌位置、手腕局部旋轉、五根手指及三個指節。尚未實作的部位明確顯示提示，沒有無效滑桿；本版仍只控制既有手部參數。

## 狀態、保存與限制

- Windows UI 執行緒只取得值型別快照、更新設定及排隊指令；Unity 物件存取與姿勢更動仍在既有 Gameplay 回呼。
- 面板滑鼠位置與拖曳捕捉不會被本模組當成移動／攻擊取消握手。未新增攔截遊戲 Raw Input 的 hook，因此是否觸發遊戲自身攻擊、游標解鎖与焦點行为仍須遊戲內確認；若點擊會攻擊，先停止姿勢再回報。
- 面板保存於 `%LOCALAPPDATA%/BetterEndfield/Interaction/overlay-settings.json`，跨模組版本保留。網頁讀取原生預設同步面板設定；網頁儲存仍使用 BEM 配置並更新面板副本。
- 保存副本記錄 BEM 基底配置；離線修改／匯入 BEM 配置後，舊副本不會覆蓋新配置。面板設定被覆寫前，可在網頁匯出 JSON 備份。
- 顯示布局、全螢幕、Alt 游標、點擊遊戲輸入等尚未實機驗證。沒有使用 Computer Use 或自動匯入 BEM。

# 0.13.0：女性管理員固定主控、小鍵盤 1～9

- 主控固定 chr_0003_endminf（女性管理員），預設互動對象為佩利卡，仍可另選其他隊伍角色。
- 九組互動預設使用小鍵盤 1～9；需要 Num Lock。已移除 F1～F8 輪詢，不攔截原有遊戲功能，上排數字不會啟動。
- 移除「啟用握手」及舊 F8 啟用入口。每個預設的「開始／停止互動」按鈕可代替小鍵盤，即使全域快捷鍵關閉也可使用。開始指令在遊戲回到前景後執行。
- 保留「停止並還原」作為停止任何姿勢並取消排隊的入口；保留校準模式讓切回面板調參數時維持握手，最長 120 秒。日常互動不用開啟校準模式。
- 舊 schema 1 的八組設定會轉為 schema 2 九組；原佩利卡＋女管理員組交換兩人的校準參數。舊版其他配對保留互動角色參數，主控參數重設為預設。第九組預設關閉，全域快捷鍵轉換後先關閉，需要確認校準並重新儲存／啟用。
- JSON 匯出 version 2，匯入接受 version 1／2，仍須完整驗證。主控與互動角色不可相同（頭部測試除外）。
- 使用：連接 → 更新隊伍清單 → 回遊戲等待 → 選互動角色 → 設定動作並保存目前角色與校準至槽位 → 開始／停止，或啟用／儲存小鍵盤快捷鍵。
- 離線測試涵蓋九組、女性管理員辨識、舊設定轉換與資源還原。新主控的實際手掌方向與握合仍需遊戲內驗證。本次未使用 Computer Use，未匯入 BEM。

# 0.12.0：八組互動預設、F1～F8 與 JSON 匯入／匯出

## 使用

1. 匯入新版 ZIP，重啟遊戲載入模組，連接診斷入口。
2. 更新隊伍角色清單，回 Gameplay 等待掃描。選取互動對象，調整握手校準。
3. 在 F1～F8 的欄位選擇動作，再按「保存目前角色與校準至此槽」。此按鈕保存該槽至 BEM。
4. 勾選全域快捷鍵開關，按「儲存全部預設與快捷鍵」。遊戲視窗前景時按指定鍵啟動，同鍵停止，另一鍵先還原再切換。
5. 「套用此預設」會排入 Gameplay 更新，套用完整角色資源 ID、動作模式與 42 項手部校準。之後按其快捷鍵；全域快捷鍵關閉／F8 未綁定時，也可按原本 F8 啟動。
6. 「匯出全部設定」輸出 JSON 到文字框，複製保存成 .json。可貼上 JSON，或以檔案選擇器讀入後按「匯入並套用所選預設」。匯入成功會保存八組及快捷鍵開關，回 Gameplay 套用所選組，不自動開始互動。JSON 必須包含八組完整預設，所選組必須啟用。

## 範圍與限制

- 預設保存主控資源 ID、目標資源 ID、動作模式、42 項校準值和啟用狀態；以資源 ID 重新找當前實例，不保存地址或隊伍槽位。
- 主控仍只支援佩利卡。其他互動角色須通過既有骨架與 Animator 驗證，手部外觀需各自校準。
- 動作識別為 handshake / standing / mutual / lookat / head。不是自訂 AnimationClip 或 FBX 匯入；來源動作資產已隨模組打包。
- F1～F8 可能同時觸發遊戲功能；本模組不攔截原有按鍵。全域快捷鍵預設關閉。
- 若 F8 槽位已綁定且全域開啟，F8 使用該預設；否則保留旧版手動啟用的 F8 行為。按住按鍵或帶著按鍵返回前景不會重複啟動。
- 校準模式是臨時明確啟用的選項，不隨預設匯入或重啟自動開啟。一般模式保留失焦停止與既有逾時規則。
- 修改／儲存預設不會改變正在執行的姿勢；下一次啟動或按「套用此預設」才使用新內容。
- 未使用 Computer Use；未自動匯入 BEM。原生與模擬面板測試通過，遊戲內完整快捷鍵與匯入效果仍待使用者驗證。

# 0.11.0：按鈕回饋與互動角色選擇

- 所有操作按鈕顯示處理中、防止重複點擊，並依原生業務回覆顯示成功／失敗；排隊、F8 待啟動與真正姿勢事件分開呈現。
- 連接後按「更新隊伍角色」，回 Gameplay 等待更新，再選取角色並按「套用互動角色」。重新啟用握手，回遊戲按 F8。
- 清單使用實際模型名稱，尚未加入角色名稱翻譯。主控目前仍限定佩利卡；互動對象可選其他已實例化隊伍角色，但必須通過既有骨架、Animator 與雙臂驗證。
- 以隊伍槽位及掃描取得的模型名稱重新驗證目標；切換主控、目標失效或骨架不相容會拒絕／停止。姿勢中不得更換對象。
- 清單更新只在既有 Gameplay 回呼讀取 Unity；面板不直接存取角色物件。
- 本版角色選擇不持久化；校準參數仍為單一設定，其他角色需另行校準。
- 已有離線測試；未使用 Computer Use，未匯入 BEM，其他角色的外觀效果仍需遊戲內確認。

# Live Grip Calibration 0.10.0

The user confirmed stable, jitter-free contact in 0.9.0, but incomplete visual grip. This release adds adjustment tools; it does not claim a finished calibrated hand pose.

Workflow: import/restart once, Connect, enable Calibration Mode, Enable Handshake, then return to Gameplay and press F8. Calibration Mode preserves an owned handshake when switching to the panel for up to 120 seconds of gameplay callbacks (130-second wall-clock ceiling). F8, movement while the game is focused, actor/target invalidation and lease loss still stop/restore. Unchecking Calibration Mode restores ordinary focus-loss and 20-second contact behavior. Ordinary mode does not retain background poses.

Each actor has 21 live fields: palm X/Y/Z offset in centimeters in its own body-facing frame (+X right, +Y up, +Z forward), calibrated hand-local X/Y/Z rotation in degrees, and three joint angles for each of five fingers. Offsets are limited to +/-8cm, wrist angles to +/-60 degrees, finger angles to -20..100 degrees. Values are interpolated before Unity writes. Edits require the next Gameplay callback; no rebuild or restart is needed after this version is loaded. Large combined settings can exceed reach and cause existing restore/cancellation; reduce values and restart F8 if needed.

For wrist rotation, the IK wrist target is recomputed using the actually rotated hand-to-palm proxy offset, preserving the requested hand contact relationship. Per-actor position fields intentionally permit separating/overlapping the two palm proxies for manual skin alignment; zero offsets retain coincident proxies. Finger controls use the previously calibrated local bend axes. Real skin contact, thumb opposition and finger collision constraints are not automatically solved.

The UI provides Relax Fingers, Reset Defaults, Load Saved Profile and Save Perlica + Female Endministrator Profile. Reset/relax change live values without overwriting the saved profile. Saving uses Better Endfield's documented readConfig/saveConfig bridge, so the module's configuration survives restart/package updates. Native initialize/configuration callbacks read a bounded, validated 42-number grip_values string; absent/invalid data keeps defaults or the previous valid profile. Calibration Mode is not persisted and starts off after module initialization.

Four offline tests pass, including valid profile roundtrip, malformed/out-of-range rejection, smoothing, live offset/wrist changes without rebinding, preservation of requested palm relationships and explicit calibration focus/timeout cleanup. Prior source, IK, gripping/restoration and metadata tests remain. The actual WebView bridge, background Gameplay updates and final appearance require runtime verification.

---

# Palm Orientation and Grip 0.9.0

The user reported that 0.8.2 visually achieved hand contact. This update preserves its measured shoulder placement, two-bone IK, contact clock and restoration behavior.

For each hand, the wrist-to-middle-finger-base direction and index-to-little-finger-base span define a calibrated palm plane. After aligning the hand longitudinal direction, a signed roll around that direction turns the palm normal toward the character's left side. The two facing characters therefore have opposing palm normals. This geometry convention and visible palm roll require runtime verification.

Each complete right thumb/index/middle/ring/little finger chain is checked as FingerN -> FingerN1 -> FingerN2 -> FingerNNub. Curl axes come from the measured segment direction crossed with the calibrated palm normal, transformed into each bone's local frame. The module does not assume a universal Euler bend axis. The prototype uses modest thumb angles and increasing curls toward the little finger, without finger contact collision solving.

Finger curl starts after 0.5 seconds of reaching and blends in over 0.6 seconds. Fingers uncurl during the last 0.5 seconds before arm withdrawal. All 30 finger controls, when available, retain fresh Animator restoration bases under the two existing pose leases. Missing/degenerate geometry skips that actor's curl as a whole while preserving working hand contact. Incomplete finger geometry is reported in the log. Stop, failed setters and ownership loss use the existing pair cleanup.

Four offline tests pass. Added checks cover opposing palm roll, curl bending toward the palm, complete 30-joint runtime binding, progressive curling, unchanged shared palm contact, full finger restoration and rollback after a finger setter failure. Existing short-arm, alternating Animator twist, source parsing and older pose tests remain. Runtime direction, grip amount, clipping and actual finger-to-hand contact remain unverified. This is a procedural grip prototype, not a complete authored handshake animation.

Close/restart Endfield after importing Interaction-Diagnostics-0.9.0-win-x64.zip. Control Perlica with female Endministrator nearby. Connect -> Enable Handshake -> return to Gameplay -> F8. Observe palm orientation and whether fingers curl inward rather than backward. F8 again or movement cancels; approximately 21 seconds including setup/withdrawal automatically restores. Return to Gameplay for cleanup before disabling.

---
# Adaptive Shoulder Alignment 0.8.2

Actual 0.8.1 logs repeatedly reported contact_unreachable and IK target outside arm reach. A fixed 0.85m root distance did not account for opposing right-shoulder lateral offsets or actual arm lengths. No rendered success was established for 0.8.1.

This update measures both right-arm lengths and shoulder positions before writing poses. It predicts shoulder offsets after the facing turns, shifts the partner anchor laterally to align right shoulders and uses 70% of the summed arm lengths for forward shoulder spacing (bounded 0.32-0.80m). Placement remains visual model-root control.

The shared contact solver now uses shoulder centers shifted by the measured palm proxy offset, with actual upper-arm + forearm reach; it no longer treats extra hand length as arm reach about the wrong center. Contact follows the two live centers with smoothing instead of caching one target through all idle shoulder motion. Full contact is held for 20 seconds to support visual investigation, then blends out/restores; F8/input/focus/target/ownership cancellation remain. No claim of in-game stability is made until runtime verification.

Measured arm lengths, requested shoulder spacing, unreachable geometry and post-write palm gaps are logged. Offline regression adds short arms and opposite shoulder offsets, ensuring adaptation avoids the earlier fixed-spacing failure. This is still a palm-proxy IK test without curled fingers or finished authored handshake motion.

---
# Handshake Contact Correction 0.8.1

User testing of 0.8.0 showed separated hands and visible jitter. Previous offline tests did not reproduce Unity hierarchy propagation or changing Animator twist. This patch adds hierarchical transform simulation and explicit contact/control regressions.

Close the game, import Interaction-Diagnostics-0.8.1-win-x64.zip, confirm 0.8.1 and restart. Control Perlica with female Endministrator nearby on level ground. Connect -> Enable Handshake -> return to Gameplay -> F8. A second F8 or movement/focus/target loss stops and restores. About six seconds from activation to automatic restoration.

Changes:
- Handshake-only visual root separation is 0.85m; ordinary standing preview remains 1.2m.
- Each right UpperArm -> Forearm -> Hand -> Finger2 chain must be unique and is checked at runtime. Arm axes, root-relative reference rotations and segment lengths are measured before any write. Fixed references prevent each new Animator twist from changing the aiming roll.
- Both arms use analytic two-bone IK toward a shared contact point with stable downward/backward elbow poles. Hand rotations aim the calibrated hand-to-Finger2 direction toward the other actor. The midpoint of Hand/Finger2 is only a palm proxy, not a measured skin contact point. Fingers are not curled.
- Both target sets are computed before writes, and all six local rotation writes participate in existing ownership-aware restoration. Fresh Animator bases are retained for cleanup but do not feed twist into the active solver.
- CMU trials remain loaded, but direct noisy arm-direction retargeting is replaced by contact IK. Their paired forearm-height signal contributes at most 1.5cm of shared vertical motion at half speed (60 source frames/second), blended in/out over 0.5 seconds. This is an IK contact prototype inspired by the source timing/motion, not complete authored CMU animation playback.
- Unreachable arm geometry stops/restores with contact_unreachable. No bone length or position is stretched. During full contact the diagnostic log records Hand/Finger2 proxy gap in meters every 0.5 seconds after writes. A small logged gap with continued visible jitter would suggest a later pose writer/frame-order issue and require runtime timing investigation.

Four offline tests pass, including real source parsing, IK length/reach checks, real transform hierarchy propagation in the simulator, both palm proxies meeting within 0.1mm, alternating Animator arm twists yielding the same output, six-bone cleanup, partner write failure rollback and automatic completion. These checks do not establish actual game ABI, visually correct palm orientation, finger contact, absence of later pose overwrites, or stable rendering. Those remain the user's runtime test.

The models still use visual root placement; colliders, gameplay movement, AI follow and physics are not coordinated. Existing stop-before-disable/shutdown callback limitations apply. Older notes below describe earlier versions and are superseded for handshake behavior by this section.

---

# CMU Handshake Preview 0.8.0

## Test workflow

Close Endfield before importing Interaction-Diagnostics-0.8.0-win-x64.zip as an update. Confirm 0.8.0 and enable it, then restart Gameplay controlling Perlica with female Endministrator instantiated nearby. Stand on open level ground 0.4-3m apart. Open the module page: Connect -> Enable Handshake -> return to Gameplay -> press/release F8.

The existing 1.2m visual standing anchors blend in over 0.6 seconds. The module then samples paired CMU trials 18_01 and 19_01 on one clock (303 frames; default 120 fps), aiming each character's right upper arm and forearm toward the source motion's body-relative directions. Blend-in is 0.25 seconds; blend-out is 0.35 seconds. It restores automatically after approximately 3.5 seconds. F8 again, WASD/jump/mouse input, focus loss, character/target change or lease loss stops/restores. Stop and return to Gameplay for cleanup before disabling the module.

This is an experimental RIGHT-ARM motion retarget preview, not full-body animation/PlayableGraph playback. Root translation and heading from the mocap are deliberately omitted in favor of the already tested model anchors. Legs, torso, wrist orientation, fingers, hand-contact IK and authoritative gameplay positions are not controlled. Exact contact, source/target axis convention, hand twist, playback speed and rendered stability require the user's game test. Do not interpret compilation/offline tests as in-game acceptance.

The source ASF/AMC files and CMU attribution/usage notes are bundled next to the DLL under motions/. Load errors disable this preview without preventing older modes. Actual runtime binding requires unique Bip001_R_UpperArm -> Bip001_R_Forearm -> Bip001_R_Hand chains on both body Animator roots, verified in prior scan logs and rechecked each session. Both pose leases are acquired before any mutation. Arm base poses follow fresh Animator updates, avoiding accumulated offsets; cleanup restores still-owned writes before releasing the two leases. Existing shutdown-without-Gameplay-callback limitations apply.

Validation: four offline tests pass. Source tests load both real 303-frame clips and check finite/changing trajectories and opposite-vector aiming. Runtime simulation exercises missing assets/mapping, both leases, both arm outputs, four-bone restoration, partner setter failure rollback and automatic completion in addition to prior mode regressions. Simulation does not model Unity's actual transform hierarchy or confirm native ABI/render behavior.

Format references: https://mocap.cs.cmu.edu/info.php and https://graphics.cs.cmu.edu/nsp/course/cs229/info/Acclaim_Skeleton_Format.html . The parser supports the bundled XYZ-axis, rotational-DOF, full-specified degree files; this is not a general ASF importer.

---
# Interaction Diagnostics / Follow Interface Research 0.7.0

## Follow-control research pass

The user confirmed 0.6.1 restored normal preview operation. Source inspection has not established a reversible squad-follow pause/resume mechanism. This version adds a read-only research pass, not an unverified freeze/teleport implementation. Prior preview/LookAt behavior remains available.

With the game closed import Interaction-Diagnostics-0.7.0-win-x64.zip, confirm 0.7.0 and restart. In Gameplay control Perlica with female Endministrator instantiated in the squad. Open the module page, Connect -> Research Squad Follow Interfaces, return to Gameplay briefly for the callback, then check follow_research_complete. Full output is in Interaction.Diagnostics.log beside the native DLL. Requesting research stops/restores an active preview first.

The pass uses exported IL2CPP metadata APIs (their names were verified in this client's GameAssembly.dll) to enumerate the actual partner Entity, MovementComponent, CharacterController and SquadManager methods and field signatures. Existing known read-only Entity movement/controller getters are invoked using Host descriptors. Discovered methods are never invoked; field values, raw offsets, native addresses, login tokens and account data are not dumped. Missing exports/objects are reported. Enumeration has a 1500-member overall budget, bounded parameters/parent depth and per-class method/field counts; limit messages indicate incomplete output.

The implementation uses the same dynamic-export approach as upstream Host; type-name allocations are freed through the exported IL2CPP allocator. Existing hook, game-thread, GC pin and lifecycle handling are reused. Three offline tests pass (math, simulated runtime and metadata enumeration/bounds/name cleanup). Actual metadata retrieval and candidate follow-control semantics require the next runtime log. No AI pause/resume capability is claimed from method names alone.

## 0.6.1 regression fix — supersedes 0.6.0 gating below

The user's real 0.6.0 log repeatedly reported moving=true for both actors and refused every standing attempt. The getter's meaning as actual displacement was not verified; treating it as a stationary predicate was incorrect. 0.6.1 removes movement/airborne/raw-mode gating and makes these getters optional diagnostics only. Missing diagnostic components no longer disable placement. Cancellation returns to the proven 0.5.0 keyboard/mouse, focus, lifecycle, ownership and timeout checks. This release does not claim automatic cancellation from an NPC's actual movement or gamepad input.

Close game, update with Interaction-Diagnostics-0.6.1-win-x64.zip, confirm 0.6.1 and restart. Use the same Connect -> Enable Standing Preview -> F8 workflow. The observed true/true flags now allow placement, verified by regression simulation; actual fixed-client behavior still needs confirmation. Restoration remains tested. Still a visual model preview with no authoritative gameplay positioning or collision integration.

## Gameplay-state update

Import Interaction-Diagnostics-0.6.0-win-x64.zip with the game closed, confirm 0.6.0 and restart. Connect, then use Check Both Movement States if needed; return to Gameplay for its queued callback. The UI event reports controlled/partner readiness, moving/airborne booleans and raw move_mode. ready must be true for both and moving/airborne false before standing preview starts. This report reads state only. If the reply stays queued while out of game, return to the game, wait a frame and reopen the page.

0.6.0 reads source-backed Entity.IsValid/get_movementComponent and MovementComponent.get_isMovingOnGround/get_isInAir/get_moveMode descriptors, referenced by upstream Actions. Both actors must have readable nonmoving/nonairborne state before placement. Every placement callback rechecks them; detected gameplay movement/airborne or unreadable state stops the preview and restores the roots/heads. This catches actual actor motion beyond the existing keyboard/mouse polling; gamepad behavior still needs real-client verification. Raw mode values are diagnostic only; no guessed enum-number gating is used.

The user confirmed 0.5.0 visual placement works and cancels on movement. 0.6.0 compiles and passes regression plus simulated-runtime checks for moving partner refusal, gameplay-state movement cancellation without key polling, partner airborne cancellation and missing-component refusal. Real state resolution and stationary flags remain pending in-game. No authoritative gameplay teleport/collider integration was found verified in the inspected sources, so this release remains a model preview. It does not stop AI, freeze locomotion or change authentication/security/game files.

## Standing preview update

Close the game and import Interaction-Diagnostics-0.5.0-win-x64.zip as an update, confirm version 0.5.0 and enable. Restart Gameplay controlling Perlica; bring female Endministrator to level open ground 0.4-3m away, and remain idle with keyboard/mouse. Open the module page, Connect -> Enable Standing Preview, return to game and press/release F8. The controlled model stays at its starting position; both model roots turn to face each other, and the partner model eases to 1.2m separation along their initial horizontal separation direction over 0.6 seconds. Mutual LookAt then runs on the placed models. F8 again, ten seconds, focus/character/target loss or detected WASD/jump/mouse-button input stops/restores.

This is VISUAL MODEL-ROOT PLACEMENT, not a verified gameplay movement/teleport API. Colliders, gameplay entity positions, AI/navigation, root motion and camera following are not coordinated. Do not interpret the models' temporary positions as actual authoritative character locations. Gamepad input and physical interaction with terrain are unverified; use stationary keyboard/mouse tests. Floor-height difference >0.25m, pair distance outside 0.4-3m or invalid transforms are refused. No raycast/collision clearance is claimed. Avoid slopes, edges, objects and combat.

Both roots share the two independently acquired pose leases from mutual mode. Placement reads current local position/rotation before writing world anchors and records its own resulting local writes. When game updates replace a prior module write, the new game pose becomes the restore base. Stop restores only local components still matching our own writes and still owned by us, avoiding obsolete world-space teleports after parent motion. Roots restore before head cleanup; all ownership/handles are then released. Shutdown without a Gameplay callback can still leave restoration unverified and must be handled by stopping first as below.

0.4.0 reciprocal LookAt was confirmed working by the user. 0.5.0 builds and passes offline math and simulated-runtime checks for anchors, facing, interpolation endpoints, bounded distances/heights, two-root restore and partner placement failure rollback. Placement stability, render/physics separation and normal gameplay resumption are still pending real-client tests. Existing head and LookAt modes remain selectable.

## Mutual LookAt update

Close the game and import Interaction-Diagnostics-0.4.0-win-x64.zip as an update, confirm 0.4.0 and enable it. Restart Gameplay controlling Perlica, with female Endministrator instantiated in the squad. Place the two roughly facing each other within 0.2-20m. Open the module page, select Connect -> Enable Mutual LookAt, return to game and press/release F8. Both heads steer toward each other's head; F8 again stops/restores both. Thirty-second timeout and focus/character/target cleanup remain enabled. Single-direction LookAt and the original head test remain separately selectable modes.

Both models require unique body-root Animators and observed Head/Neck chains. Two independent pose leases are acquired before any write. If the second acquisition fails, the first is released with no pose changes. Each frame computes both smoothed outputs before either write to avoid order-dependent target positions. If the second setter fails, the first successful write is restored and both leases/handles are released. Each head preserves its own fresh animated base, and restoration does not overwrite an outsider's pose after ownership loss.

This version only modifies two head bones, not body facing, positioning, eyes, neck/spine or animation clips. The turn limits still apply; characters with bodies facing away cannot achieve unrestricted mutual gaze. New reciprocal control and manager-bone orientation remain unverified in game. The user confirmed single-direction 0.3.0 LookAt works. Offline math/simulated-runtime checks pass, including dual ownership, independent body frames, 600-frame convergence, two-sided restoration, partner conflict rollback, setter failure, removal and ownership loss.

The shutdown-without-callback limitation below applies independently to both heads. Stop/restore in Gameplay before disabling a loaded module.

## LookAt update

Close the game and import Interaction-Diagnostics-0.3.0-win-x64.zip as an update of the same module ID. Verify 0.3.0, enable and restart. In Gameplay control Perlica, with female Endministrator instantiated in the squad. Open the module page, select Connect -> Enable LookAt, return to the game, then press/release F8. A second F8 restores; focus loss/character change/target removal also stops, and LookAt times out after 30 seconds. The old 20-degree head test remains available as a separate mode; stop the current pose before changing modes.

The target identity is deliberately limited to the observed chr_0003_endminf_postmodel( prefix; male Endministrator and Laevatain remain unverified. It searches for the target's unique Head under Neck, rechecks squad membership/model and reads world head positions each frame. Invalid/coincident/near-vertical directions and targets outside 0.2-20m stop without further pose changes. Desired yaw/pitch are computed in the controlled model's facing frame, constrained to +/-55 and +/-20 degrees, exponentially smoothed and converted into the head parent's frame before offsetting the Animator's current head rotation.

This is bounded head steering toward the other character, not eye IK or an exact gaze solver. Bone orientation, root facing and target convergence need visual verification in this game. Start with the target at front/side-front. No neck/spine/body/root-motion or facial modifications are included.

0.2.0 F8 rotation/restoration and walking stability were confirmed by the user. 0.3.0 builds and passes the extended offline tests, including body-frame conversion, smoothing, clamps, moving targets, target removal and useful business-error transport. LookAt itself has not been verified in game.

## Original head-test workflow and restoration

Windows x64 package; native code builds independently of the .NET UI. Diagnostic scanning is read-only. This release adds an explicitly armed F8 head-rotation test.

Close the game, import Interaction-Diagnostics-0.2.0-win-x64.zip on the Third-party Modules page as an update of the same module ID, verify version 0.2.0 and enable it. Restart Gameplay and control Perlica. Open the module page, Connect, then Enable F8 Test; expect armed_press_F8_in_game. Return to the game, press/release F8 once to apply a local head Y offset of 20 degrees, again to stop. Begin idle, then compare walking. Visual direction and stability remain unverified.

The test automatically stops after ten seconds, on focus loss, character/model change or pose ownership loss. These checks require a Gameplay TailLateTick; a paused process cannot execute cleanup. Alt-Tab out will stop an active pose test on the next callback.

Before disabling a running module, request Stop and Restore, return to Gameplay for a tick, then check pose_status off. During shutdown the module briefly waits for a Gameplay callback; if none arrives it releases ownership/GC handles and reports restoration unverified rather than calling Unity from the Host worker. Normal Animator resumption is expected to restore its own pose but remains unverified in-game.

Only the observed Perlica model prefix chr_0004_pelica_postmodel( is eligible. One Animator must share the model-root Transform, excluding weapon Animators; one Bip001_Head directly under Bip001_Neck must exist in the bounded hierarchy search. PoseLease v1 is required. Busy/ambiguous/unavailable targets are rejected. Keep MMD/Actions inactive during this test.

Each frame applies the offset to the current animation pose. If the head still equals our prior write, the previous unmodified base is reused, avoiding accumulated rotation when animation is culled. Stopping restores that base only when the head still equals our write and we retain ownership. Fresh animation poses are not overwritten with an old activation snapshot.

The Host may reject connection with result 5 (Conflict) because its built-in Camera module already owns CameraManager.TailLateTick. Turning off individual camera effects may not unload that module. Stop and collect the module status/log; do not alter hooks or security settings to force connection. A compatible scheduling entry is required before this package can scan in that configuration.

The scan acknowledgement means queued, not completed. A scan runs on a subsequent Gameplay TailLateTick. Full results append to Interaction.Diagnostics.log beside the imported DLL. Look for `Scan complete` or the explicit missing-object/contract message. No output can be treated as character identification until correlated with which character you are controlling.

0.1.0 connected and captured Perlica's skeleton successfully in the user's Gameplay session. 0.2.0 compiles and passes quaternion and simulated-runtime tests: 600-frame non-accumulation, animation-aware restoration, invalid inputs, wrong character, weapon Animator exclusion, ambiguous bones, pose conflict, setter failure and resource cleanup. These do not verify game ABI, scene transitions or visible F8 behavior. IK, animation playback and facial control are absent.



# 0.30.1 移除雙腳固定

校準選單移除雙腳固定與腿部 IK，保留不固定、左／右腳、左／右膝。舊槽位與校準 JSON 的 `both_feet` 讀入時改成 `none`，保留其餘參數；保存與匯出不再產生雙腳模式。

# 0.30.0 校準支撐模式

Num0 面板與網頁校準區新增「支撐模式」選單：不固定、左腳固定、右腳固定、雙腳固定、左膝固定、右膝固定。目前作用於互動角色的匯入動畫，主控與內建握手等動作不套用此層。

使用方式：角色正常站立時選擇動畫與支撐模式 → 播放／暫停校準 → 準備匯出到互動預設 → 套用槽位並保存。校準 JSON 與插槽保存 `support_mode`，快捷鍵重播會套用各槽位自己的模式；舊設定缺少此欄位時使用不固定。動畫片段保存／匯出仍保存原始動畫，支撐模式屬於校準設定，沒有烘焙進 FBX／動畫 JSON。

腳部模式記錄播放前腳踝接觸高度，在動畫與骨架校準後補償互動角色 root；雙腳模式額外修正大腿、小腿與腳部朝向，保持兩腳接觸。膝蓋模式以第一個評估姿勢的膝蓋位置為支點，適合已校準好的跪姿，不會自動把站姿膝蓋壓到地上。播放中更換模式會在 Gameplay 更新重新建立支點；需要一致起點時，選好模式後停止再重播。

互動角色 root 旋轉繞支點作用，XYZ 位移仍可移動整組支點；主控旋轉仍帶動整個雙人場景。時間軸定位保留支點，逐幀先移除自己的 IK 層再重新採樣，不累加前一幀修正。停止與寫入失敗沿用姿勢所有權及還原流程。缺少腳／腿階層或雙腳目標超出腿長時會提示並拒絕／停止，不能拉長骨架冒充固定。

此版不做地形射線偵測、自動腳底厚度估計或動畫接觸區間辨識；先在平地正常站立時啟動，用 root Y 校準鞋底高度。跳躍／抬腳動畫選不固定。網頁測試與 8 組 CTest 通過，新增涵蓋所有模式保存／讀取、舊設定相容、固定支點、120 次非累積更新、支點旋轉、時間軸定位、切換解除、缺少骨架及部分寫入失敗還原。尚未在遊戲內驗證外觀。

# 0.29.5 匯入動畫直接定位

匯入動畫播放時，第一個 Gameplay 更新直接套用主控與配角的校準站位、朝向及動畫姿勢。移除原本 0.6 秒站位滑行、等待站位完成才推進時間的延遲，以及起始姿勢淡入。動畫檔本身的動作內容保留，不需重新匯入；停止仍使用原有還原機制。

新增模擬回歸確認第一幀直接到位、套用動畫旋轉與位置，且時間立即推進。編譯與 8 組 CTest 通過；尚未在遊戲內驗證外觀。EFMI 即時網格項目仍擱置。

# 0.18.1 FBX 身體骨架檢查修正

FBX 身體動畫轉換只檢查 Bip001 身體骨架及其父節點，排除未使用的眼睛、睫毛與其他附件骨架。修正佩利卡睫毛非等比例縮放造成整份 FBX 匯入被拒絕的問題；身體骨架本身的縮放限制仍保留。已用實際佩利卡骨架參考完成原始 FBX 轉換並通過動畫格式驗證，尚未在遊戲中驗證動作外觀。

# 0.19.0 FBX 匯入時選擇管理員預設動作

在網頁「動畫匯入」或 F8 動畫匯入頁先選管理員預設動作，再導入 FBX：

- 不添加動作：保留原本單人 FBX 行為。
- 保持站姿：擷取管理員開始播放時的站姿旋轉並保持，配角繼續播放 FBX。
- 保持站姿＋輕摟腰部：兩人並肩、朝向一致，約 0.43 公尺間距；管理員右手掌以手臂 IK 追蹤配角腰部左側。

這個選擇保存為動畫的 manager_action，並用不同動畫 ID 保存各個版本，避免覆蓋同一 FBX 的其他管理員動作版本。動畫列表名稱顯示管理員動作，校準及小鍵盤預設引用此動畫時會一起播放。既有動畫維持不添加動作；要加入新預設動作請重新匯入 FBX。

開始前請讓管理員正常站立，停止目前動畫，再選互動角色及匯入選項。站姿保留原有位置資料、只保持骨架旋轉；右手輕摟以程序式 IK 補上，不是新增 Blender 雙人動作。手指保留開始時的姿勢。大幅跳躍、翻身或位移可能使腰部超出手臂範圍，這時限制手臂伸展而不拉長骨架，不保證繼續接觸。停止、移動取消及寫入失敗使用原有骨架所有權與還原機制。

已完成 C++ 編譯、四組 CTest、網頁選項傳遞測試；新增模擬測試涵蓋站姿保持、配角動畫共存、腰部移動追蹤、近距離站位、缺少骨骼拒絕及還原。尚未驗證遊戲內手掌方向與衣服表面接觸，沒有使用 Computer Use。

# 0.19.1 FBX 雙人佈置以管理員為基準

修正 FBX root XYZ 校準隨管理員位置／朝向、配角初始站位而改變的問題。FBX 播放開始時固定管理員位置與朝向為共同參考：一般動畫的配角站在管理員前方、面向管理員；輕摟預設維持並肩、朝向一致。配角起始位置僅作距離及平地檢查，不再決定 FBX 佈置的參考朝向。

FBX 的 `0|@root` 與 `1|@root` 位移／旋轉在站位階段套用，先於動畫與管理員腰部 IK。主控 root 位移移動整個佈置，旋轉帶動配角相對位置；配角 root XYZ 是沿管理員左右、上下、前後的額外偏移（cm）。縮放及其他骨骼維持原有局部設定。每幀從固定基準推算，不疊加上一幀的結果。

不用重新導入 FBX。舊 root 設定的座標含義改變，請視需要重新校準、準備匯出並更新槽位。移動仍會取消互動；走到新位置後重新播放，會用新的管理員位置與朝向重建相同佈置。大幅 FBX 骨盆位移仍屬動畫內容，root 校準不會把它消除。

新增回歸測試：平移與 90 度轉向後重播、配角初始站在不同方向、即時主控 root 調整帶動配角、root 只套用一次及停止還原。C++ 編譯、四组 CTest 與網頁測試通過；尚未遊戲內驗證，沒有使用 Computer Use。

# 0.19.2 固定動畫時間校準與管理員手腕限制

校準模式增加「暫停動畫校準」。播放 FBX 後勾選，固定目前 FBX 時間與採樣姿勢，root 佈置、骨架偏移及管理員腰部 IK 仍繼續即時更新；取消勾選接續播放。F8 面板提供相同的暫停／繼續按鈕。新播放不沿用暫停狀態；暫停不是保存到動畫或槽位的設定。

避免以不同動畫時間點比較 Y 軸校準。FBX 的骨盆位移仍是動畫內容，不會被 root 偏移自動消除。先暫停在同一姿勢，再比較 root Y=83 與 89，預期只有六公分差異。沒有證實遊戲內跳動只由動畫時間造成；此功能能隔離這項變因。使用者既有校準參數保留，不自動重設。

管理員輕摟的手腕 IK 增加相對開始姿勢的 65 度旋轉限制，避免為追蹤手掌方向而產生極端彎折。這不重寫配角 FBX 的手部或手指軌道，也不保證衣服接觸外觀。尚未遊戲內驗證。

編譯、四組 CTest 及網頁测试通過。新增測試涵蓋：固定 FBX 時間時 Y 83→89 恰差 6 cm、持續更新不累加、暫停時 IK 仍追蹤、恢復動畫時間及管理員手腕旋轉上限。校準播放仍有 130 秒時間上限；移動取消及停止還原維持原有機制。沒有使用 Computer Use。

# 0.19.3 滑桿拖曳保護與腰部 IK 方向修正

F8 骨架滑桿按下時固定動作、骨架 key、參數欄位、起始值與滑軌範圍，拖曳改用相對起點的位移。畫面定時重建、列位置變動或尺寸變動不再重新決定拖曳目標。點下滑轨不直接跳至絕對值，移動滑鼠才相對調整，以便精細校準。網頁原有數字輸入及滑桿仍可使用。

兩個入口的 root 參數修改新增輸入紀錄及完整 Gameplay callback 後的位置讀回。日誌 `Root input` 記錄 key、欄位、數值與修訂；`Root applied` 記錄預期／實際／更新前的 root 世界位置、動畫時間及可取得的配角骨盆與腳部位置。網頁骨架狀態顯示 root Y 與套用誤差。這些記錄用於判別輸入、root 與骨盆動畫層，沒有在遊戲中確認使用者的跳位已消失。

管理員輕摟改以配角當下腰與脊椎方向構造接觸位置／手掌方向，不再固定使用模型 root 軸。上臂及前臂以骨骼方向與彎曲平面雙軸對齊，避免單軸最短旋轉帶來的 roll。手肘平面保持連續；手臂旋轉增加每秒 240 度變化上限，手腕保留相對開始姿勢 65 度限制。保留停止與失敗清理機制。這些修正針對管理員程序式摟腰，不重寫配角 FBX 軌道。

不需重新匯入 FBX，保留使用者的 root 校準值。C++ 編譯、四組 CTest 與網頁測試通過；新增完整 transport + PumpPose 的 83.0 到 89.0 拖曳測試、固定拖曳目標、手肘平面奇異方向連續性、配角脊椎傾斜時手腕不突然翻轉。尚未遊戲內確認接觸外觀，沒有使用 Computer Use。










# 0.31.0 UI 與自動校準

- 導入動畫增加「選擇 Blender 資料夾」，可指定含 blender.exe 的安裝資料夾或 Blender Foundation 資料夾。有效位置保存至本機設定，重啟後沿用；無效位置不覆蓋既有設定。
- 管理員姿勢標示為測試功能；連接遊戲入口移到主控上方。
- 移除校準啟用開關。校準區播放與時間軸操作自動進入校準，停止還原後退出。
- 選擇匯入動畫即顯示該動畫時間、區間與標記，連接成功時在 Gameplay 回呼建立第一幀暫停預覽；切換動畫不沿用前一段時間。未連接時可先查看資訊。
- 循環校準動畫放在支撐下、播放上。保存動畫與另存動畫片段同時只在所選動畫已進入預覽時顯示。保存加入模組動畫庫；另存將所選區間寫到使用者指定 JSON，不新增動畫庫項目。
- 匯出設定改稱另存參數設定；還原骨架預設與人物根節點分類同層縮排。
- 即時網格調整標示未完成；EFMI 即時功能仍擱置。

原生與網頁同步更新。套件編譯與自動測試通過，遊戲內畫面仍需實測。

# 0.31.1 Blender 路徑與快捷鍵切換

導入區顯示實際解析到的 Blender 資料夾（包含自動搜尋結果）；未找到時提示選擇資料夾。播放快捷鍵預設時，按不同的已設定快捷鍵會還原目前動畫並啟動下一個；按目前快捷鍵仍為停止。

## GitHub 發布流程設定（2026-10-07，模組版本不變）

- git-release 新增 GitHub Actions：每次分支 push 封裝現有執行檔，預設分支的新版本自動建立 Release。
- ZIP 名稱及 Release 標籤取自 module.json；預發布後綴保留。同版本 Release 不覆蓋。
- 新增獨立封裝腳本，ZIP 根目錄直接放 module.json；排除開發設定、根 README、文件、外部模型與暫存，保留動作資料與來源說明。
- 本次只設定發布工具，沒有變更模組功能、DLL 或模組版本。GitHub 尚未連接，雲端執行待首次 push 驗證。
- 本機驗證：ZIP 生成成功、CRC 與 module.json 版本檢查通過；14 個執行資源檔案的目錄結構已確認。重複輸出同名 ZIP 被拒絕，舊產物保留。環境未提供 YAML 解析套件，工作流程未經自動 YAML 解析；GitHub 雲端發布與遊戲內載入尚未驗證。

### 封裝範圍調整（2026-10-07，模組版本不變）

- 按使用者指定，ZIP 根目錄僅含 examples、native、tools、ui 與 module.json；四個資料夾遞迴包含執行資源，沿用暫存與私人 FBX 排除規則。
- 根目錄 NLOHMANN-LICENSE.MIT 不再加入 ZIP；模組 DLL 與版本未變更。
- 本機封裝與 CRC 檢查通過，確認 ZIP 根目錄恰好五個指定項目。驗證包另存 artifacts/github-package-five-only，未覆蓋舊 ZIP。GitHub 雲端執行仍待 push 驗證。
