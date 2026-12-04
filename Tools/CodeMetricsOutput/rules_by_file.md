# 規約チェックの、ファイル別の工程案（自動生成。`Tools/RuleFileSummary.py`）

全件: 793（error 549・warn 244・info 0）。
工程（4ファイル以内）: 36 個。構造を変える工程で出力するファイル（除外）: 17 組。U1だけのファイル: 3 組。

## 1. 工程の一覧

| 工程 | フォルダー | ファイル | 件数 | 内訳 |
|---|---|---|---|---|
| F01 | (root) | main.cpp | 27 | B1 2、C1 10、C2 4、I3 2、T2 7、T3 1、T7 1 |
| F02 | Debug | CollisionDebugDrawer.cpp<br>CollisionDebugView.cpp<br>FreeCamera.cpp<br>FreeCamera.h | 7 | B1 3、C1 1、N8 1、T8 2、U1 2 |
| F03 | Debug | GameDebugController.cpp<br>GameDebugController.h<br>GameDebugUi.cpp<br>GameDebugUi.h | 5 | N8 3、T7 2 |
| F04 | Debug | ShadowDepthViewer.cpp<br>ShadowDepthViewer.h | 7 | C1 6、H1 1、U1 3 |
| F05 | Framework/2D | HUDCanvas.h<br>HUDSpriteRenderer.cpp<br>HUDSpriteRenderer.h | 9 | C1 2、N4 2、T2 3、T3 1、T4 1 |
| F06 | Framework/2D | HudTextRenderer.cpp<br>HUDTextRenderer.h | 5 | T2 2、T3 1、T4 2 |
| F07 | Framework/3D | BasicMeshRenderer.cpp<br>BasicMeshRenderer.h<br>PrimitiveMeshFactory.cpp<br>PrimitiveMeshFactory.h | 18 | B1 1、C1 3、C2 4、N1 1、N2 4、N8 2、T2 2、T3 1、U1 4 |
| F08 | Framework/3D | ShadowModel.cpp<br>ShadowModel.h<br>SkinnedAnimationPlayer.cpp<br>SkinnedAnimationPlayer.h | 41 | B1 4、C1 35、T6 1、T8 1、U1 6 |
| F09 | Framework/3D | SkinnedModelData.h<br>SkinnedModelRenderer.cpp<br>SkinnedModelRenderer.h<br>StaticMeshData.h | 23 | C1 19、I1 1、N8 2、T6 1、U1 1 |
| F10 | Framework/3D | StaticModelData.h | 1 | T8 1 |
| F11 | Framework/Audio | AudioSystem.cpp<br>AudioSystem.h | 37 | C1 5、I3 4、N8 24、T2 4、U1 9 |
| F12 | Framework/Collision | CollisionMath.cpp<br>CollisionResolver.cpp<br>CollisionShapes.h<br>CollisionWorld.cpp | 14 | B1 4、N8 8、T1 2、U1 3 |
| F13 | Framework/DirectX | GraphicsConstants.h<br>GraphicsErrorLog.cpp<br>GraphicsSystem.cpp<br>GraphicsSystem.h | 10 | C1 3、H2 1、N8 1、T2 2、T3 2、T4 1、U1 1 |
| F14 | Framework/DirectX | MeshBuffers.cpp<br>MeshBuffers.h<br>ShaderBinaryLoader.cpp<br>ShaderBinaryLoader.h | 5 | I1 1、T2 2、T3 2 |
| F15 | Framework/DirectX | ShadowConstants.h<br>ShadowLight.cpp<br>ShadowLight.h<br>ViewportArea.h | 5 | C1 3、H2 1、T8 1、U1 5 |
| F16 | Framework/Etc | AppConfig.h<br>FrameMonitor.h<br>GameTimer.cpp<br>GameTimer.h | 31 | B1 3、C1 4、H2 6、I4 1、N6 1、N7 5、T1 1、T2 6、T3 1、T4 2、T6 1、U1 3 |
| F17 | Framework/Etc | InitCheck.h<br>Logger.cpp<br>Logger.h | 7 | B1 1、H2 1、I1 1、N1 2、T2 2 |
| F18 | Framework/Input | FpsCamera.cpp<br>FpsCamera.h<br>InputSystem.cpp<br>InputSystem.h | 10 | H2 1、N8 1、T1 1、T2 4、T3 1、T4 1、T5 1、U1 1 |
| F19 | Framework/SceneParts | FadeOverlay.cpp<br>FadeOverlay.h<br>LoadingScreen.cpp<br>LoadingScreen.h | 14 | B1 1、C1 7、T1 2、T2 1、T3 2、T4 1、U1 1 |
| F20 | Scene/Common/Camera | CameraFovController.cpp<br>CameraFovController.h | 10 | H1 1、N8 3、T1 6 |
| F21 | Scene/Common/Combat | JustDodgeJudge.cpp<br>JustDodgeJudge.h<br>PlayerCombatController.h | 3 | H2 1、T4 2 |
| F22 | Scene/Common/Core | SceneManager.cpp<br>SceneManager.h | 7 | C1 1、I3 3、I4 1、T2 2 |
| F23 | Scene/Common/Enemy | Enemy.cpp<br>Enemy.h<br>EnemyAnimationTable.h | 17 | N8 2、T1 14、T5 1、U1 2 |
| F24 | Scene/Common/Enemy | EnemyCorpseFader.cpp<br>EnemyCorpseFader.h<br>EnemyManager.h | 26 | B1 6、C1 11、H2 8、T1 1 |
| F25 | Scene/Common/Enemy | EnemyModelLibrary.cpp<br>EnemyModelLibrary.h<br>EnemyModelPlayback.cpp<br>EnemyModelPlayback.h | 72 | B1 7、C1 42、C2 4、N8 2、T1 12、T5 1、T6 1、T8 3、U1 3 |
| F26 | Scene/Common/Enemy | EnemyProjectile.cpp<br>EnemyRangedBehavior.h<br>EnemyTable.h<br>EnemyWaveTable.h | 8 | B1 1、T1 7、U1 1 |
| F27 | Scene/Common/Player | HealItems.h<br>PlayerHealth.h<br>PlayerSuite.h<br>Wallet.h | 18 | B1 4、C1 1、H2 9、N8 2、T1 2、U1 1 |
| F28 | Scene/Common/Reward | RewardController.h | 22 | B1 4、C1 5、H2 6、T1 7 |
| F29 | Scene/Common/Shop | ShopController.h | 34 | B1 5、C1 22、H2 7 |
| F30 | Scene/Common/Stage | ExitDoor.cpp<br>ExitDoor.h<br>RoomController.cpp<br>StageController.cpp | 8 | B1 3、H1 4、T1 1 |
| F31 | Scene/Common/UI | UiButton.h | 3 | H2 2、N8 1 |
| F32 | Scene/Common/Weapon | ShotController.h<br>WeaponInventory.h<br>WeaponSystem.h<br>WeaponTable.h | 30 | B1 3、C1 10、H2 14、T1 1、T5 2 |
| F33 | Scene/Common/Weapon | WeaponUpgrade.h | 3 | T1 3 |
| F34 | Scene/GameScene | EconomyController.cpp<br>GameHUD.cpp<br>GameHUD.h | 12 | B1 4、C1 4、N8 2、T1 2、U1 3 |
| F35 | Scene/GameScene | GameHUDScreenEffect.cpp<br>GameHUDScreenEffect.h<br>GameHUDShop.cpp<br>GameHUDStyle.h | 22 | B1 8、C1 3、C2 3、N8 1、T1 7 |
| F36 | Scene/GameScene | RunController.h<br>ShopFlow.cpp<br>WeaponView.cpp<br>WeaponView.h | 7 | C1 1、C2 1、H2 2、N8 2、T1 1、U1 1 |

## 2. 構造を変える工程で出力するファイル（除外）

| フォルダー | 名前 | ファイル | 件数 |
|---|---|---|---|
| Framework/2D | hudrenderer | HudRenderer.cpp<br>HUDRenderer.h | 6 |
| Framework/3D | basiccolorpipeline | BasicColorPipeline.cpp<br>BasicColorPipeline.h | 2 |
| Framework/3D | shadowlitpipeline | ShadowLitPipeline.cpp<br>ShadowLitPipeline.h | 10 |
| Framework/3D | skinnedanimationloader | SkinnedAnimationLoader.cpp | 14 |
| Framework/3D | skinnedmodelloader | SkinnedModelLoader.cpp | 42 |
| Framework/3D | staticmodelloader | StaticModelLoader.cpp<br>StaticModelLoader.h | 27 |
| Framework/DirectX | renderstateset | RenderStateSet.cpp<br>RenderStateSet.h | 6 |
| Framework/DirectX | shadowpass | ShadowPass.cpp<br>ShadowPass.h | 6 |
| Framework/DirectX | textureloader | TextureLoader.cpp<br>TextureLoader.h | 20 |
| Scene/Common/Enemy | areatelegraph | AreaTelegraph.h | 2 |
| Scene/Common/Enemy | bosscontroller | BossController.cpp<br>BossController.h | 2 |
| Scene/Common/UI | buttonmenuview | ButtonMenuView.cpp | 3 |
| Scene/GameScene | effectcontroller | EffectController.cpp<br>EffectController.h | 6 |
| Scene/GameScene | gameinputhelper | GameInputHelper.h | 4 |
| Scene/GameScene | gamescene | GameScene.h | 2 |
| Scene/ResultScene | resultscene | ResultScene.cpp<br>ResultScene.h | 3 |
| Scene/TitleScene | titlescene | TitleScene.cpp<br>TitleScene.h | 3 |

## 3. U1だけのファイル（工程に入れない）

| フォルダー | 名前 | ファイル | U1 |
|---|---|---|---|
| Framework/DirectX | shadowmap | ShadowMap.h | 2 |
| Framework/Etc | gameobject | GameObject.h | 3 |
| Scene/Common/Player | playercontroller | PlayerController.h | 2 |

## 4. 規則ごとの件数

| 規則 | 件数 |
|---|---|
| B1 | 80 |
| C1 | 286 |
| C2 | 16 |
| D1 | 1 |
| H1 | 8 |
| H2 | 59 |
| I1 | 8 |
| I3 | 9 |
| I4 | 2 |
| N1 | 4 |
| N2 | 4 |
| N4 | 2 |
| N6 | 1 |
| N7 | 5 |
| N8 | 59 |
| T1 | 72 |
| T2 | 53 |
| T3 | 12 |
| T4 | 15 |
| T5 | 7 |
| T6 | 6 |
| T7 | 9 |
| T8 | 8 |
| U1 | 67 |
