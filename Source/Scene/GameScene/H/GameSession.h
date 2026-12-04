#pragma once

// 1回のプレイの流れを担当する。初期化・更新・描画・終了の中で、ステージ・プレイヤー側一式・敵・時間（ヒットストップとスロー）・通貨と報酬・ショップと武器の所持・プレイの終了・デバッグ（Debug構成だけ）・描画の順序と仲介を行う。
// 移動・戦闘・射撃などの個別の規則は、各クラスが持つ。被弾とジャスト回避の効果の反映は、SessionDamageFlowへ任せる。初期化の工程の並びと重みは、SessionInitPlanが定める。
// Scene遷移は担当せず、タイトルへ戻る・やり直す・クリアした、という要求を、更新の結果として呼出側へ返す。

#ifdef _DEBUG // Debug構成だけで使う、デバッグ操作とデバッグUI。
//========= Debug インクルード=========
#include "Debug/H/GameDebugController.h"
#endif // _DEBUG

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

//========= Scene インクルード=========
#include "Scene/Common/Combat/H/TimeScaleController.h"
#include "Scene/Common/Enemy/H/EnemyController.h"
#include "Scene/Common/Player/H/PlayerSuite.h"
#include "Scene/Common/Stage/H/StageController.h"
#include "Scene/GameScene/H/EconomyController.h"
#include "Scene/GameScene/H/GameRenderer.h"
#include "Scene/GameScene/H/RunController.h"
#include "Scene/GameScene/H/SessionDamageFlow.h"
#include "Scene/GameScene/H/SessionEconomyFlow.h"
#include "Scene/GameScene/H/SessionInitPlan.h"
#include "Scene/GameScene/H/ShopFlow.h"

//========= 前方宣言=========
class AudioSystem;
class GraphicsSystem;
class InputSystem;

// 更新の結果。呼出側が、次の動作を選ぶために使う。
enum class GAME_SESSION_RESULT
{
  e_CONTINUE,        // プレイを続ける。
  e_RETURN_TO_TITLE, // タイトルへ戻る要求があった。呼出側がScene遷移を予約する。
  e_RETRY,           // プレイヤーが死亡し、終了後の待ち時間が過ぎた。呼出側が、新しいプレイ（初期状態）を始める。
  e_CLEARED          // 最終部屋をクリアし、終了後の待ち時間が過ぎた。呼出側が、クリア後の画面へ進む。
};

// ステージ・プレイヤー側一式・敵・時間・通貨と報酬・ショップと武器の所持・プレイの終了・デバッグ・描画を仲介して、1回のプレイを進めるクラス。
class GameSession final
{
public:
  //========= 生成関数=========
  // 共有Systemを所有せず、使用する参照だけを登録する。Resource生成はInitで行う。
  // inputSystem: キー入力の取得先とCapture設定先。このGameSessionより長く生存すること。
  // graphicsSystem: Resource生成・描画先サイズ取得・描画の基盤。Finalizeまで有効であること。
  // audioSystem: Game用BGMの再生先。このGameSessionの使用期間中は有効であること。
  GameSession(InputSystem& inputSystem,GraphicsSystem& graphicsSystem,AudioSystem& audioSystem);

  //========= ライフサイクル関数=========
  // プレイヤー側一式・ステージ・判定の状態・通貨と報酬・ショップと武器の所持と強化・プレイの状態・敵の弾と範囲の予告・デバッグ設定を初期状態へ戻し、カメラをプレイヤー位置へ合わせる。
  void Initialize();
  // プレイの初期化の工程の数を返す。呼出側は、0から、この数より1小さい番号まで、順にRunInitStepを呼ぶ。敵の見た目・銃の種類を足すと、その分だけ、工程が増える。
  [[nodiscard]] static constexpr int GetInitStepCount() { return CreateInitPlan().GetStepCount(); }
  // 工程の、バーの進み具合への重みを返す。時間のかかる工程ほど、大きい。全工程の重みの合計に対する割合で、バーが進む。
  // stepIndex: 工程の番号。範囲外の番号は、重み1として扱う。
  [[nodiscard]] static float GetInitStepWeight(int stepIndex);
  // 初期化の工程を、番号の順に1つ実行する。順序は、後の対象が前の対象の参照を借用するため変えない。失敗した場合の後始末（Finalize）は、呼出側が行う。
  // 0は、ステージ・描画（HUDとCollision可視化）。1から敵の見た目の数までは、敵のモデルと動きを、見た目ごとに1つ読み込む。その次の、武器の種類の数だけの工程は、一人称の銃のモデルを、武器ごとに1つ読み込む。
  // その次は、敵の更新への参照の登録、プレイヤー側・ショップ・報酬とショップの入力の受渡し・被弾の反映・デバッグ操作、第1部屋の敵の生成。
  // stepIndex: 工程の番号。0以上、GetInitStepCount()未満。範囲外ならfalse。
  // 戻り値: 工程が成功したらtrue。敵のモデルと銃のモデルの読込の失敗は、警告を出して、trueを返す（敵はCubeで描画し、銃は描かずに続ける）。それ以外の失敗は、対象をログへ記録してfalse。
  [[nodiscard]] bool RunInitStep(int stepIndex);
  // 全ての初期化の工程が成功した後に、FPS操作とGame用BGMを有効にする。工程が1つでも失敗した場合は、呼ばない。
  void StartPlay();
  // プレイを、最初の部屋の第1ウェーブから、初期状態でやり直す。読み込み済みの敵のモデルと銃のモデル、ステージの床・壁・出口は、解放せず、そのまま使う。StartPlayの後で、プレイの更新が止まっている間に呼ぶ。
  // 敵・Collider・死体・弾・範囲の予告・演出の粒を消し、プレイヤー側・進行状態・時間・通貨と報酬・ショップと武器の所持と強化・プレイの状態・デバッグの記録（Debug構成だけ）を、Initializeと同じ状態へ戻す。第1ウェーブは、次の更新で生成する。CaptureとBGMは、変更しない。
  void RestartRun();
  // F2・F1・F4の入力とデバッグ操作（Debug構成だけ）を処理し、時間・部屋の進行・撃破の報酬の順に更新してから、プレイの終了（死亡・クリア）を判定し、続けて報酬選択・ショップ・武器の切替・プレイヤー・戦闘・敵の順に更新する。
  // deltaTime: 実時間の経過時間。単位は秒。各更新へは、ヒットストップ中は0、スロー中はプレイヤー以外へ縮めた値を、それぞれ渡す。報酬選択中とショップが開いている間は、時間を進めない。
  // Capture解除中と、報酬選択中・ショップが開いている間は、視点・移動・戦闘・敵の行動の更新を行わない。F2が押された場合は後続の更新を行わない。
  // プレイが終了（死亡・クリア）した後は、終了の判定より後の更新（報酬選択・ショップを含む）を止め、終了後の待ち時間が過ぎるまで、最後の画面を保つ。最終部屋のクリアでは、報酬選択もショップも開かない。
  // 戻り値: F2が押されたらe_RETURN_TO_TITLE。死亡の待ち時間が過ぎたらe_RETRY。クリアの待ち時間が過ぎたらe_CLEARED。それ以外はe_CONTINUE。
  [[nodiscard]] GAME_SESSION_RESULT Update(float deltaTime);
  // 描画先サイズに合わせて行列を作り、3D・画像のHUD・読み取り専用のデバッグUI（Debug構成だけ）を、この順に描画する。
  // 幅または高さが0なら何もしない。ImGuiフレーム開始後、描画データ確定前に呼ぶ。
  void Draw();
  // デバッグ・プレイヤー側・敵を先に終了し、その後にステージ・描画を解放する。繰り返し呼出可能。CaptureやBGMは変更しない。
  void Finalize();

private:
  //========= 初期化の補助関数=========
  // 敵の見た目の数と武器の種類の数から、初期化の工程の並びを作る。
  // 戻り値: 工程の並び。
  [[nodiscard]] static constexpr SessionInitPlan CreateInitPlan()
  {
    return SessionInitPlan{static_cast<int>(ENEMY_MODEL::ns_APPEARANCE_COUNT),static_cast<int>(WEAPON_TABLE::ns_WEAPON_COUNT)};
  }
  // 敵の見た目を1つ読み込む。読み込めなくても、ゲームは続ける。失敗した場合は、警告を出し、敵のモデルを全て解放する。
  // appearanceIndex: 読み込む見た目の番号。0以上、ENEMY_MODEL::ns_APPEARANCE_COUNT未満。
  void LoadEnemyModelStep(int appearanceIndex);
  // ステージ・描画（HUDとCollision可視化）を初期化する。失敗の後始末は、呼出側のInitがFinalizeで行う。
  // 戻り値: 全て成功したらtrue。失敗した場合は、失敗した対象をログへ記録してfalse。
  [[nodiscard]] bool InitRenderResources();
  // 敵の更新へ、使用する参照と通知先を渡す。失敗の後始末は、呼出側のInitがFinalizeで行う。
  // 戻り値: 登録に成功したらtrue。
  [[nodiscard]] bool InitEnemyController();
  // プレイヤー側一式・ショップ・報酬とショップの入力の受渡し・被弾の反映・デバッグ操作（Debug構成だけ）へ、使用する参照と通知先を渡す。失敗の後始末は、呼出側のInitがFinalizeで行う。
  // 戻り値: 全ての登録に成功したらtrue。
  [[nodiscard]] bool InitPlayerAndDebug();
  // 被弾とジャスト回避の効果の反映へ、使用する参照を渡す。失敗の後始末は、呼出側のInitがFinalizeで行う。
  // 戻り値: 登録に成功したらtrue。失敗した場合は、SessionDamageFlowが、ログへ記録する。
  [[nodiscard]] bool LinkSessionDamage();

  //========= 更新の補助関数=========
  // F2の確認、F1のCapture切替、F4の最初の部屋からの再開を処理する。再開では、報酬選択とショップも解除する。
  // 戻り値: F2が押された場合はtrue。呼出側は、後続の更新を行わず戻る。
  [[nodiscard]] bool UpdateSessionInput();
  // 敵の怯み・転倒・敵どうしの押し離し・部屋の進行・出口の開閉を、Captureに関係なく更新する。
  // worldDeltaTime: スローを反映した経過時間。単位は秒。ヒットストップ中と、報酬選択中・ショップが開いている間は0。
  void UpdateWorldAndRoom(float worldDeltaTime);
  // 回復アイテムの間隔・Collision可視化の表示時間（Debug構成だけ）・命中表示・反動のずれ・演出の粒を、Captureに関係なく更新する。
  // deltaTime: 実時間の経過時間。単位は秒。表示用と反動の時間に使う。報酬選択中とショップが開いている間は0。
  // gameplayDeltaTime: ヒットストップを反映した経過時間。単位は秒。回復アイテムの間隔に使う。
  void UpdateTimers(float deltaTime,float gameplayDeltaTime);
  // 視点・プレイヤーの動作・出口の通過・殴打でのリロードのキャンセル・視野角を更新する。Capture中だけ呼ぶ。
  // deltaTime: 実時間の経過時間。単位は秒。視野角の補間に使う。
  // gameplayDeltaTime: ヒットストップを反映した経過時間。単位は秒。プレイヤーの動作に使う。
  void UpdatePlayer(float deltaTime,float gameplayDeltaTime);
  // プレイヤーの戦闘・射撃・敵の行動と弾を更新し、発射と撃破の演出を出し、Collision可視化の視線のRay（Debug構成だけ）を更新する。Capture中だけ呼ぶ。
  // gameplayDeltaTime: ヒットストップを反映した経過時間。単位は秒。プレイヤーの戦闘と射撃に使う。
  // worldDeltaTime: スローを反映した経過時間。単位は秒。敵の行動と弾に使う。
  void UpdateCombat(float gameplayDeltaTime,float worldDeltaTime);
  // 現在の部屋とウェーブの敵をEnemyControllerへ生成させ、成功した場合は、スライディングの転倒記録を初期化して、進行管理へ生成完了を通知する。
  // 生成の成否に関係なく、敵の枠ごとの生死の記録を、生成後の状態へ揃える。置き換えられた敵を、倒された敵として扱わないため。
  // 戻り値: 登録に成功したらtrue。失敗した場合はEnemyManagerが空にし、進行管理には通知しない。
  [[nodiscard]] bool TrySpawnCurrentWave();
#ifdef _DEBUG // Debug構成だけで使う、F11の操作。
  // デバッグ用に、現在のウェーブの生きている敵を全て倒し、敵の予告・弾・範囲の予告を消す。次の更新の全滅判定で、次のウェーブまたは出口の開放へ進む。
  void SkipCurrentWave();
#endif // _DEBUG
  // 出口の通過を判定し、次の部屋へ進んだ場合だけ、プレイヤーを開始位置へ戻す。
  void UpdateExitPass();

  //========= 描画の補助関数=========
  // 現在の値（HP・弾薬・通貨・報酬選択・ショップの状態など）を集めて、画像のHUDの描画をGameRendererへ求める。
  void DrawHUD();

  //========= System参照=========
  // 操作入力とCapture設定に使用する非所有参照。
  InputSystem& m_inputSystem;
  // Resource初期化と描画に使用する非所有参照。
  GraphicsSystem& m_graphicsSystem;
  // Init成功後のGame用BGM再生に使用する非所有参照。
  AudioSystem& m_audioSystem;

  //========= 所有状態=========
  // プレイヤー・HP・回復アイテム・カメラ・近接攻撃と接触と回復・射撃・視野角を所有する。ヒットストップは、TimeScaleControllerへ求める。
  PlayerSuite m_player{};
  // 現在のウェーブの敵・敵の弾・範囲の予告・敵ごとの攻撃予告・ボスの行動を所有し、更新と描画を行う。Finalizeで、登録先のCollisionWorldと共有Rendererより先に解除する。
  EnemyController m_enemyController{};
  // ヒットストップとスローの残り時間を持ち、更新ごとに、プレイヤー側と、敵・判定側の経過時間を求める。
  TimeScaleController m_timeScale{};
#ifdef _DEBUG // Debug構成だけで使う、デバッグ操作とデバッグUI。
  // デバッグ操作・デバッグUIの情報の組立を担当する。ゲームの状態は、参照を通じてだけ変更する。
  GameDebugController m_debugController{};
#endif // _DEBUG
  // 共有Renderer・床と壁・出口・CollisionWorld・部屋の進行を所有する。敵の生成と全滅判定は、GameSessionが仲介する。
  StageController m_stage{};
  // 通貨の所持額・部屋のクリア後の報酬選択と特殊強化の取得数・敵の撃破報酬の検出を担当する。選択中は、時間とプレイヤーの操作を止める。
  EconomyController m_economy{};
  // 武器の所持・強化・持ち替えと、武器と弾薬の購入・売却・強化の画面を担当する。画面は、報酬選択の後に開き、開いている間は、時間とプレイヤーの操作を止める。
  ShopFlow m_shopFlow{};
  // 報酬選択とショップへの、入力の受渡しと、Captureの切替を担当する。m_economyとm_shopFlowを借用するため、その後に宣言する。
  SessionEconomyFlow m_sessionEconomy{};
  // 3Dのワールド・画像のHUD・Collision可視化（Debug構成だけ）の描画を担当する。Collision可視化は、プレイヤー・デバッグが借用する。
  GameRenderer m_renderer{};
  // 1回のプレイの状態（プレイ中・死亡・クリア）と、終了後の待ち時間を担当する。終了した後は、世界の更新を止める。
  RunController m_runController{};
  // 被弾とジャスト回避の効果の反映を担当する。時間・演出・プレイヤー・報酬・デバッグを借用するため、それらの後に宣言する。
  SessionDamageFlow m_sessionDamage{};
};