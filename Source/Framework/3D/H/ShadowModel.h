#pragma once

// 静的モデル1つ分（STATIC_MODEL_DATA）を、材質ごとの部品として所有して描く。部品ごとに、頂点Buffer・Index Bufferと、拡散色・自発光色・拡散色の画像（SRV）を持つ。
// Shader・定数Buffer・Samplerは、ShadowLitPipelineを借りて使う。深度パスにも本描画にも、同じDrawで描ける。
// World行列・乗算色・自発光は、Drawのたびに引数で受け取る。同じモデルを、違う位置へ複数回描くことができる。
// 材質の自発光色（モデルのファイルのKe）は、画像を持たない材質だけ、部品の自発光として、いつも加える（モニターの画面など、材質で光る面を決められる）。Drawの引数で、光る面の色だけを、描くたびに変えられる。
// 描画先・Render Pass・Viewportは、呼出側が設定する。

//========= C++標準ライブラリ インクルード=========
#include <vector> // 部品を、可変長配列で保持する。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Device・Contextの型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/ShadowModelRenderer.h"
#include "Framework/3D/H/StaticModelData.h"
#include "Framework/Etc/H/MathTypes.h"

// 静的モデル1つ分のGPU Resourceを所有して描くクラス。
class ShadowModel final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、部品ごとのBufferと、材質ごとの画像を生成し、接地面（底面）のXZの範囲と、最も高い頂点の位置を求める。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // data: 変換するモデル。部品が1つ以上あること。呼出中だけ有効であればよい（Bufferへ複製する）。
  // 戻り値: 全ての部品のBufferを生成できたらtrue。失敗は、ログへ記録し、部分Resourceを解放してfalse。画像の生成に失敗した材質は、その材質の色だけで描き、全体の失敗にはしない。
  [[nodiscard]] bool Initialize(ID3D11Device* device,const STATIC_MODEL_DATA& data);
  // メンバーの所有参照を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 描画関数=========
  // 全ての部品を描く。部品ごとに、材質の拡散色をparams.colorへ掛け、画像の有無に合わせて画像の使用を決める。
  // 自発光: params.emissiveStrengthが0以下なら、各部品は、材質の自発光色を使う。0より大きければ、材質に自発光色がある部品（光る面）だけ、params.emissiveColor × params.emissiveStrengthに置き換える（他の部品は、発光なし）。
  // 未初期化なら、何もしない。PipelineのBegin系で、Shader・定数Bufferを設定済みであること。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。
  // params: World行列・乗算色・UV倍率・自発光。useTextureは、部品の材質で決めるため、使用しない。
  void Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_DRAW_PARAMS& params) const;

  //========= 接地面の確認関数=========
  // 変換行列で置いた時の、接地面（底面に近い頂点の範囲）の4つの角が、指定の範囲の内側に入るために必要な、XZ方向の移動量を返す。机の上に置く時、接地面が天板の外へ出ないようにするために使う。
  // 範囲の外へはみ出していなければ、(0,0)。両端がはみ出す場合は、最小の側を優先する。
  // world: モデルの空間からワールドへの変換行列。
  // limitMinimum: ワールドでの範囲の最小の角。X=x、Y=z。
  // limitMaximum: ワールドでの範囲の最大の角。X=x、Y=z。
  // 戻り値: ワールドで加える移動量。X=x、Y=z。
  [[nodiscard]] XMFLOAT2 CalculateFootprintShift(const XMMATRIX& world,const XMFLOAT2& limitMinimum,const XMFLOAT2& limitMaximum) const;

  //========= Getter関数=========
  // 描画できる部品があるかを返す。
  [[nodiscard]] bool IsValid() const { return !m_parts.empty(); }
  // モデルの空間での、境界の箱の最小の角を返す。縮尺・置く高さの計算に使う。
  [[nodiscard]] const XMFLOAT3& GetBoundsMin() const { return m_boundsMin; }
  // モデルの空間での、境界の箱の最大の角を返す。
  [[nodiscard]] const XMFLOAT3& GetBoundsMax() const { return m_boundsMax; }
  // モデルの空間での、最も高い（Yが最大の）頂点の位置を返す。デスクライトの頭の位置を推定する起点に使う。
  [[nodiscard]] const XMFLOAT3& GetTopPoint() const { return m_topPoint; }

private:
  //========= 部品=========
  // 描画する部品1つ。メッシュのBufferと、材質の色・自発光・画像の有無を持つ。
  struct DRAW_PART
  {
    // 部品のBufferと、画像（SRV）を持つRenderer。
    ShadowModelRenderer renderer{};
    // 材質の拡散色。Drawで、params.colorへ掛ける。
    XMFLOAT4 color{1.0f,1.0f,1.0f,1.0f};
    // 材質の自発光色。画像を持たない材質だけ、モデルのファイルの値。既定は黒（発光なし）。
    XMFLOAT3 emissive{};
    // 光る面か。材質の自発光色が、黒でない場合だけ、true。Drawの引数で、色を置き換える対象になる。
    bool isEmissive{};
    // 画像を使うか。画像のSRVを生成できた場合だけ、true。
    bool hasTexture{};
  };

  //========= 部品関連=========
  // 描画する全ての部品。
  std::vector<DRAW_PART> m_parts{};

  //========= 境界の箱=========
  // 境界の箱の最小の角。
  XMFLOAT3 m_boundsMin{};
  // 境界の箱の最大の角。
  XMFLOAT3 m_boundsMax{};

  //========= 接地面・最上点=========
  // 接地面のXZの最小の角。
  XMFLOAT2 m_footprintMin{};
  // 接地面のXZの最大の角。
  XMFLOAT2 m_footprintMax{};
  // 最も高い頂点の位置。
  XMFLOAT3 m_topPoint{};
};