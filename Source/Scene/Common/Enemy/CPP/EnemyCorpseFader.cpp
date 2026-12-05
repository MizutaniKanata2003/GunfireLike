#include "../H/EnemyCorpseFader.h"

// 倒された敵の死体の、預かり・時間の進行・描画・解放を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::count_ifで、預かっている死体の数を数える。

//========= 預かり・解放関数=========
// 死体を1つ預かる。
bool EnemyCorpseFader::Add(const EnemyModelPlayback& playback,const ENEMY_PLAYBACK_STATE& state)
{
  // 生きている敵と、モデルで描けない（Cubeで描く）敵、すでに消えている死体は、預からない。
  if(state.isAlive || playback.IsCorpseGone(state))return false;

  // 最初の空きへ、コピーして預ける。空きがなければ、預からない。
  for(CORPSE& corpse : m_corpses){
    // 使用中の枠は、飛ばして、次の枠を調べる。
    if(corpse.isActive)continue;

    corpse.playback = playback;
    corpse.state = state;
    corpse.isActive = true;
    return true;
  }
  return false;
}

// 預かっている死体を、全て手放す。
void EnemyCorpseFader::Clear()
{
  // 全ての枠を、空きに戻す。
  for(CORPSE& corpse : m_corpses)corpse = CORPSE{};
}

//========= 更新・描画関数=========
// 死体の時間を進め、完全に消えたものを手放す。
void EnemyCorpseFader::Update(float deltaTime)
{
  // 時間が進まない（ヒットストップ中）場合は、何もしない。
  if(deltaTime <= 0.0f)return;

  // 預かっている死体の時間を、1つずつ進める。
  for(CORPSE& corpse : m_corpses){
    // 空きの枠は、進める対象がないため、飛ばす。
    if(!corpse.isActive)continue;

    // 死亡の動きの時刻を進める。
    corpse.playback.Update(corpse.state,deltaTime);

    // 保持と消えるまでの時間が過ぎたら、空きに戻す。
    if(corpse.playback.IsCorpseGone(corpse.state))corpse = CORPSE{};
  }
}

// 預かっている死体を、全て描く。
void EnemyCorpseFader::Draw(GraphicsSystem& graphicsSystem,const CAMERA_MATRICES& camera) const
{
  // 預かっている死体を、1つずつ描く。
  for(const CORPSE& corpse : m_corpses){
    // 空きの枠は、描く対象がないため、飛ばす。
    if(!corpse.isActive)continue;

    // 描けない場合（読込の解放後など）は、何も描かない。Cubeでは、描かない。
    static_cast<void>(corpse.playback.Draw(graphicsSystem,camera,corpse.state));
  }
}

//========= Getter関数=========
// 預かっている死体の数を返す。
std::size_t EnemyCorpseFader::GetCount() const
{
  // 使用中の枠の数を数える。
  return static_cast<std::size_t>(std::count_if(m_corpses.begin(),m_corpses.end(),[](const CORPSE& corpse){ return corpse.isActive; }));
}