#pragma once

// ボタン1つのメニュー画面のSceneの共通部分を担当する。ISceneの各関数（Initialize・Init・Update・Draw・Finalize）の実装と、ButtonMenuFlowの所有を持つ。
// 画面ごとの違いは、画面の構成（GetMenuConfig）と、決定された時の遷移先の予約（RequestNextScene）の2つだけで、派生Sceneが与える。
// Scene切替とフェード進行はSceneManagerへ任せ、共有Systemは所有しない。TitleSceneとResultSceneが、基底として使う。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/IScene.h"
#include "Scene/Common/UI/H/ButtonMenuFlow.h"

//========= 前方宣言=========
class AudioSystem;
class GraphicsSystem;
class InputSystem;
class SceneManager;

// ボタン1つのメニュー画面のSceneとして、メニュー画面の流れ（ButtonMenuFlow）の呼出しと、決定に応じた遷移の予約を行う基底クラス。
class ButtonMenuScene : public IScene
{
public:
  //========= 生成関数=========
  // 使用するManagerとSystemへの非所有参照を登録する。Resource生成は行わない。派生Sceneは、継承した生成関数で受ける。
  // sceneManager: 遷移予約先。Sceneの使用期間中は有効であること。
  // inputSystem: カーソルとキー入力の取得先とマウスキャプチャ設定先。Sceneより長く生存すること。
  // graphicsSystem: 画像・文字描画の初期化・描画先サイズ取得・Render Pass設定先。Resource終了まで有効であること。
  // audioSystem: BGMの再生先。Sceneの使用期間中は有効であること。
  ButtonMenuScene(SceneManager& sceneManager,InputSystem& inputSystem,GraphicsSystem& graphicsSystem,AudioSystem& audioSystem);

  //========= Sceneライフサイクル関数=========
  // Resource生成前の初期状態を準備する。このクラスでは処理を行わない。
  void Initialize() override;
  // メニュー画面を初期化し、成功後にマウスキャプチャ解除とBGM再生を行う。
  // 画像の読込失敗は、その画像だけを描かず、全体の失敗にはしない。
  // 戻り値: メニュー画面の初期化成功ならtrue、失敗した場合はFinalize後にfalse。
  // 下位処理の例外は捕捉しない。
  bool Init() override;
  // 決定（ボタンのクリックまたはEnterのトリガー入力）に応じて、遷移の予約（RequestNextScene）を呼ぶ。
  // deltaTime: 経過時間。単位は秒。メニュー画面には時間経過による更新がないため使用しない。
  void Update(float deltaTime) override;
  // メニュー画面（背景・見出し・ボタンの画像と、操作の案内の文字）を描画する。描画先の幅または高さが0なら何もしない。
  void Draw() override;
  // メニュー画面の描画Resourceを解放する。繰り返し呼出可能。CaptureやBGMの設定は変更しない。
  void Finalize() override;

protected:
  //========= Getter関数=========
  // 遷移の予約先を返す。派生Sceneが、RequestNextSceneの中で、遷移先のSceneを予約するために使う。
  [[nodiscard]] SceneManager& GetSceneManager() const
  {
    return m_sceneManager;
  }

private:
  //========= 派生Sceneが与える関数=========
  // 画面の構成を返す。Sceneの名前・背景・見出し・ボタンの画像・操作の案内の文字列を指定する。Init中に呼ぶ。
  // 戻り値: 構成への参照。文字列は静的な文字列定数で、参照は、Sceneが存在する間は有効であること。
  [[nodiscard]] virtual const BUTTON_MENU_CONFIG& GetMenuConfig() const = 0;
  // 決定された時に、遷移先のSceneを、SceneManagerへ予約する。その場では、Sceneを切り替えない。
  virtual void RequestNextScene() = 0;

  //========= System・Scene参照=========
  // Scene遷移の予約先となる非所有参照。
  SceneManager& m_sceneManager;
  // 入力取得とCapture設定に使用する非所有参照。
  InputSystem& m_inputSystem;
  // 画像・文字の描画とRender Pass設定に使用する非所有参照。
  GraphicsSystem& m_graphicsSystem;
  // Init成功後のBGM再生に使用する非所有参照。
  AudioSystem& m_audioSystem;

  //========= Scene所有状態=========
  // 背景・見出し・ボタンの画像と、操作の案内の文字を描く、メニュー画面の流れ。Finalizeで明示的に解放する。
  ButtonMenuFlow m_menuFlow{};
};
