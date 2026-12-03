#include "../H/SessionInitPlan.h"

// 初期化の工程の番号の分類と、バーの進み具合への重みを実装する。

// 工程の重みをまとめる。
namespace
{
  //========= 工程の重み=========
  // Debug構成の実測で、銃のモデルの読込は4種で約10秒、敵のモデルの読込は見た目1つで約0.5秒だった。重みは、その読込の時間に比例させている。
  // ステージと描画の初期化の重み。
  constexpr float ns_RENDER_WEIGHT = 1.0f;
  // 敵の見た目1つの読込の重み。
  constexpr float ns_ENEMY_MODEL_WEIGHT = 5.0f;
  // 銃の武器1種類の読込の重み。
  constexpr float ns_WEAPON_MODEL_WEIGHT = 25.0f;
  // 敵の更新への参照の登録の重み。
  constexpr float ns_ENEMY_CONTROLLER_WEIGHT = 0.2f;
  // プレイヤー側の登録の重み。
  constexpr float ns_PLAYER_WEIGHT = 0.5f;
  // 第1ウェーブの生成の重み。
  constexpr float ns_FIRST_WAVE_WEIGHT = 0.5f;
  // 範囲外の工程の番号に使う重み。
  constexpr float ns_INVALID_WEIGHT = 1.0f;
}

//========= 工程の問い合わせ関数=========
// 工程の番号を、種類と、種類の中の番号に分ける。
SESSION_INIT_STEP SessionInitPlan::Classify(int stepIndex) const
{
  // 工程の並びの区切りを求める。番号0は描画、続く敵の見た目の数だけが敵のモデル、続く武器の種類の数だけが銃のモデル、その後に3つの工程が続く。
  const int enemy_model_end = m_enemyModelCount;
  const int weapon_model_end = enemy_model_end + m_weaponCount;

  // 番号が範囲外の場合は、種類が無効のまま返す。
  if(stepIndex < 0 || stepIndex >= GetStepCount())return SESSION_INIT_STEP{};

  // 番号0は、ステージと描画の初期化。
  if(stepIndex == 0)return SESSION_INIT_STEP{SESSION_INIT_STEP_KIND::e_RENDER,0};

  // 敵の見た目の範囲は、敵のモデルの読込。見た目の番号は、0から数える。
  if(stepIndex <= enemy_model_end)return SESSION_INIT_STEP{SESSION_INIT_STEP_KIND::e_ENEMY_MODEL,stepIndex - 1};

  // 武器の種類の範囲は、銃のモデルの読込。武器の種類の番号は、0から数える。
  if(stepIndex <= weapon_model_end)return SESSION_INIT_STEP{SESSION_INIT_STEP_KIND::e_WEAPON_MODEL,stepIndex - enemy_model_end - 1};

  // 残りの3つは、敵の更新・プレイヤー側・第1ウェーブの順。
  if(stepIndex == weapon_model_end + 1)return SESSION_INIT_STEP{SESSION_INIT_STEP_KIND::e_ENEMY_CONTROLLER,0};
  // 敵の更新の次は、プレイヤー側の登録。
  if(stepIndex == weapon_model_end + 2)return SESSION_INIT_STEP{SESSION_INIT_STEP_KIND::e_PLAYER,0};
  // 最後は、第1ウェーブの生成。
  return SESSION_INIT_STEP{SESSION_INIT_STEP_KIND::e_FIRST_WAVE,0};
}

// 工程の、バーの進み具合への重みを返す。
float SessionInitPlan::GetStepWeight(int stepIndex) const
{
  // 工程の種類ごとに、重みを選ぶ。範囲外の番号は、種類が無効のため、既定の重みになる。
  switch(Classify(stepIndex).kind){
  // ステージと描画の初期化。
  case SESSION_INIT_STEP_KIND::e_RENDER:return ns_RENDER_WEIGHT;
  // 敵の見た目1つの読込。
  case SESSION_INIT_STEP_KIND::e_ENEMY_MODEL:return ns_ENEMY_MODEL_WEIGHT;
  // 銃の武器1種類の読込。
  case SESSION_INIT_STEP_KIND::e_WEAPON_MODEL:return ns_WEAPON_MODEL_WEIGHT;
  // 敵の更新への参照の登録。
  case SESSION_INIT_STEP_KIND::e_ENEMY_CONTROLLER:return ns_ENEMY_CONTROLLER_WEIGHT;
  // プレイヤー側の登録。
  case SESSION_INIT_STEP_KIND::e_PLAYER:return ns_PLAYER_WEIGHT;
  // 第1ウェーブの生成。
  case SESSION_INIT_STEP_KIND::e_FIRST_WAVE:return ns_FIRST_WAVE_WEIGHT;
  // 範囲外の番号は、既定の重みにする。
  default:return ns_INVALID_WEIGHT;
  }
}
