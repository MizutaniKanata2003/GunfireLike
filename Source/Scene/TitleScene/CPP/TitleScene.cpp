#include "../H/TitleScene.h"

// 開始ボタンのクリックまたはEnterによる、GameSceneへの遷移予約を実装する。タイトルのメニュー画面の構成は、TitleScene.hに定義する。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/GameScene/H/GameScene.h"

//========= 基底へ与える関数=========
// 開始が決定された時に、GameSceneへの遷移を予約する。
void TitleScene::RequestNextScene()
{
  GetSceneManager().RequestSceneChange<GameScene>();
}