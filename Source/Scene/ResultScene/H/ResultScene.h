#pragma once

// クリア後のリザルトの画像（背景・見出し・タイトルへ戻るボタン）と操作の案内の構成を与え、ボタンのクリックまたはEnterによる決定に応じて、TitleSceneへの遷移を予約する。
// ISceneの各関数・画像と文字の描画Resource・ボタンの判定・開始時の入力とBGMの設定は、基底のButtonMenuSceneとButtonMenuFlowが担当する。Scene切替とフェード進行はSceneManagerへ任せ、共有Systemは所有しない。プレイの結果の数値は、表示しない。

//========= Scene インクルード=========
#include "Scene/Common/UI/H/ButtonMenuScene.h"

// リザルトのSceneとして、リザルト画面の構成と、決定された時のTitleSceneへの遷移の予約を与えるクラス。
class ResultScene final: public ButtonMenuScene
{
public:
  //========= 生成関数=========
  // 基底の生成関数を、そのまま使う。引数は、遷移の予約先・入力・描画・音声の非所有参照。Resource生成は行わない。
  using ButtonMenuScene::ButtonMenuScene;

private:
  //========= 基底へ与える関数=========
  // リザルトの構成を返す。Sceneの名前、背景（タイトルと同じ画像）・見出し・タイトルへ戻るボタンの画像、ボタンの下へ描く操作の案内の文字列を指定する。
  // 戻り値: 構成への参照。静的な定数で、Sceneより長く有効。
  [[nodiscard]] const BUTTON_MENU_CONFIG& GetMenuConfig() const override;
  // 決定された時に、TitleSceneへの遷移を予約する。
  void RequestNextScene() override;
};