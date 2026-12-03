#pragma once

// 1回のプレイの初期化の工程の並び（工程の番号と、種類・種類の中の番号の対応）と、読込画面のバーの進み具合への重みを定める。
// 敵の見た目の数と、武器の種類の数は、呼出側から受け取る。各工程の実行と、ゲームの状態は、担当しない（GameSessionが行う）。

//========= 初期化の工程の種類=========
// 初期化の工程の種類。工程の並びの順に並べている。
enum class SESSION_INIT_STEP_KIND
{
  e_INVALID,          // 工程の番号が範囲外。
  e_RENDER,           // ステージと描画（HUDとCollision可視化）の初期化。
  e_ENEMY_MODEL,      // 敵の見た目1つのモデルと動きの読込。
  e_WEAPON_MODEL,     // 一人称の銃の、武器1種類のモデルの読込。
  e_ENEMY_CONTROLLER, // 敵の更新への参照の登録。
  e_PLAYER,           // プレイヤー側・ショップ・報酬とショップの入力の受渡し・被弾の反映・デバッグ操作（Debug構成だけ）の登録。
  e_FIRST_WAVE        // 第1部屋の敵の生成。
};

// 工程の番号を分類した結果。
struct SESSION_INIT_STEP
{
  // 工程の種類。
  SESSION_INIT_STEP_KIND kind{SESSION_INIT_STEP_KIND::e_INVALID};
  // 種類の中の番号。敵のモデルは見た目の番号、銃のモデルは武器の種類の番号（どちらも0から）。他の種類では0。
  int itemIndex{};
};

// 初期化の工程の並びと重みを扱うクラス。
class SessionInitPlan final
{
public:
  //========= 生成関数=========
  // 工程の数を決める、2つの数を受け取る。
  // enemyModelCount: 敵の見た目の数。0以上。
  // weaponCount: 武器の種類の数。0以上。
  constexpr SessionInitPlan(int enemyModelCount,int weaponCount): m_enemyModelCount(enemyModelCount),m_weaponCount(weaponCount) {}

  //========= 工程の問い合わせ関数=========
  // 工程の数を返す。描画・敵の見た目ごと・武器の種類ごと・敵の更新・プレイヤー側・第1ウェーブの順に並ぶ。
  [[nodiscard]] constexpr int GetStepCount() const { return m_enemyModelCount + m_weaponCount + 4; }
  // 工程の番号を、種類と、種類の中の番号に分ける。
  // stepIndex: 工程の番号。0以上、GetStepCount()未満。範囲外の番号は、種類が無効になる。
  [[nodiscard]] SESSION_INIT_STEP Classify(int stepIndex) const;
  // 工程の、バーの進み具合への重みを返す。時間のかかる工程ほど、大きい。
  // stepIndex: 工程の番号。範囲外の番号は、重み1として扱う。
  [[nodiscard]] float GetStepWeight(int stepIndex) const;

private:
  //========= 工程の数を決める値=========
  // 敵の見た目の数。
  int m_enemyModelCount;
  // 武器の種類の数。
  int m_weaponCount;
};
