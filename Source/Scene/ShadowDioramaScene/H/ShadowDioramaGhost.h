#pragma once

// 影だけの人影（本体は見えず、影だけが映る人の形の板）を所有して、深度パスだけで描く。
// 人の形の板は、机の手前の床の上に、動かずに立ち、ゆっくり、わずかに揺れる（左右への傾きと、向きの揺れ）。光ごとの深度パスに描くため、光の当たる床や机へ、人の形の影が、わずかに揺れて落ちる。通常の描画（本描画）には描かないため、板自体は画面に出ない。
// 板は、厚みのない、両面の三角形で作る。深度パスのCullの設定（前面・背面）に関わらず、影を落とす。
// 揺れは、経過時間だけで決める。光・影のResource・Render Passは、呼出側が設定する。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Device・Contextの型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/ShadowModelRenderer.h"

// 影だけの人影を描くクラス。
class ShadowDioramaGhost final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、人の形の板のBufferを生成する。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // 戻り値: 生成できたらtrue。失敗は、ログへ記録してfalse。失敗した場合、DrawDepthは何もしない。
  [[nodiscard]] bool Initialize(ID3D11Device* device);
  // メンバーの所有参照を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 描画関数=========
  // 人の形の板を、決まった位置に、経過時間から求めた揺れを加えて描く。深度パスの中で、全モデルを描いた後に呼ぶこと。本描画では呼ばない。未初期化なら、何もしない。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。深度パスの設定済みであること。
  // seconds: Sceneの経過時間。単位は秒。揺れの基準。
  void DrawDepth(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,float seconds) const;

private:
  //========= メッシュ関連=========
  // 人の形の板（頭・胴・腕2本・脚2本）のBufferを持つRenderer。モデルの空間は、足元が原点で、高さ約1.7、正面が+Z側。
  ShadowModelRenderer m_renderer{};
};