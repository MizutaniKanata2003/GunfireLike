#include "../H/ButtonMenuScene.h"

// ボタン1つのメニュー画面のSceneの、初期化・更新・描画・終了を実装する。画面ごとの構成と遷移先は、派生Sceneが与える。

//========= 生成関数=========
// 共有SystemとManagerの所有権を受け取らず、各操作に使う参照だけを登録する。
ButtonMenuScene::ButtonMenuScene(SceneManager& sceneManager,InputSystem& inputSystem,GraphicsSystem& graphicsSystem,AudioSystem& audioSystem)
  : m_sceneManager(sceneManager),m_inputSystem(inputSystem),m_graphicsSystem(graphicsSystem),m_audioSystem(audioSystem)
{}

//========= Sceneライフサイクル関数=========
// Resource生成前に初期化すべき状態がないため、何もしない。
void ButtonMenuScene::Initialize()
{
  // Resource生成はInitで行う。
}

// メニュー画面の準備ができた場合だけ、メニュー用の共有System設定へ切り替える。
bool ButtonMenuScene::Init()
{
  // メニュー画面の初期化がfalseを返した場合は、部分Resourceを解放して管理側へ失敗を返す。失敗した対象のメッセージは、メニュー画面が記録する。
  // 成功した場合だけ、ButtonMenuFlowが、マウスキャプチャの解除とBGMの再生を行う。
  if(!m_menuFlow.Init(m_graphicsSystem,m_inputSystem,m_audioSystem,GetMenuConfig())){
    Finalize();
    return false;
  }
  return true;
}

// 入力による遷移予約だけを行い、その場でSceneを切り替えない。
void ButtonMenuScene::Update(float deltaTime)
{
  // メニュー画面に時間依存の更新はないため、共通インターフェースの引数を意図的に未使用とする。
  static_cast<void>(deltaTime);

  // ボタンのクリック、またはEnterが押されたフレームで遷移を予約し、フェードと実際の切替はSceneManagerへ任せる。
  if(m_menuFlow.Update(m_inputSystem,m_graphicsSystem))RequestNextScene();
}

// メニュー画面の描画を呼び出す。
void ButtonMenuScene::Draw()
{
  m_menuFlow.Draw(m_graphicsSystem);
}

// Sceneが所有するメニュー画面の描画Resourceだけを終了する。
void ButtonMenuScene::Finalize()
{
  // 遷移先が設定したCaptureやBGMを上書きしないよう、共有Systemの設定は変更しない。
  m_menuFlow.Uninit();
}
