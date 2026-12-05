#include "../H/ResultScene.h"

// 決定（ボタンのクリックまたはEnter）による、TitleSceneへの遷移予約を実装する。リザルトのメニュー画面の構成は、ResultScene.hに定義する。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/TitleScene/H/TitleScene.h"

//========= 基底へ与える関数=========
// 決定された時に、TitleSceneへの遷移を予約する。
void ResultScene::RequestNextScene()
{
  GetSceneManager().RequestSceneChange<TitleScene>();
}