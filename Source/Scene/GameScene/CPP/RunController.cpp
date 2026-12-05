#include "../H/RunController.h"

// プレイの開始・終了の判定と、終了後の待ち時間の進行を実装する。

//========= Framework インクルード=========
#include "Framework/Etc/H/Logger.h"

//========= Scene インクルード=========
#include "Scene/Common/Enemy/H/EnemyWaveTable.h" // 最終部屋の番号（部屋の数）を、編成表から読む。

//========= 初期化関数=========
// 新しいプレイを始める。プレイ中の状態にし、終了後の待ち時間を0へ戻す。
void RunController::Initialize()
{
  m_state = RUN_STATE::e_PLAYING;
  m_endElapsedSeconds = 0.0f;
}

//========= 更新関数=========
// プレイ中なら、死亡と最終部屋のクリアを判定し、終了した更新で状態を変える。終了した後は、待ち時間を進める。
void RunController::Update(float deltaTime,bool isPlayerDead,int roomNumber,ROOM_PHASE roomPhase)
{
  // 終了した後は、状態を変えず、待ち時間だけを進める。
  if(m_state != RUN_STATE::e_PLAYING){
    m_endElapsedSeconds += deltaTime;
    return;
  }

  // プレイヤーが死亡した場合は、死亡で終了する。同じ更新でクリアの条件を満たしていても、死亡を優先する。
  if(isPlayerDead){
    m_state = RUN_STATE::e_DEAD;
    Logger::Write(LOG_LEVEL::e_INFO,LOG_CATEGORY::e_SCENE,L"プレイヤーが死亡しました。");
    return;
  }

  // 最終部屋かと、部屋が片付いたか（出口が開いた、または通過済み）を調べる。
  const bool is_final_room = roomNumber == static_cast<int>(ENEMY_WAVE_TABLE::ns_ROOM_COUNT);
  const bool is_room_cleared = roomPhase == ROOM_PHASE::e_EXIT_OPEN || roomPhase == ROOM_PHASE::e_COMPLETE;

  // 最終部屋で、出口が開いた（ボスを倒した）か、通過済みの場合は、クリアで終了する。
  if(is_final_room && is_room_cleared){
    m_state = RUN_STATE::e_CLEARED;
    Logger::Write(LOG_LEVEL::e_INFO,LOG_CATEGORY::e_SCENE,L"最終部屋をクリアしました。");
  }
}
