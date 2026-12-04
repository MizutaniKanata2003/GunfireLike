#include "../H/TitleScene.h"

// タイトルのメニュー画面の構成と、開始ボタンのクリックまたはEnterによるGameSceneへの遷移予約を実装する。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/Common/UI/H/UiLayout.h"
#include "Scene/GameScene/H/GameScene.h"

// タイトルのメニュー画面の構成をまとめる。画像の配置は、TITLE_LAYOUTの表から読む。
namespace
{
  //========= メニュー画面の構成=========
  // タイトルの構成。Sceneの名前、背景・ロゴ・開始ボタンの画像、ボタンの下へ描く操作の案内の文字列を指定する。文字列は静的な文字列定数で、所有しない。
  constexpr BUTTON_MENU_CONFIG ns_MENU_CONFIG{L"TitleScene",TITLE_LAYOUT::ns_BACKGROUND,TITLE_LAYOUT::ns_LOGO,TITLE_LAYOUT::ns_START_BUTTON,
    TITLE_LAYOUT::ns_START_BUTTON_HOVER_PATH,L"CLICK OR ENTER: START    ESC: QUIT"};
}

//========= 基底へ与える関数=========
// タイトルの構成を返す。
const BUTTON_MENU_CONFIG& TitleScene::GetMenuConfig() const
{
  return ns_MENU_CONFIG;
}

// 開始が決定された時に、GameSceneへの遷移を予約する。
void TitleScene::RequestNextScene()
{
  GetSceneManager().RequestSceneChange<GameScene>();
}