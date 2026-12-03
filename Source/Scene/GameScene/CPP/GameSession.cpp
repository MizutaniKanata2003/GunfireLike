#include "../H/GameSession.h"

// 1回のプレイの初期化、入力に応じた状態更新、プレイの終了の判定、射撃・近接攻撃・回避・回復の更新、部屋のクリア後の報酬選択とショップへの入力の受渡し（SessionEconomyFlowへ任せる）、
// 被弾とジャスト回避の効果の反映（SessionDamageFlowへ任せる）、部屋ごとの敵と敵の弾と範囲の予告と出口、描画とデバッグUIの呼出し（Debug構成だけ）、Resource終了を実装する。

//========= Windows インクルード=========
#include <windows.h> // VK_F1・VK_F2・VK_F4・VK_LBUTTONの仮想キーコードで、Capture切替・タイトルへ戻る要求・再開・クリックを指定する。

//========= 外部ライブラリ インクルード=========
#include <DirectXMath.h>

//========= Framework インクルード=========
#include "Framework/Audio/H/AudioSystem.h"
#include "Framework/DirectX/H/GraphicsSystem.h"
#include "Framework/Etc/H/InitCheck.h"
#include "Framework/Etc/H/Logger.h"
#include "Framework/Etc/H/MathTypes.h"
#include "Framework/Input/H/InputSystem.h"

//========= Scene インクルード=========
#include "Scene/Common/Combat/H/CombatResolver.h"
#include "Scene/Common/Combat/H/CombatTable.h"
#include "Scene/GameScene/H/GameInputHelper.h"

// 投影面（Clip面）の距離をまとめる。戦闘の数値はCombatTableに、入力の補助はGameInputHelperにある。
namespace
{
  //========= Projection設定=========
  // View空間での近距離Clip面の距離。単位はワールド距離単位。これより近い物は描画されない。
  constexpr float ns_NEAR_CLIP = 0.1f;
  // View空間での遠距離Clip面の距離。単位はワールド距離単位。これより遠い物は描画されない。
  constexpr float ns_FAR_CLIP = 1000.0f;
}

//========= 生成関数=========
// 共有Systemを所有せず、使用する参照だけを登録する。
GameSession::GameSession(InputSystem& inputSystem,GraphicsSystem& graphicsSystem,AudioSystem& audioSystem)
  : m_inputSystem(inputSystem),m_graphicsSystem(graphicsSystem),m_audioSystem(audioSystem)
{}

//========= ライフサイクル関数=========
// GPU Resource生成の前に、操作と配置の初期状態を準備する。
void GameSession::Initialize()
{
  // プレイヤー側一式を既定へ戻し、カメラをプレイヤーの開始位置へ合わせる。
  m_player.Initialize();

  // 進行状態を第1部屋の第1ウェーブへ戻し、前回の生成失敗と、前回の生成ObjectとColliderを空にする。
  // Rendererの生成、表からのObject生成、出口と敵の配置はInitで行う。
  m_stage.Initialize();

  // 判定・時間・表示の状態を既定へ戻す。
#ifdef _DEBUG // Debug構成だけで使う、デバッグ操作の状態。
  m_debugController.Reset();
#endif // _DEBUG
  m_enemyController.ResetAttackState();
  m_timeScale.Reset();

  // 通貨・報酬選択・敵の生死の記録を初期状態へ戻す。前回のプレイの敵を、倒された敵として扱わない。
  m_economy.Initialize();

  // 武器の所持・強化・保存した弾薬を初期状態へ戻し、ショップを閉じる。プレイの状態も、プレイ中へ戻す。
  m_shopFlow.Initialize();
  m_runController.Initialize();
}

// 工程の、バーの進み具合への重みを返す。
float GameSession::GetInitStepWeight(int stepIndex)
{
  // Debugの実測で、銃のモデルの読込は4種で約10秒、敵のモデルの読込は見た目1つで約0.5秒だった。重みは、その時間に比例させている。バーの進み具合は、見た目を確認して調整する。
  constexpr float render_weight = 1.0f;
  constexpr float model_weight = 5.0f;
  constexpr float weapon_weight = 25.0f;
  constexpr float enemy_controller_weight = 0.2f;
  constexpr float player_weight = 0.5f;
  constexpr float wave_weight = 0.5f;

  // 工程の並びは、RunInitStepと同じ。描画、敵の見た目ごとの読込、銃の武器ごとの読込、敵の更新への参照の登録、プレイヤー側、第1ウェーブの順。
  const int model_count = static_cast<int>(ENEMY_MODEL::ns_APPEARANCE_COUNT);
  const int weapon_end = model_count + static_cast<int>(WEAPON_TABLE::ns_WEAPON_COUNT);
  // 各工程の番号の範囲を先頭から調べ、最初に当てはまった工程の重みを返す。
  if(stepIndex == 0)return render_weight;
  if(stepIndex <= model_count)return model_weight;
  if(stepIndex <= weapon_end)return weapon_weight;
  if(stepIndex == weapon_end + 1)return enemy_controller_weight;
  if(stepIndex == weapon_end + 2)return player_weight;
  if(stepIndex == weapon_end + 3)return wave_weight;
  // どの工程にも当てはまらない番号は、重み1として扱う。
  return 1.0f;
}

// 初期化の工程を、番号の順に1つ実行する。
bool GameSession::RunInitStep(int stepIndex)
{
  // 工程の並び: 描画Resource、敵の見た目ごとの読込、銃の武器ごとの読込、敵の更新への参照の登録、プレイヤー側とデバッグ、第1ウェーブ。順序は、後の対象が前の対象の参照を借用するため変えない。
  const int model_count = static_cast<int>(ENEMY_MODEL::ns_APPEARANCE_COUNT);
  const int weapon_end = model_count + static_cast<int>(WEAPON_TABLE::ns_WEAPON_COUNT);
  if(stepIndex == 0)return InitRenderResources();

  // 敵の見た目を1つ読み込む。読み込めなくても、ゲームは続ける。失敗した場合は、全て解放し、敵の更新の初期化（InitModelLibrary）が、もう一度、読み込みを試みる。
  if(stepIndex >= 1 && stepIndex <= model_count){
    EnemyModelLibrary& model_library = m_enemyController.GetModelLibrary();
    if(!model_library.LoadAppearanceStep(m_graphicsSystem,static_cast<std::size_t>(stepIndex - 1))){
      Logger::Write(e_LogLevel::e_WARNING,e_LogCategory::e_SCENE,L"GameSessionの敵のモデルの読込に失敗しました。Cubeで描画します。工程の番号: " + std::to_wstring(stepIndex));
      model_library.Uninit();
    }
    return true;
  }

  // 銃の武器を1種類読み込む。読み込めない武器は、描かないだけで、ゲームは続ける。失敗の理由は、WeaponViewと各Loaderがログへ記録する。
  if(stepIndex > model_count && stepIndex <= weapon_end){
    static_cast<void>(m_renderer.LoadWeaponStep(m_graphicsSystem,stepIndex - model_count - 1));
    return true;
  }

  if(stepIndex == weapon_end + 1)return InitEnemyController();
  if(stepIndex == weapon_end + 2)return InitPlayerAndDebug();
  if(stepIndex == weapon_end + 3)return TrySpawnCurrentWave();
  return false;
}

// 全ての工程が成功した後にだけ、ゲーム操作とBGMへ切り替える。
void GameSession::StartPlay()
{
  m_inputSystem.SetMouseCaptureEnabled(true);
  m_audioSystem.PlayGameBgm();
}

// F2・F1・F4の入力を先に処理し、操作可能な場合だけ視点・移動・戦闘を更新する。
GAME_SESSION_RESULT GameSession::Update(float deltaTime)
{
  // F2の確認・F1のCapture切替・F4の再開を先に処理する。F2が押された場合は、同じフレームの後続の更新を行わず、タイトルへ戻る要求を返す。
  if(UpdateSessionInput())return GAME_SESSION_RESULT::e_RETURN_TO_TITLE;

#ifdef _DEBUG // Debug構成だけで行う、デバッグ操作。
  // F3・F5・F6・F9・Insertのデバッグ操作を反映する。F11が押された場合は、現在のウェーブの敵を全て倒して、次のウェーブまたは出口の開放へ進める。
  // Capture解除中も操作できるよう、Captureの判定より前に処理する。
  if(m_debugController.UpdateCommands())SkipCurrentWave();
#endif // _DEBUG

  // 報酬選択中とショップが開いている間は、時間を進めない。
  // ヒットストップ・スロー・回復アイテムの間隔・表示の時間も、この更新では0を渡して、画面を閉じるまで止める。
  const float frame_delta_time = (m_economy.GetReward().IsSelecting() || m_shopFlow.IsOpen()) ? 0.0f : deltaTime;

  // ヒットストップとスローの残り時間を進め、プレイヤー側の時間と、敵・判定側の時間を求める。ヒットストップ中は、どちらも0になる。
  // スロー中は、敵・判定側の時間だけが遅くなる。プレイヤーと武器は、スローの影響を受けない。
  const TIME_SCALE_DELTAS time_deltas = m_timeScale.Advance(frame_delta_time);

  // 敵の怯みと転倒・部屋の進行・出口の開閉と、各種の残り時間を、Captureに関係なく進める。
  // その後、ここまでに倒された敵（デバッグ操作で倒した敵を含む）の撃破報酬を、通貨へ加える。
  UpdateWorldAndRoom(time_deltas.worldDeltaTime);
  UpdateTimers(frame_delta_time,time_deltas.gameplayDeltaTime);
  m_economy.UpdateKillRewards(m_enemyController.GetEnemyManager());

  // プレイの終了（プレイヤーの死亡・最終部屋のクリア）を判定する。部屋の進行（最終部屋の出口の開放）を反映した後に判定するため、ここで呼ぶ。終了した後は、実時間で待ち時間だけを数える。
  m_runController.Update(deltaTime,m_player.GetPlayerHealth().IsDead(),m_stage.GetRoomNumber(),m_stage.GetRoomController().GetPhase());

  // 終了した後は、報酬選択・ショップ・操作の更新を行わず、最後の画面のまま止める。最終部屋のクリアで、報酬選択やショップを開かないため、報酬選択の更新より前に戻る。
  if(!m_runController.IsPlaying()){
    // 待ち時間が過ぎるまでは、プレイを続けているものとして、画面を保つ。
    if(!m_runController.HasEndDelayElapsed())return GAME_SESSION_RESULT::e_CONTINUE;

    // 待ち時間が過ぎたら、死亡はやり直しを、クリアはクリア後の画面への遷移を、呼出側へ求める。
    return m_runController.GetState() == RUN_STATE::e_CLEARED ? GAME_SESSION_RESULT::e_CLEARED : GAME_SESSION_RESULT::e_RETRY;
  }

  // 部屋のクリアの結果を受けて、報酬選択へ入る・抜ける。抜けた更新で、続けてショップを開く。
  // ショップが開いている間は、購入・売却・強化・閉じる操作を処理する。どちらの入力の受渡しも、SessionEconomyFlowが行う。
  m_sessionEconomy.UpdateReward(m_stage.GetRoomController().GetPhase());
  m_sessionEconomy.UpdateShop();

  // マウスを解放している間と、報酬選択中・ショップが開いている間は、カメラ・移動・戦闘の操作更新をまとめて停止し、ここで戻る。
  if(!m_inputSystem.IsMouseCaptureEnabled() || m_economy.GetReward().IsSelecting() || m_shopFlow.IsOpen())return GAME_SESSION_RESULT::e_CONTINUE;

  // カードやボタンを選んだ直後は、選んだクリックや数字キーが、射撃や武器の持ち替えとして重ねて反応しないよう、ここで戻る。
  // 左クリックが離されたら、解除する。
  if(m_economy.GetReward().UpdateInputGuard(m_inputSystem.IsKeyPressed(VK_LBUTTON)))return GAME_SESSION_RESULT::e_CONTINUE;

  // 武器の持ち替えを、射撃の更新より先に処理する。持ち替えたフレームから、新しい武器で射撃する。
  // 視点とプレイヤーを先に更新し、その結果の位置と動作の状態を使って、戦闘・射撃・敵の行動を更新する。
  // 射撃・近接攻撃で倒された敵の撃破報酬は、次の更新を待たず、ここで通貨へ加える。
  m_shopFlow.UpdateWeaponSwitch(GAME_INPUT_HELPER::FindTriggeredNumberKey(m_inputSystem,WEAPON_TABLE::ns_WEAPON_COUNT));
  UpdatePlayer(deltaTime,time_deltas.gameplayDeltaTime);
  UpdateCombat(time_deltas.gameplayDeltaTime,time_deltas.worldDeltaTime);
  m_economy.UpdateKillRewards(m_enemyController.GetEnemyManager());
  return GAME_SESSION_RESULT::e_CONTINUE;
}

// 現在の描画先サイズと視点から3D描画とHUDを行い、Debug構成では、操作状態をデバッグUIへ表示する。
void GameSession::Draw()
{
  // 描画先の現在サイズをpixel単位で取得する。
  const unsigned int render_width = m_graphicsSystem.GetRenderWidth();
  const unsigned int render_height = m_graphicsSystem.GetRenderHeight();
  // 最小化中などで幅または高さが0なら、アスペクト比の除算と描画を行わず戻る。
  if(render_width == 0 || render_height == 0)return;

  // 現在サイズの比率で左手系の透視投影行列を作り、カメラからView行列を取得する。視野角は動作の状態を反映した現在値を使う。
  // 投影行列の生成関数と角度変換は、MathTypes.hのusing宣言により修飾なしで呼ぶ。
  const float aspect_ratio = static_cast<float>(render_width) / static_cast<float>(render_height);
  const XMMATRIX projection_matrix = XMMatrixPerspectiveFovLH(XMConvertToRadians(m_player.GetFovDegrees()),aspect_ratio,ns_NEAR_CLIP,ns_FAR_CLIP);
  const XMMATRIX view_matrix = m_player.GetCamera().GetViewMatrix();

  // 3D・画像のHUDの順に描画する。
  m_renderer.DrawWorld(m_graphicsSystem,view_matrix,projection_matrix);
  DrawHud();

#ifdef _DEBUG // Debug構成だけで出す、デバッグUI。
  // 最後に、デバッグUIを描画する。デバッグUIはゲームの状態を変更しない。
  m_debugController.DrawUi(m_stage.HasWaveSpawnFailed());
#endif // _DEBUG
}

// 所有する敵・敵の弾・範囲の予告・プレイヤー側・ステージ・描画を終了する。
void GameSession::Finalize()
{
  // 遷移先のInit後に呼ばれても、遷移先が設定したCaptureやBGMを上書きしない。
  // 各Controllerの参照を先に手放し、敵・敵の弾・範囲の予告は、Collisionと共有Rendererを借用しているため、ステージを解放する前に先に終了する。
#ifdef _DEBUG // Debug構成だけで使う、デバッグ操作の参照。
  m_debugController.Uninit();
#endif // _DEBUG
  m_sessionDamage.Unlink();
  m_sessionEconomy.Unlink();
  m_shopFlow.Unlink();
  m_player.Uninit();
  m_enemyController.Uninit();
  m_stage.Uninit();

  // HUDと線描画Rendererを解放する。
  m_renderer.Uninit();
}

//========= 初期化の補助関数=========
// ステージ・描画（HUDとCollision可視化）を初期化する。
bool GameSession::InitRenderResources()
{
  // 描画が借用する参照先を用意する。ステージ・敵・カメラは、このクラスが所有するため、Finalizeまで有効。
  GAME_RENDERER_LINKS renderer_links{};
  renderer_links.stage = &m_stage;
  renderer_links.enemyController = &m_enemyController;
  renderer_links.camera = &m_player.GetCamera();
  renderer_links.shotController = &m_player.GetShotController();

  // 2つの初期化を、この順に実行する。最初に失敗した対象のメッセージだけをログへ記録し、後続は実行せずfalseを返す。
  // 後始末は、呼出側のInitがFinalizeで行う。共有Renderer・床と壁・出口の失敗のログはStageControllerが、描画の失敗のログはGameRendererが記録する。
  return m_stage.Init(m_graphicsSystem) && m_renderer.Initialize(m_graphicsSystem,renderer_links);
}

// 敵の更新へ、使用する参照と通知先を渡す。
bool GameSession::InitEnemyController()
{
  // 敵の更新に使う参照と、攻撃イベントの通知先（被弾・スロー・記録の反映）を用意する。
  ENEMY_CONTROLLER_LINKS enemy_links{};
  enemy_links.modelRegistry = &m_stage.GetModelRegistry();
  enemy_links.collisionWorld = &m_stage.GetCollisionWorld();
  enemy_links.graphicsSystem = &m_graphicsSystem;
  enemy_links.playerController = &m_player.GetPlayerController();
  enemy_links.playerHealth = &m_player.GetPlayerHealth();
  enemy_links.onAttackEvent = [this](const ENEMY_ATTACK_EVENT& attackEvent){m_sessionDamage.ApplyEnemyAttackEvent(attackEvent); };

  // 敵の弾と範囲の予告のCube Rendererを借用する。借用できなければ、敵の更新の登録は失敗する。
  return InitCheck::Succeeded(m_enemyController.Initialize(enemy_links),e_LogCategory::e_SCENE,L"GameSessionの敵の更新の初期化に失敗しました。");
}

// プレイヤー側一式・ショップ・報酬とショップの入力の受渡し・被弾の反映・デバッグ操作へ、使用する参照と通知先を渡す。
bool GameSession::InitPlayerAndDebug()
{
  // プレイヤー側一式に使う参照と、ヒットストップの通知先を用意する。ヒットストップは、すでに残っている場合は長い方を使う。
  PLAYER_SUITE_LINKS player_links{};
  player_links.inputSystem = &m_inputSystem;
  player_links.collisionWorld = &m_stage.GetCollisionWorld();
  player_links.enemyManager = &m_enemyController.GetEnemyManager();
  player_links.onHitStopRequested = [this](float hitStopSeconds){m_timeScale.RequestHitStop(hitStopSeconds); };
#ifdef _DEBUG // Debug構成だけで使う、弾道の通知先。
  player_links.collisionDebugView = &m_renderer.GetCollisionDebugView();
#endif // _DEBUG

  // ショップが、支払いと反映に使う通貨と射撃を用意する。
  SHOP_FLOW_LINKS shop_links{};
  shop_links.wallet = &m_economy.GetWallet();
  shop_links.shotController = &m_player.GetShotController();

  // 報酬選択とショップへの入力の受渡しに使う、入力・描画基盤・通貨と報酬・ショップ・射撃・プレイヤーの戦闘を用意する。
  SESSION_ECONOMY_FLOW_LINKS economy_flow_links{};
  economy_flow_links.inputSystem = &m_inputSystem;
  economy_flow_links.graphicsSystem = &m_graphicsSystem;
  economy_flow_links.economyController = &m_economy;
  economy_flow_links.shopFlow = &m_shopFlow;
  economy_flow_links.shotController = &m_player.GetShotController();
  economy_flow_links.playerCombat = &m_player.GetPlayerCombat();

  // プレイヤー側一式、ショップ、報酬とショップの入力の受渡し、被弾の反映の順に登録する。最初に失敗した対象のメッセージだけをログへ記録し、後続は実行せずfalseを返す。
  // プレイヤー側一式の失敗のログは、PlayerSuiteが、ショップの失敗のログは、ShopFlowが、入力の受渡しの失敗のログは、SessionEconomyFlowが、被弾の反映の失敗のログは、SessionDamageFlowが記録する。
  bool is_initialized = m_player.Init(player_links) && m_shopFlow.Link(shop_links) && m_sessionEconomy.Link(economy_flow_links) && LinkSessionDamage();

#ifdef _DEBUG // Debug構成だけで行う、デバッグ操作の初期化。
  // デバッグ操作とデバッグUIに使う参照を用意する。ゲームの状態は、各クラスの公開関数を通じてだけ変更される。
  GAME_DEBUG_CONTROLLER_LINKS debug_links{};
  debug_links.inputSystem = &m_inputSystem;
  debug_links.collisionDebugView = &m_renderer.GetCollisionDebugView();
  debug_links.playerController = &m_player.GetPlayerController();
  debug_links.playerHealth = &m_player.GetPlayerHealth();
  debug_links.healItems = &m_player.GetHealItems();
  debug_links.playerCombat = &m_player.GetPlayerCombat();
  debug_links.roomController = &m_stage.GetRoomController();
  debug_links.enemyController = &m_enemyController;
  debug_links.shotController = &m_player.GetShotController();
  debug_links.timeScale = &m_timeScale;

  // 参照先の登録に失敗した場合は、デバッグ操作の登録が失敗する。
  is_initialized = is_initialized && InitCheck::Succeeded(m_debugController.Initialize(debug_links),e_LogCategory::e_SCENE,L"GameSessionのデバッグ操作の初期化に失敗しました。");
#endif // _DEBUG
  return is_initialized;
}

// 被弾とジャスト回避の効果の反映へ、使用する参照を渡す。
bool GameSession::LinkSessionDamage()
{
  // ジャスト回避のスロー・演出・回避反撃と、被弾の反応に使う、時間・演出・プレイヤー・射撃・報酬・デバッグ操作（Debug構成だけ）を用意する。
  // 参照先は、このクラスが所有するため、Finalizeまで有効。
  SESSION_DAMAGE_FLOW_LINKS damage_links{};
  damage_links.timeScale = &m_timeScale;
  damage_links.effectController = &m_renderer.GetEffectController();
  damage_links.playerController = &m_player.GetPlayerController();
  damage_links.playerCombat = &m_player.GetPlayerCombat();
  damage_links.shotController = &m_player.GetShotController();
  damage_links.economyController = &m_economy;
#ifdef _DEBUG // Debug構成だけで使う、判定結果の記録先。
  damage_links.debugController = &m_debugController;
#endif // _DEBUG
  return m_sessionDamage.Link(damage_links);
}

//========= 更新の補助関数=========
// F2の確認、F1のCapture切替、F4の最初の部屋からの再開を処理する。
bool GameSession::UpdateSessionInput()
{
  // F2が押された瞬間は、同じフレームのCapture切替や移動を行わず、呼出側へ戻るよう伝える。Scene遷移の予約は、呼出側が行う。
  if(m_inputSystem.IsKeyTriggered(VK_F2))return true;

  // F1が押された瞬間は、ゲーム操作とImGui操作に使うCapture状態を反転する。
  if(m_inputSystem.IsKeyTriggered(VK_F1))m_inputSystem.SetMouseCaptureEnabled(!m_inputSystem.IsMouseCaptureEnabled());

  // F4では最初の部屋から作り直す。旧ウェーブと、旧ウェーブの弾・範囲の予告は、同じ更新の生成処理で置き換わる。
  // 通貨・報酬の取得数・武器の所持と強化は、そのまま引き継ぐ。
  if(m_inputSystem.IsKeyTriggered(VK_F4)){
    m_stage.Restart();
    m_enemyController.ResetAttackState();
    m_player.GetPlayerCombat().ClearSlideKnockdownRecord();

    // 報酬選択かショップの最中に再開した場合は、解除したCaptureを戻して、選択と購入画面を終える。
    if(m_economy.GetReward().IsSelecting() || m_shopFlow.IsOpen())m_inputSystem.SetMouseCaptureEnabled(true);

    m_economy.ResetRewardSelection();
    m_shopFlow.Close();
  }
  return false;
}

// 敵の怯み・転倒・敵どうしの押し離し・部屋の進行・出口の開閉を、Captureに関係なく更新する。
void GameSession::UpdateWorldAndRoom(float worldDeltaTime)
{
  // 敵の怯み・転倒を、Captureに関係なく進める。続けて、重なった敵どうしを押し離す。
  m_enemyController.GetEnemyManager().Update(worldDeltaTime);
  m_enemyController.GetEnemyManager().SeparateEnemies(m_stage.GetCollisionWorld());

  // 生成待ちなら現在のウェーブを生成し、結果を記録する。失敗した場合は再試行せず、F4で最初からやり直すまで敵なしで待つ。
  if(m_stage.ShouldSpawnWave())m_stage.RecordSpawnResult(TrySpawnCurrentWave());

  // 敵の全滅の結果から、ウェーブまたは部屋を進め、出口を開閉する。
  m_stage.UpdateProgress(m_enemyController.GetEnemyManager().HasLivingEnemies());
}

// 回復アイテムの間隔・Collision可視化の表示時間（Debug構成だけ）・命中表示・反動のずれ・演出の粒と砂煙を、Captureに関係なく更新する。
void GameSession::UpdateTimers(float deltaTime,float gameplayDeltaTime)
{
  // プレイヤー側の回復アイテムの間隔・命中表示・反動のずれを進める。
  m_player.UpdateTimers(deltaTime,gameplayDeltaTime);
#ifdef _DEBUG // Debug構成だけで行う、Collision可視化の更新。
  // Collision可視化の表示用の残り時間は、実時間で進め、0未満にしない。
  m_renderer.GetCollisionDebugView().Update(deltaTime);
#endif // _DEBUG

  // 演出の粒の位置と残り時間を、実時間で進める。報酬選択中とショップが開いている間は、deltaTimeが0のため、止まる。
  m_renderer.GetEffectController().Update(deltaTime);

  // スライディング中だけ、砂煙を一定の間隔で出す。向きは、スライディングで固定した方向。deltaTimeが0の間は、間隔が進まない。
  const PlayerController& player_controller = m_player.GetPlayerController();
  const bool is_sliding = player_controller.GetActionState() == PLAYER_ACTION_STATE::e_SLIDE;
  m_renderer.GetEffectController().UpdateSlideDust(is_sliding,player_controller.GetPosition(),player_controller.GetFixedDirection(),deltaTime);
}

// 視点・プレイヤーの動作・出口の通過・殴打でのリロードのキャンセル・視野角を更新する。
void GameSession::UpdatePlayer(float deltaTime,float gameplayDeltaTime)
{
  // 視線とプレイヤーの動作と位置を更新する。ヒットストップ中も視線は動かせる。
  m_player.UpdateMovement(gameplayDeltaTime);

  // 移動後の位置で、出口の通過を判定する。通過した場合は、プレイヤーが開始位置へ戻るため、以降の更新は新しい位置から行う。
  UpdateExitPass();

  // 通過後の動作の状態を使って、殴打でのリロードのキャンセルと、視野角の補間を行う。
  m_player.UpdateView(deltaTime);
}

// プレイヤーの戦闘・射撃・敵の行動と弾を更新し、発射と撃破の演出を出し、Collision可視化の視線のRay（Debug構成だけ）を更新する。
void GameSession::UpdateCombat(float gameplayDeltaTime,float worldDeltaTime)
{
  // 近接攻撃・接触・回復・射撃を、この順に更新する。
  m_player.UpdateCombat(gameplayDeltaTime);

  // 発射があった場合だけ、その結果から、マズルフラッシュと命中の火花を出す。マズルフラッシュは、装備中の武器の銃口の位置へ出す。結果は、取り出すと捨てられ、同じ発射の演出を二度出さない。
  WEAPON_UPDATE_RESULT shot_result{};
  if(m_player.GetShotController().TryTakeShotResult(shot_result))m_renderer.GetEffectController().SpawnShotEffects(shot_result,m_renderer.GetMuzzleOffset());

  // 射撃・近接攻撃で倒された敵の破片を出す。倒された敵が、次のウェーブの生成で入れ替わる前に出すため、ここで呼ぶ。
  m_renderer.GetEffectController().SpawnDefeatEffects(m_enemyController.GetEnemyManager());
  // 当フレームの回避・移動・敵への怯みを反映してから、敵の行動と、敵の弾の命中を判定する。
  m_enemyController.Update(worldDeltaTime);

#ifdef _DEBUG // Debug構成だけで行う、Collision可視化の視線のRayの更新。
  // 更新後のカメラから、Collision可視化の視線のRayを更新する。非表示の間は判定を行わない。
  m_renderer.GetCollisionDebugView().UpdateRay(m_player.GetCamera(),m_stage.GetCollisionWorld());
#endif // _DEBUG
}

// 現在の部屋とウェーブをEnemyControllerへ生成させ、成功した場合だけ転倒の記録と進行状態を新しい編成に合わせる。
bool GameSession::TrySpawnCurrentWave()
{
  // 生成を試みる。成功しても失敗しても、旧ウェーブの敵は、この中で解除される。
  const bool is_spawned = m_enemyController.TrySpawnWave(m_stage.GetRoomNumber(),m_stage.GetWaveNumber());

  // 敵の枠ごとの生死の記録を、生成後の状態へ揃える。解除された旧ウェーブの敵を、倒された敵として扱わず、撃破報酬を与えない。
  m_economy.SyncEnemyAliveFlags(m_enemyController.GetEnemyManager());

  // 登録に失敗した場合は、EnemyControllerが失敗を記録し、EnemyManagerが生成済みの枠を解除して空にする。
  // 進行管理へ生成完了を通知せず、失敗を返す。
  if(!is_spawned)return false;

  // 新しい敵がスライディングの転倒記録を引き継がないよう初期化し、全滅判定を開始する。
  m_player.GetPlayerCombat().ClearSlideKnockdownRecord();
  m_stage.NotifyWaveSpawned();
  return true;
}

#ifdef _DEBUG // Debug構成だけで使う、F11の操作。
// 生きている全ての敵を、残りHPと同じダメージで倒し、敵の予告・弾・範囲の予告を消す。
void GameSession::SkipCurrentWave()
{
  // 全枠を先頭から調べ、生きている敵だけを倒す。倒された敵のColliderは、ApplyDamageの中で解除される。
  for(Enemy& enemy : m_enemyController.GetEnemyManager().GetEnemies()){
    // 死亡中の敵は、倒す対象がないため次の枠へ進む。
    if(!enemy.IsAlive())continue;

    enemy.ApplyDamage(enemy.GetCurrentHP(),m_stage.GetCollisionWorld());
  }

  // 倒された敵の予告・飛行中の弾・範囲の予告を消す。全滅の判定は、次の更新で進行管理が行う。
  m_enemyController.ResetAttackState();
}
#endif // _DEBUG

// 出口を通過したプレイヤーを、次の部屋の開始位置へ移す。
void GameSession::UpdateExitPass()
{
  // 出口が閉じている、位置が通過範囲の外にある、または進行管理が通過を受理しなかった場合は、何もしない。
  // 最終部屋の通過後や、受理済みの重複した通知では受理されない。
  if(!m_stage.TryPassExit(m_player.GetPlayerController().GetPosition()))return;

  // 次の部屋へ進んだので、プレイヤーを開始位置へ戻し、カメラ位置を合わせる。出口は、次の更新の進行状態の同期で閉じる。
  m_player.ReturnToStart();
}

//========= 描画の補助関数=========
// 現在の値を集めて、画像のHUDの描画をGameRendererへ求める。
void GameSession::DrawHud()
{
  // 現在の値をHUDへ渡して描画する。弾薬とリロードの値は、射撃を担当するShotControllerの武器から読み取る。
  // ショップと武器の所持に関する項目は、ShopFlowが書き込む。
  const WeaponSystem& weapon = m_player.GetShotController().GetWeaponSystem();
  const RewardController& reward = m_economy.GetReward();
  GAME_HUD_STATE hud_state{};
  hud_state.vitals.currentHP = m_player.GetPlayerHealth().GetCurrentHP();
  hud_state.vitals.maxHP = m_player.GetPlayerHealth().GetMaxHP();
  hud_state.vitals.healItemCount = m_player.GetHealItems().GetCount();
  hud_state.ammo.magazineAmmo = weapon.GetMagazineAmmo();
  hud_state.ammo.magazineSize = weapon.GetMagazineSize();
  hud_state.ammo.reserveAmmo = weapon.GetReserveAmmo();
  hud_state.ammo.isReloading = weapon.IsReloading();
  hud_state.ammo.reloadProgress = weapon.GetReloadProgress();
  hud_state.isAiming = m_player.GetPlayerController().IsAiming();
  hud_state.isSliding = m_player.GetPlayerController().GetActionState() == PLAYER_ACTION_STATE::e_SLIDE;
  hud_state.currency = m_economy.GetWallet().GetBalance();
  hud_state.reward.isSelecting = reward.IsSelecting();
  hud_state.reward.hoveredIndex = reward.GetHoveredIndex();
  hud_state.reward.ownedCounts = reward.GetAcquiredCounts();
  m_shopFlow.FillHudState(hud_state);
  m_renderer.DrawHud(m_graphicsSystem,hud_state);
}