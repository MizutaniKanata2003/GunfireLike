#pragma once

// クリア後のリザルトの画像（背景・見出し・タイトルへ戻るボタン）と操作の案内の構成を与え、ボタンのクリックまたはEnterによる決定に応じて、TitleSceneへの遷移を予約する。
// ISceneの各関数・画像と文字の描画Resource・ボタンの判定・開始時の入力とBGMの設定は、基底のButtonMenuSceneとButtonMenuFlowが担当する。Scene切替とフェード進行はSceneManagerへ任せ、共有Systemは所有しない。プレイの結果の数値は、表示しない。

//========= Scene インクルード=========
#include "Scene/Common/UI/H/ButtonMenuScene.h"
#include "Scene/Common/UI/H/UILayout.h" // 配置表（TITLE_LAYOUT・RESULT_LAYOUT）の背景・見出し・ボタンの画像を、構成へ指定する。

// リザルトのメニュー画面の構成をまとめる。画像の配置は、TITLE_LAYOUTとRESULT_LAYOUTの表から読む。
namespace RESULT_SCENE_CONFIG
{
  //========= メニュー画面の構成=========
  // リザルトの構成。Sceneの名前、背景（タイトルと同じ画像）・見出し・タイトルへ戻るボタンの画像、ボタンの下へ描く操作の案内の文字列を指定する。文字列は静的な文字列定数で、所有しない。
  // リザルト専用のBGMはないため、基底が再生するBGMは、タイトルのBGMになる。
  inline constexpr BUTTON_MENU_CONFIG ns_MENU_CONFIG{L"ResultScene",TITLE_LAYOUT::ns_BACKGROUND,RESULT_LAYOUT::ns_LOGO,RESULT_LAYOUT::ns_TITLE_BUTTON,
    RESULT_LAYOUT::ns_TITLE_BUTTON_HOVER_PATH,L"CLICK OR ENTER: BACK TO TITLE"};
}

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
  [[nodiscard]] const BUTTON_MENU_CONFIG& GetMenuConfig() const override { return RESULT_SCENE_CONFIG::ns_MENU_CONFIG; }
  // 決定された時に、TitleSceneへの遷移を予約する。
  void RequestNextScene() override;
};