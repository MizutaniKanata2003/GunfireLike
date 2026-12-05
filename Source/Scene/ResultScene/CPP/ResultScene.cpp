#include "../H/ResultScene.h"

// リザルトのメニュー画面の構成と、ボタンのクリックまたはEnterによるTitleSceneへの遷移予約を実装する。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/Common/UI/H/UILayout.h"
#include "Scene/TitleScene/H/TitleScene.h"

// リザルトのメニュー画面の構成をまとめる。画像の配置は、TITLE_LAYOUTとRESULT_LAYOUTの表から読む。
namespace
{
  //========= メニュー画面の構成=========
  // リザルトの構成。Sceneの名前、背景（タイトルと同じ画像）・見出し・タイトルへ戻るボタンの画像、ボタンの下へ描く操作の案内の文字列を指定する。文字列は静的な文字列定数で、所有しない。
  // リザルト専用のBGMはないため、基底が再生するBGMは、タイトルのBGMになる。
  constexpr BUTTON_MENU_CONFIG ns_MENU_CONFIG{L"ResultScene",TITLE_LAYOUT::ns_BACKGROUND,RESULT_LAYOUT::ns_LOGO,RESULT_LAYOUT::ns_TITLE_BUTTON,
    RESULT_LAYOUT::ns_TITLE_BUTTON_HOVER_PATH,L"CLICK OR ENTER: BACK TO TITLE"};
}

//========= 基底へ与える関数=========
// リザルトの構成を返す。
const BUTTON_MENU_CONFIG& ResultScene::GetMenuConfig() const
{
  return ns_MENU_CONFIG;
}

// 決定された時に、TitleSceneへの遷移を予約する。
void ResultScene::RequestNextScene()
{
  GetSceneManager().RequestSceneChange<TitleScene>();
}