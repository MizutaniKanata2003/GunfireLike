# コード指標レポート（I1）

対象: ファイル 231 個、関数 1025 個、クラス・構造体 265 個

## 1. 基準を超えた件数

| 項目 | 基準 | 超過の件数 |
|---|---|---|
| 関数の本体の行数 | 50行 | 1 |
| ネストの深さ | 3段 | 0 |
| 関数の引数の数 | 4個 | 2 |
| クラスの行数・メンバー数 | 400行・15個 | 2 |
| ファイルの物理行数 | 500行 | 0 |
| 重複（同じ並び） | 10行以上 | 16 |


## 2. 関数の本体の行数（上位30）

| ファイル | 関数 | 行 | 本体の行数 |
|---|---|---|---|
| Source/main.cpp | WinMain | 110 | 102 |


## 3. ネストの深さ（上位30）

（なし）


## 4. 引数の数（上位30）

| ファイル | 関数 | 行 | 引数 |
|---|---|---|---|
| Source/Framework/3D/CPP/PrimitiveMeshFactory.cpp | AppendTriangle | 53 | 5 |
| Source/Framework/3D/CPP/ShadowLitPipeline.cpp | CreateVertexShader | 55 | 5 |


## 5. クラス・構造体

| ファイル | 名前 | 行 | 本体の行数 | メンバー数 |
|---|---|---|---|---|
| Source/Scene/ShadowDioramaScene/H/ShadowDioramaScene.h | ShadowDioramaScene | 44 | 49 | 29 |
| Source/Debug/H/GameDebugUi.h | GAME_DEBUG_INFO | 17 | 28 | 28 |


## 6. ファイルの物理行数

（なし）


## 7. 重複（上位30）

| 行数 | 場所（ファイル:開始行） |
|---|---|
| 22 | Source/Framework/3D/CPP/SkinnedModelLoader.cpp:328<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:69 |
| 17 | Source/Framework/DirectX/CPP/RenderStateSet.cpp:146<br>Source/Framework/DirectX/CPP/ShadowPass.cpp:142 |
| 16 | Source/Debug/CPP/GameDebugController.cpp:47<br>Source/Scene/Common/Combat/CPP/PlayerCombatController.cpp:40<br>Source/Scene/GameScene/CPP/SessionDamageFlow.cpp:33 |
| 14 | Source/Scene/ResultScene/CPP/ResultScene.cpp:15<br>Source/Scene/TitleScene/CPP/TitleScene.cpp:22 |
| 14 | Source/Scene/ResultScene/H/ResultScene.h:20<br>Source/Scene/TitleScene/H/TitleScene.h:20 |
| 13 | Source/Scene/GameScene/H/GameScene.h:18<br>Source/Scene/ResultScene/H/ResultScene.h:11<br>Source/Scene/TitleScene/H/TitleScene.h:11 |
| 12 | Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp:32<br>Source/Framework/3D/CPP/SkinnedModelLoader.cpp:45<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:48 |
| 12 | Source/Scene/Common/Weapon/CPP/ShotController.cpp:73<br>Source/Scene/GameScene/CPP/SessionDamageFlow.cpp:23 |
| 11 | Source/Framework/DirectX/CPP/TextureLoader.cpp:227<br>Source/Framework/DirectX/CPP/TextureLoader.cpp:274 |
| 11 | Source/Scene/Common/Enemy/CPP/AreaTelegraph.cpp:15<br>Source/Scene/GameScene/CPP/EffectController.cpp:98 |
| 10 | Source/Scene/Common/Enemy/CPP/BossController.cpp:44<br>Source/Scene/GameScene/CPP/SessionEconomyFlow.cpp:34 |
| 10 | Source/Debug/CPP/GameDebugUi.cpp:18<br>Source/Debug/CPP/GameDebugUi.cpp:54<br>Source/Debug/CPP/GameDebugUi.cpp:82 |
| 10 | Source/Debug/CPP/ShadowDepthViewer.cpp:113<br>Source/Framework/3D/CPP/ShadowLitPipeline.cpp:258 |
| 10 | Source/Framework/3D/CPP/BasicColorPipeline.cpp:40<br>Source/Framework/3D/CPP/ShadowLitPipeline.cpp:109 |
| 10 | Source/Framework/3D/CPP/ObjModelRenderer.cpp:345<br>Source/Framework/3D/CPP/SkinnedModelRenderer.cpp:281 |
| 10 | Source/Framework/3D/CPP/SkinnedModelLoader.cpp:430<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:243 |


## 8. 数え方の限界

- 字句解析による簡易的な測定。マクロや特殊な書き方では、関数・クラスを取り違えることがある。
- 関数の本体の行数は、{ と } を含む行を除き、コメントと空行を除いて数える。
- ネストは、波括弧を持つ if・else・for・while・do・switch・Lambda を数える。波括弧のない制御文は数えない。
- 引数は、最上位のカンマの数から求める。仮想関数のoverride・外部APIの形に合わせた宣言も含むため、例外にするかは目視で決める。
- メンバー数は、クラス直下の、括弧を含まない文を数える（static・定数メンバーを含む）。
- 重複は、識別子と数値を無視して比較する。表の行・失敗検出の並びも検出するため、例外にするかは目視で決める。
