#pragma once

// タイトルの画像（背景・ロゴ・開始ボタン）と操作の案内の構成を与え、開始ボタンのクリックまたはEnterによる決定に応じて、GameSceneへの遷移を予約する。
// ISceneの各関数・画像と文字の描画Resource・ボタンの判定・開始時の入力とBGMの設定は、基底のButtonMenuSceneとButtonMenuFlowが担当する。Scene切替とフェード進行はSceneManagerへ任せ、共有Systemは所有しない。

//========= Scene インクルード=========
#include "Scene/Common/UI/H/ButtonMenuScene.h"

// タイトルのSceneとして、タイトル画面の構成と、決定された時のGameSceneへの遷移の予約を与えるクラス。
class TitleScene final: public ButtonMenuScene
{
public:
  //========= 生成関数=========
  // 基底の生成関数を、そのまま使う。引数は、遷移の予約先・入力・描画・音声の非所有参照。Resource生成は行わない。
  using ButtonMenuScene::ButtonMenuScene;

private:
  //========= 基底へ与える関数=========
  // タイトルの構成を返す。Sceneの名前、背景・ロゴ・開始ボタンの画像、ボタンの下へ描く操作の案内の文字列を指定する。
  // 戻り値: 構成への参照。静的な定数で、Sceneより長く有効。
  [[nodiscard]] const BUTTON_MENU_CONFIG& GetMenuConfig() const override;
  // 決定された時に、GameSceneへの遷移を予約する。
  void RequestNextScene() override;
};