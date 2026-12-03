# コード指標レポート（I1。M19で、例外の自動分類を追加）

対象: ファイル 215 個、関数 950 個、クラス・構造体 251 個

例外のパス（規約02の13.10）: `Source/main.cpp`、`Source/Debug/`

## 1. 基準を超えた件数

| 項目 | 基準 | 解消が必要 | 例外（パスで分類） |
|---|---|---|---|
| 関数の本体の行数 | 50行 | 0 | 1 |
| ネストの深さ | 3段 | 0 | 0 |
| 関数の引数の数 | 4個 | 0 | 0 |
| クラスの行数・メンバー数 | 400行・15個 | 0 | 1 |
| ファイルの物理行数 | 500行 | 0 | 0 |
| 重複（同じ並び） | 10行以上 | 14 | 1 |


「解消が必要」は、例外のパス以外の超過。以下の2〜7章は、「解消が必要」の項目だけを載せる。例外は、9章に載せる。

## 2. 関数の本体の行数（上位30）

（なし）


## 3. ネストの深さ（上位30）

（なし）


## 4. 引数の数（上位30）

（なし）


## 5. クラス・構造体

（なし）


## 6. ファイルの物理行数

（なし）


## 7. 重複（上位30）

| 行数 | 場所（ファイル:開始行） |
|---|---|
| 22 | Source/Framework/3D/CPP/SkinnedModelLoader.cpp:328<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:69 |
| 20 | Source/Scene/ResultScene/CPP/ResultScene.cpp:15<br>Source/Scene/TitleScene/CPP/TitleScene.cpp:18 |
| 17 | Source/Framework/DirectX/CPP/RenderStateSet.cpp:146<br>Source/Framework/DirectX/CPP/ShadowPass.cpp:142 |
| 16 | Source/Debug/CPP/GameDebugController.cpp:47<br>Source/Scene/Common/Combat/CPP/PlayerCombatController.cpp:40<br>Source/Scene/GameScene/CPP/SessionDamageFlow.cpp:33 |
| 14 | Source/Scene/ResultScene/H/ResultScene.h:20<br>Source/Scene/TitleScene/H/TitleScene.h:20 |
| 13 | Source/Scene/GameScene/H/GameScene.h:18<br>Source/Scene/ResultScene/H/ResultScene.h:11<br>Source/Scene/TitleScene/H/TitleScene.h:11 |
| 12 | Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp:32<br>Source/Framework/3D/CPP/SkinnedModelLoader.cpp:45<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:48 |
| 12 | Source/Scene/Common/Weapon/CPP/ShotController.cpp:73<br>Source/Scene/GameScene/CPP/SessionDamageFlow.cpp:23 |
| 11 | Source/Framework/DirectX/CPP/TextureLoader.cpp:227<br>Source/Framework/DirectX/CPP/TextureLoader.cpp:274 |
| 11 | Source/Scene/Common/Enemy/CPP/AreaTelegraph.cpp:15<br>Source/Scene/GameScene/CPP/EffectController.cpp:98 |
| 10 | Source/Scene/Common/Enemy/CPP/BossController.cpp:44<br>Source/Scene/GameScene/CPP/SessionEconomyFlow.cpp:34 |
| 10 | Source/Framework/3D/CPP/BasicColorPipeline.cpp:40<br>Source/Framework/3D/CPP/ShadowLitPipeline.cpp:138 |
| 10 | Source/Framework/3D/CPP/ObjModelRenderer.cpp:345<br>Source/Framework/3D/CPP/SkinnedModelRenderer.cpp:281 |
| 10 | Source/Framework/3D/CPP/SkinnedModelLoader.cpp:430<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:243 |


## 8. 数え方の限界

- 字句解析による簡易的な測定。マクロや特殊な書き方では、関数・クラスを取り違えることがある。
- 関数の本体の行数は、{ と } を含む行を除き、コメントと空行を除いて数える。
- ネストは、波括弧を持つ if・else・for・while・do・switch・Lambda を数える。波括弧のない制御文は数えない。
- 引数は、最上位のカンマの数から求める。仮想関数のoverride・外部APIの形に合わせた宣言も含める。例外は、パスだけで分類し（規約02の13.10）、個別の例外はない。
- メンバー数は、クラス直下の、括弧を含まない文を数える（static・定数メンバーを含む）。
- 重複は、識別子と数値を無視して比較する。全ての場所が例外のパスにある重複だけを、例外とする。
- 例外の分類は、パスだけで行う。例外にした項目の理由は、該当のコメントと、例外台帳に記す（規約02の13.10）。

## 9. 例外（例外のパスにある超過）

| 項目 | ファイル | 名前 | 内容 |
|---|---|---|---|
| 関数の行数 | Source/main.cpp | WinMain | 102行 |
| クラス・構造体 | Source/Debug/H/GameDebugUi.h | GAME_DEBUG_INFO | 28行・28個 |
| 重複 | Source/Debug/CPP/GameDebugUi.cpp:18<br>Source/Debug/CPP/GameDebugUi.cpp:54<br>Source/Debug/CPP/GameDebugUi.cpp:82 |  | 10行 |

