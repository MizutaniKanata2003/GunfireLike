#include "../H/EffectController.h"

// 演出の粒の生成・更新・描画と、マズルフラッシュ・命中の火花・撃破の破片・ジャスト回避の広がり・スライディングの砂煙の生成を実装する。

//========= C++標準ライブラリ インクルード=========
#include <cmath> // std::sqrtで、正面方向から、右方向の向きを求めるために、水平方向の長さを求める。

//========= Framework インクルード=========
#include "Framework/3D/H/BasicMeshRenderer.h"
#include "Framework/3D/H/CameraMatrices.h"

//========= Scene インクルード=========
#include "Scene/Common/Enemy/H/Enemy.h"
#include "Scene/Common/Enemy/H/EnemyManager.h"
#include "Scene/Common/Object/H/Transform.h"
#include "Scene/Common/Weapon/H/WeaponSystem.h"

// 場面ごとの演出の数値をまとめる。
namespace
{
  //========= マズルフラッシュ=========
  // マズルフラッシュの粒の1辺の長さ。単位はワールド距離単位。
  constexpr float ns_MUZZLE_FLASH_SIZE = 0.15f;
  // マズルフラッシュが残る時間。単位は秒。
  constexpr float ns_MUZZLE_FLASH_SECONDS = 0.05f;
  // マズルフラッシュの色。黄。
  constexpr XMFLOAT4 ns_MUZZLE_FLASH_COLOR{1.0f,0.9f,0.3f,1.0f};
  // 視線がほぼ真上・真下を向く時の、水平方向の長さの下限。この値より小さい場合は、右方向をワールドのX軸にする。
  constexpr float ns_MIN_HORIZONTAL_LENGTH = 0.0001f;

  //========= 命中の火花=========
  // 火花の粒の数。
  constexpr std::size_t ns_SPARK_COUNT = 4;
  // 火花の飛ぶ方向。斜め上へ、4方向に散らす。長さは正規化せず、速さの係数を掛けて、速度にする。
  constexpr XMFLOAT3 ns_SPARK_DIRECTIONS[ns_SPARK_COUNT]{{1.0f,1.0f,1.0f},{-1.0f,1.0f,1.0f},{1.0f,1.0f,-1.0f},{-1.0f,1.0f,-1.0f}};
  // 火花の速さの係数。方向に掛けて、速度（ワールド距離単位毎秒）にする。
  constexpr float ns_SPARK_SPEED = 1.2f;
  // 火花の粒の1辺の長さ。単位はワールド距離単位。
  constexpr float ns_SPARK_SIZE = 0.08f;
  // 火花が残る時間。単位は秒。
  constexpr float ns_SPARK_SECONDS = 0.15f;
  // 火花の色。橙。
  constexpr XMFLOAT4 ns_SPARK_COLOR{1.0f,0.6f,0.1f,1.0f};

  //========= 撃破の破片=========
  // 撃破の破片の粒の数。
  constexpr std::size_t ns_DEFEAT_COUNT = 8;
  // 撃破の破片の飛ぶ方向。上へ向かって、水平に8方向へ散らす。長さは正規化せず、速さの係数を掛けて、速度にする。
  constexpr XMFLOAT3 ns_DEFEAT_DIRECTIONS[ns_DEFEAT_COUNT]{{1.0f,2.0f,0.0f},{-1.0f,2.0f,0.0f},{0.0f,2.0f,1.0f},{0.0f,2.0f,-1.0f},
                                                           {0.7f,3.0f,0.7f},{-0.7f,3.0f,0.7f},{0.7f,3.0f,-0.7f},{-0.7f,3.0f,-0.7f}};
  // 撃破の破片の速さの係数。方向に掛けて、速度（ワールド距離単位毎秒）にする。
  constexpr float ns_DEFEAT_SPEED = 1.0f;
  // 撃破の破片の粒の1辺の長さ。単位はワールド距離単位。
  constexpr float ns_DEFEAT_SIZE = 0.15f;
  // 撃破の破片が残る時間。単位は秒。
  constexpr float ns_DEFEAT_SECONDS = 0.4f;
  // 撃破の破片の色。赤み。
  constexpr XMFLOAT4 ns_DEFEAT_COLOR{0.9f,0.2f,0.2f,1.0f};

  //========= ジャスト回避の広がり=========
  // ジャスト回避の粒の数。
  constexpr std::size_t ns_DODGE_COUNT = 4;
  // ジャスト回避の粒の飛ぶ方向。水平に、前後左右の4方向。長さは1。
  constexpr XMFLOAT3 ns_DODGE_DIRECTIONS[ns_DODGE_COUNT]{{1.0f,0.0f,0.0f},{-1.0f,0.0f,0.0f},{0.0f,0.0f,1.0f},{0.0f,0.0f,-1.0f}};
  // ジャスト回避の粒の速さ。単位は、ワールド距離単位毎秒。
  constexpr float ns_DODGE_SPEED = 3.0f;
  // ジャスト回避の粒を出す位置の、プレイヤーの位置からの水平のずれ。視点に重なって、近いClip面で切れないための距離。単位はワールド距離単位。
  constexpr float ns_DODGE_START_DISTANCE = 0.5f;
  // ジャスト回避の粒を出す位置の、プレイヤーの位置からの高さのずれ。負の値で、視点より下へずらす。単位はワールド距離単位。
  constexpr float ns_DODGE_OFFSET_Y = -0.6f;
  // ジャスト回避の粒の1辺の長さ。単位はワールド距離単位。
  constexpr float ns_DODGE_SIZE = 0.2f;
  // ジャスト回避の粒が残る時間。単位は秒。
  constexpr float ns_DODGE_SECONDS = 0.3f;
  // ジャスト回避の粒の色。水色。
  constexpr XMFLOAT4 ns_DODGE_COLOR{0.4f,0.8f,1.0f,1.0f};

  //========= スライディングの砂煙=========
  // 砂煙を出す間隔。単位は秒。
  constexpr float ns_SLIDE_DUST_INTERVAL_SECONDS = 0.05f;
  // 砂煙を出す位置の、プレイヤーの位置（視点の高さ）からの高さのずれ。足元へ下げる量。単位はワールド距離単位。
  constexpr float ns_SLIDE_DUST_OFFSET_Y = 0.8f;
  // 砂煙が、滑る向きの後ろへ流れる速さ。単位は、ワールド距離単位毎秒。
  constexpr float ns_SLIDE_DUST_BACK_SPEED = 1.5f;
  // 砂煙が、上へ上がる速さ。単位は、ワールド距離単位毎秒。
  constexpr float ns_SLIDE_DUST_RISE_SPEED = 0.5f;
  // 砂煙の粒の1辺の長さ。単位はワールド距離単位。
  constexpr float ns_SLIDE_DUST_SIZE = 0.2f;
  // 砂煙が残る時間。単位は秒。
  constexpr float ns_SLIDE_DUST_SECONDS = 0.4f;
  // 砂煙の色。茶。
  constexpr XMFLOAT4 ns_SLIDE_DUST_COLOR{0.5f,0.35f,0.2f,1.0f};
}

//========= 初期化・終了関数=========
// Cube Rendererを借用し、全ての粒を消す。
bool EffectController::Initialize(ModelRegistry& registry)
{
  // 共有のCube Rendererを借用する。Registryが未初期化なら借用できず、失敗とする。
  if(!m_cubeRenderer.Acquire(registry))return false;

  // 旧い粒を持ち越さないよう、全ての粒を消す。
  Clear();
  return true;
}

// 全ての粒を消し、借用した参照を手放す。
void EffectController::Uninit()
{
  m_cubeRenderer.Release();
  Clear();
}

// 全ての粒と、砂煙の間隔の計測を消し、生成の位置を先頭へ戻す。
void EffectController::Clear()
{
  // 全ての粒を先頭から、使われていない枠へ戻す。
  for(EFFECT_STATE& effect : m_effects)effect = EFFECT_STATE{};
  m_nextIndex = 0;
  m_slideDustElapsedSeconds = 0.0f;
}

//========= 更新・描画関数=========
// 粒を1個生成する。
void EffectController::Spawn(const EFFECT_SPAWN_PARAMS& params)
{
  // 残り時間が0以下の粒は、使われていない枠と区別できず、割合の計算で0による除算にもなるため、生成しない。
  if(params.lifetimeSeconds <= 0.0f)return;

  // 生成の位置から順に、使われていない枠を探す。見つからなければ、生成の位置の粒（最も古い）を置き換える。
  std::size_t target_index = m_nextIndex;
  // 生成の位置から、配列を一周するまで、順に枠を調べる。
  for(std::size_t offset = 0; offset < m_effects.size(); ++offset){
    const std::size_t candidate_index = (m_nextIndex + offset) % m_effects.size();
    // 使われていない枠が見つかったら、探すのを止める。
    if(m_effects[candidate_index].remainingSeconds <= 0.0f){
      target_index = candidate_index;
      break;
    }
  }

  // 選んだ枠へ粒を設定し、次の探索の開始位置を、選んだ枠の次へ進める。
  m_effects[target_index] = EFFECT_STATE{params.position,params.velocity,params.color,params.size,params.lifetimeSeconds,params.lifetimeSeconds};
  m_nextIndex = (target_index + 1) % m_effects.size();
}

// 全ての粒の位置を進め、残り時間を減らし、終わった粒を消す。
void EffectController::Update(float deltaTime)
{
  // 全ての粒を先頭から更新する。
  for(EFFECT_STATE& effect : m_effects){
    // 使われていない枠は、更新せずに次へ進む。
    if(effect.remainingSeconds <= 0.0f)continue;

    // 残り時間を減らす。
    effect.remainingSeconds -= deltaTime;
    // 残り時間が0以下になった粒は、使われていない枠へ戻して、次へ進む。
    if(effect.remainingSeconds <= 0.0f){
      effect = EFFECT_STATE{};
      continue;
    }

    // 残った粒は、速度の分だけ位置を進める。
    effect.position.x += effect.velocity.x * deltaTime;
    effect.position.y += effect.velocity.y * deltaTime;
    effect.position.z += effect.velocity.z * deltaTime;
  }
}

// 残っている全ての粒を、残り時間の割合に応じた大きさで描く。
void EffectController::Draw(GraphicsSystem& graphicsSystem,const XMMATRIX& viewMatrix,const XMMATRIX& projectionMatrix) const
{
  // 借用しているCube Rendererを取得する。
  BasicMeshRenderer* cube_renderer = m_cubeRenderer.Get();
  // Rendererを借用していない場合は、描画しない。
  if(cube_renderer == nullptr)return;

  // 全ての粒に共通の、視点の行列を、1つの構造体にまとめる。回転はなし。
  const CAMERA_MATRICES camera{viewMatrix,projectionMatrix};
  Transform transform;
  transform.SetRotation(XMFLOAT3{});

  // 全ての粒を先頭から調べ、残っている粒だけ描く。
  for(const EFFECT_STATE& effect : m_effects){
    // 使われていない枠は、描かずに次へ進む。
    if(effect.remainingSeconds <= 0.0f)continue;

    // 生成した時の大きさに、残り時間の割合を掛け、時間とともに小さくする。Cubeは1辺1のため、倍率がそのまま1辺の長さになる。
    const float current_size = effect.size * (effect.remainingSeconds / effect.lifetimeSeconds);
    transform.SetPosition(effect.position);
    transform.SetScale(XMFLOAT3{current_size,current_size,current_size});

    // 画像を使わない単色（Color）で、粒の色・UV倍率1を指定して描く。
    const BasicMeshRenderer::CUBE_APPEARANCE appearance{effect.color,XMFLOAT2{1.0f,1.0f},BasicMeshRenderer::TEXTURE_TYPE::e_COLOR};
    cube_renderer->DrawCube(graphicsSystem,transform.GetWorldMatrix(),camera,appearance);
  }
}

//========= 場面の生成関数=========
// マズルフラッシュを、銃口の位置へ出す。
void EffectController::SpawnMuzzleFlash(const XMFLOAT3& eyePosition,const XMFLOAT3& forward,const XMFLOAT3& muzzleOffset)
{
  // 視線の右方向を、ワールドの上方向と正面方向の外積から求める。左手系のため、右 = 上 × 正面。
  // 上方向は(0,1,0)のため、外積は(正面のZ,0,正面のX × -1)になり、水平方向の長さで割って、長さ1にする。
  const float horizontal_length = std::sqrt(forward.x * forward.x + forward.z * forward.z);
  XMFLOAT3 right{1.0f,0.0f,0.0f};
  // ほぼ真上・真下を向いている場合は、水平方向が定まらないため、右方向をワールドのX軸のままにする。
  if(horizontal_length > ns_MIN_HORIZONTAL_LENGTH)right = XMFLOAT3{forward.z / horizontal_length,0.0f,-forward.x / horizontal_length};

  // 視線の上方向を、正面方向と右方向の外積から求める。右方向のY成分は0のため、式が簡単になる。
  const XMFLOAT3 up{forward.y * right.z,forward.z * right.x - forward.x * right.z,-forward.y * right.x};

  // 視点から、視線の右・上・前へ、銃口のずれの分だけずらした位置へ、動かない粒を1個出す。ずれの上方向が負なら、視点より下になる。
  EFFECT_SPAWN_PARAMS params{};
  params.position = XMFLOAT3{eyePosition.x + right.x * muzzleOffset.x + up.x * muzzleOffset.y + forward.x * muzzleOffset.z,
    eyePosition.y + right.y * muzzleOffset.x + up.y * muzzleOffset.y + forward.y * muzzleOffset.z,
    eyePosition.z + right.z * muzzleOffset.x + up.z * muzzleOffset.y + forward.z * muzzleOffset.z};
  params.color = ns_MUZZLE_FLASH_COLOR;
  params.size = ns_MUZZLE_FLASH_SIZE;
  params.lifetimeSeconds = ns_MUZZLE_FLASH_SECONDS;
  Spawn(params);
}

// 命中の火花を、命中点から斜め上へ散らして出す。
void EffectController::SpawnHitSparks(const XMFLOAT3& hitPoint)
{
  // 全ての火花に共通の、位置・色・大きさ・残り時間を設定する。
  EFFECT_SPAWN_PARAMS params{};
  params.position = hitPoint;
  params.color = ns_SPARK_COLOR;
  params.size = ns_SPARK_SIZE;
  params.lifetimeSeconds = ns_SPARK_SECONDS;

  // 4方向へ、方向ごとの速度を設定して、1個ずつ出す。
  for(const XMFLOAT3& direction : ns_SPARK_DIRECTIONS){
    params.velocity = XMFLOAT3{direction.x * ns_SPARK_SPEED,direction.y * ns_SPARK_SPEED,direction.z * ns_SPARK_SPEED};
    Spawn(params);
  }
}

// 発射の結果から、マズルフラッシュと、命中した弾ごとの火花を出す。
void EffectController::SpawnShotEffects(const WEAPON_UPDATE_RESULT& shotResult,const XMFLOAT3& muzzleOffset)
{
  // 発射していない結果と、弾が0個の結果は、出す対象がないため、何も出さない。
  if(!shotResult.didFire || shotResult.pelletCount <= 0)return;

  // マズルフラッシュは、1回の発射につき1個だけ、先頭の弾の始点（視点）と方向で、装備中の武器の銃口の位置へ出す。
  const SHOT_PELLET_RESULT& first_pellet = shotResult.pellets[0];
  SpawnMuzzleFlash(first_pellet.ray.origin,first_pellet.ray.direction,muzzleOffset);

  // 弾ごとに、命中した弾だけ、命中点へ火花を出す。
  for(int pellet_index = 0; pellet_index < shotResult.pelletCount; ++pellet_index){
    const SHOT_PELLET_RESULT& pellet = shotResult.pellets[pellet_index];
    // 命中しなかった弾は、火花を出さず、次の弾へ進む。
    if(!pellet.didHit)continue;

    SpawnHitSparks(pellet.rayHit.point);
  }
}

// 倒された敵の演出を、まだ出していない敵ごとに、敵の位置から上へ散らして出す。
void EffectController::SpawnDefeatEffects(EnemyManager& enemyManager)
{
  // 全ての粒に共通の、色・大きさ・残り時間を設定する。
  EFFECT_SPAWN_PARAMS params{};
  params.color = ns_DEFEAT_COLOR;
  params.size = ns_DEFEAT_SIZE;
  params.lifetimeSeconds = ns_DEFEAT_SECONDS;

  // 全ての敵を先頭から調べ、倒された演出をまだ出していない敵だけ、敵の位置から、8方向へ破片を出す。
  for(Enemy& enemy : enemyManager.GetEnemies()){
    // 演出を出す対象でない敵は、次へ進む。出す対象の場合は、出した旨を、この呼出しの中で敵へ記録する。
    if(!enemy.TakeDefeatEffectNotice())continue;

    params.position = enemy.GetBodySphere().center;
    // 8方向へ、方向ごとの速度を設定して、破片を1個ずつ出す。
    for(const XMFLOAT3& direction : ns_DEFEAT_DIRECTIONS){
      params.velocity = XMFLOAT3{direction.x * ns_DEFEAT_SPEED,direction.y * ns_DEFEAT_SPEED,direction.z * ns_DEFEAT_SPEED};
      Spawn(params);
    }
  }
}

// ジャスト回避の演出を、プレイヤーの付近から、水平に4方向へ広げて出す。
void EffectController::SpawnJustDodgeEffect(const XMFLOAT3& playerPosition)
{
  // 全ての粒に共通の、色・大きさ・残り時間を設定する。
  EFFECT_SPAWN_PARAMS params{};
  params.color = ns_DODGE_COLOR;
  params.size = ns_DODGE_SIZE;
  params.lifetimeSeconds = ns_DODGE_SECONDS;

  // 前後左右の4方向へ、プレイヤーから少し離れた位置から、方向ごとの速度で、1個ずつ出す。
  for(const XMFLOAT3& direction : ns_DODGE_DIRECTIONS){
    params.position = XMFLOAT3{playerPosition.x + direction.x * ns_DODGE_START_DISTANCE,playerPosition.y + ns_DODGE_OFFSET_Y,
      playerPosition.z + direction.z * ns_DODGE_START_DISTANCE};
    params.velocity = XMFLOAT3{direction.x * ns_DODGE_SPEED,0.0f,direction.z * ns_DODGE_SPEED};
    Spawn(params);
  }
}

// スライディング中だけ、一定の間隔で、足元から砂煙を1個ずつ出す。
void EffectController::UpdateSlideDust(bool isSliding,const XMFLOAT3& playerPosition,const XMFLOAT2& slideDirectionXZ,float deltaTime)
{
  // スライディングでなければ、間隔の計測を0へ戻して、次のスライディングを、最初から数える。
  if(!isSliding){
    m_slideDustElapsedSeconds = 0.0f;
    return;
  }

  // 経過時間を進める。
  m_slideDustElapsedSeconds += deltaTime;
  // 間隔に達するまでは、何も出さない。
  if(m_slideDustElapsedSeconds < ns_SLIDE_DUST_INTERVAL_SECONDS)return;

  // 間隔の分を引いて、次の間隔を数える。1回の呼出しで出すのは、1個だけ。
  m_slideDustElapsedSeconds -= ns_SLIDE_DUST_INTERVAL_SECONDS;

  // 足元（視点の高さから、表の分だけ下）へ、滑る向きの後ろへ流れて、少し上がる粒を1個出す。
  EFFECT_SPAWN_PARAMS params{};
  params.position = XMFLOAT3{playerPosition.x,playerPosition.y - ns_SLIDE_DUST_OFFSET_Y,playerPosition.z};
  params.velocity = XMFLOAT3{-slideDirectionXZ.x * ns_SLIDE_DUST_BACK_SPEED,ns_SLIDE_DUST_RISE_SPEED,-slideDirectionXZ.y * ns_SLIDE_DUST_BACK_SPEED};
  params.color = ns_SLIDE_DUST_COLOR;
  params.size = ns_SLIDE_DUST_SIZE;
  params.lifetimeSeconds = ns_SLIDE_DUST_SECONDS;
  Spawn(params);
}