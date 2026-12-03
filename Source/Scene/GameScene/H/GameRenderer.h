#pragma once

// ゲーム中の描画（3Dのワールド、一人称の銃、画像のHUD、Collisionの可視化）をまとめて担当する。
// 画像のHUD（GameHud）と、Collision可視化（CollisionDebugView。Debug構成だけ）と、演出（EffectController）と、一人称の銃（WeaponView）を所有し、床と壁・範囲の予告・出口・敵・敵の弾・演出・Collisionの線・銃を3Dで描画し、HUDを描画する。
// 描画する値（HUDの状態）の決定・ゲームの進行・入力・演出を出す場面の判断は担当しない。ステージ・敵・カメラ・射撃は、借用する参照として受け取る。

//========= Debug インクルード=========
#ifdef _DEBUG // Debug構成だけで使う、Collisionの可視化。
#include "Debug/H/CollisionDebugView.h"
#endif // _DEBUG

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

//========= Scene インクルード=========
#include "Scene/GameScene/H/EffectController.h"
#include "Scene/GameScene/H/GameHud.h"
#include "Scene/GameScene/H/WeaponView.h"

//========= 前方宣言=========
class EnemyController;
class FpsCamera;
class GraphicsSystem;
class ShotController;
class StageController;

// GameRendererが借用する参照先をまとめる。参照先は、Uninitまで有効であること。
struct GAME_RENDERER_LINKS
{
  // 床・壁・出口の描画と、Collisionの取得元となるステージ。
  StageController* stage{};
  // 範囲の予告・敵・敵の弾の描画元。
  EnemyController* enemyController{};
  // Collisionの線の始点を求めるための、位置と向きの取得元となるカメラ。読み取りだけを行う。
  const FpsCamera* camera{};
  // 一人称の銃として描く、装備中の武器の取得元となる射撃。読み取りだけを行う。
  const ShotController* shotController{};
};

// ゲーム中の3Dとワールドの描画、一人称の銃の描画、HUDの描画、Collision可視化、演出を担当するクラス。
class GameRenderer final
{
public:
  //========= 初期化・終了関数=========
  // 参照先を登録し、Collision可視化（Debug構成だけ）とHUDと演出を初期化し、一人称の銃の表示の位置を設定する。ステージの初期化の後に呼ぶ。銃のモデルは、ここでは読み込まない（LoadWeaponStepで、武器ごとに読み込む）。
  // graphicsSystem: Resource生成に使う描画基盤。Uninitまで有効であること。
  // links: 借用する参照先。1つでも欠けている場合は、何も登録せず失敗する。
  // 戻り値: 登録と初期化に成功したらtrue。失敗した場合は、失敗した対象をログへ記録してfalse。後始末は、呼出側がUninitで行う。
  [[nodiscard]] bool Initialize(GraphicsSystem& graphicsSystem,const GAME_RENDERER_LINKS& links);
  // HUDとCollision可視化と演出と一人称の銃を解放し、参照先を手放す。未初期化でも、繰り返しても呼出可能。
  void Uninit();

  //========= 読込関数=========
  // 一人称の銃の、武器1種類のモデルを読み込む。Initializeの後に、読み込む武器ごとに呼ぶ。Resourceを生成するため、Scene初期化中にだけ呼ぶ。
  // graphicsSystem: Resource生成に使う描画基盤。Uninitまで有効であること。
  // weaponIndex: 武器の種類の値（表の添字）。0以上、WEAPON_TABLE::ns_WEAPON_COUNT未満。
  // 戻り値: 読み込めたらtrue。読み込めなかった武器は、描かないだけで、ゲームは続ける。失敗の理由は、WeaponViewと各Loaderがログへ記録する。
  bool LoadWeaponStep(GraphicsSystem& graphicsSystem,int weaponIndex);

  //========= 描画関数=========
  // 床・壁・範囲の予告・出口・敵・敵の弾・演出・Collisionの線（Debug構成だけ）・一人称の銃を、この順に3Dで描画する。参照先が未登録の場合は何もしない。
  // graphicsSystem: 描画基盤。この関数の中で、Render Passを不透明用へ設定する。
  // viewMatrix: World空間からView空間への変換行列。
  // projectionMatrix: View空間からClip空間への変換行列。
  void DrawWorld(GraphicsSystem& graphicsSystem,const XMMATRIX& viewMatrix,const XMMATRIX& projectionMatrix);
  // 3Dの上に、画像のHUDを描画する。この関数の中で、Render Passを画面UI用へ設定する。
  // graphicsSystem: 描画基盤。
  // hudState: 描画する値。参照は保持しない。
  void DrawHud(GraphicsSystem& graphicsSystem,const GAME_HUD_STATE& hudState);

  //========= Getter関数=========
#ifdef _DEBUG // Debug構成だけで使う、Collisionの可視化。
  // Collision可視化を返す。表示の切替・弾道の通知・視線のRayの更新に、プレイヤー・デバッグ・GameSessionが使う。
  // 戻り値の参照は、このGameRendererの寿命を超えて保持しない。
  [[nodiscard]] CollisionDebugView& GetCollisionDebugView() { return m_collisionDebugView; }
#endif // _DEBUG
  // 演出を返す。粒の生成と更新を、GameSessionが行う。
  // 戻り値の参照は、このGameRendererの寿命を超えて保持しない。
  [[nodiscard]] EffectController& GetEffectController() { return m_effectController; }
  // 装備中の武器の、マズルフラッシュを出す銃口の位置を返す。視点からの、右（X）・上（Y）・前（Z）のずれで、単位はワールド距離単位。調整の画面で、武器ごとに変えられる。
  // 戻り値の参照は、このGameRendererの寿命を超えて保持しない。
  [[nodiscard]] const XMFLOAT3& GetMuzzleOffset() const { return m_weaponView.GetMuzzleOffset(); }

private:
  //========= 描画の補助関数=========
  // 装備中の武器を、一人称の銃として、ワールドの上に重ねて描く。銃が壁や敵に隠れたり、めり込んで見えたりしないよう、先に深度を消す。
  // graphicsSystem: 描画基盤。
  // projectionMatrix: View空間からClip空間への変換行列。
  void DrawWeaponView(GraphicsSystem& graphicsSystem,const XMMATRIX& projectionMatrix);

  //========= 参照先=========
  // 床・壁・出口・Collisionの取得元。非所有。未登録はnullptr。
  StageController* m_stage{};
  // 範囲の予告・敵・敵の弾の描画元。非所有。未登録はnullptr。
  EnemyController* m_enemyController{};
  // Collisionの線の始点を求めるカメラ。非所有。未登録はnullptr。
  const FpsCamera* m_camera{};
  // 装備中の武器の取得元。非所有。未登録はnullptr。
  const ShotController* m_shotController{};

  //========= 所有Resource=========
  // 画像で描くHUD。
  GameHud m_gameHud{};
#ifdef _DEBUG // Debug構成だけで使う、Collisionの可視化。
  // Collisionの可視化（Colliderの線・視線のRay・弾道）。F3で表示を切り替える。
  CollisionDebugView m_collisionDebugView{};
#endif // _DEBUG
  // 演出の粒（発砲・命中・撃破などの小さなCube）。Cube Rendererは、ステージの共有Registryから借用する。
  EffectController m_effectController{};
  // 一人称の銃（腕を含む）。4種の武器のモデルを所有する。
  WeaponView m_weaponView{};
};