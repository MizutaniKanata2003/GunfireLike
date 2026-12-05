#include "../H/ShadowLight.h"

// 影を落とすSpot光の設定の補正と、光から見たView行列・Projection行列の生成、Shaderへ転送する定数の生成を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::clampで円錐の角度を範囲内に収め、std::maxで近Clip距離と射程の下限を保つ。
#include <cmath> // std::sqrtで向きの長さを求め、std::cosで円錐の角度をcosineへ変換し、std::fabsで向きのY成分の大きさを調べる。

// 設定の補正範囲と、上方向の選択に使う数値をまとめる。
namespace
{
  //========= 円錐の角度の範囲=========
  // 円錐の外側の半角の下限。単位は度。0度では視野角が0になり、投影行列を作れない。
  constexpr float ns_MIN_OUTER_CONE_DEGREES = 1.0f;
  // 円錐の外側の半角の上限。単位は度。90度に近いと視野角が180度に近づき、透視投影が破綻するため、85度で止める。
  constexpr float ns_MAX_OUTER_CONE_DEGREES = 85.0f;

  //========= 距離の下限=========
  // 近Clip距離の下限。単位はワールド距離。
  constexpr float ns_MIN_NEAR_PLANE = 0.01f;
  // 射程が、近Clip距離より最低限大きくなければならない差。単位はワールド距離。
  constexpr float ns_MIN_RANGE_MARGIN = 0.1f;

  //========= 向きの補正=========
  // 向きの長さが、この値以下なら、向きがないとみなす。0除算を避け、真下へ置き換える。
  constexpr float ns_MIN_DIRECTION_LENGTH = 0.0001f;
  // 向きのY成分の大きさがこの値以上なら、真上または真下を向いているとみなす。上方向がYだと、View行列が作れなくなる。
  constexpr float ns_VERTICAL_THRESHOLD = 0.99f;

  // 向きを単位ベクトルへ正規化する。長さが十分でなければ、真下(0,-1,0)を返す。
  // direction: 正規化前の向き。
  XMFLOAT3 NormalizeDirection(const XMFLOAT3& direction)
  {
    // 向きの長さを求める。
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);

    // 長さが0に近い場合は、向きを決められないため、真下へ置き換える。
    if(length <= ns_MIN_DIRECTION_LENGTH)return XMFLOAT3{0.0f,-1.0f,0.0f};

    // 長さで割り、単位ベクトルにする。
    return XMFLOAT3{direction.x / length,direction.y / length,direction.z / length};
  }
}

//========= 設定関数=========
// 設定を補正して保持する。
void ShadowLight::SetSettings(const SHADOW_LIGHT_SETTINGS& settings)
{
  // まず全体をコピーし、範囲に依存する値だけを補正する。
  m_settings = settings;
  m_settings.direction = NormalizeDirection(settings.direction);

  // 円錐の外側を範囲内へ収め、内側は、外側以下へ揃える。内側が負の場合は0にする。
  m_settings.outerConeDegrees = std::clamp(settings.outerConeDegrees,ns_MIN_OUTER_CONE_DEGREES,ns_MAX_OUTER_CONE_DEGREES);
  m_settings.innerConeDegrees = std::clamp(settings.innerConeDegrees,0.0f,m_settings.outerConeDegrees);

  // 近Clip距離を下限以上にし、射程は、近Clip距離より大きい値へ揃える。
  m_settings.nearPlane = std::max(settings.nearPlane,ns_MIN_NEAR_PLANE);
  m_settings.range = std::max(settings.range,m_settings.nearPlane + ns_MIN_RANGE_MARGIN);
}

//========= Getter関数=========
// 光の位置から向きの方向を見る左手系View行列を作る。
XMMATRIX ShadowLight::GetViewMatrix() const
{
  // 真上・真下に近い向きでは、ワールド上方向(0,1,0)と平行になりView行列が作れない。その場合は、上方向を+Zへ替える。
  const bool is_vertical = std::fabs(m_settings.direction.y) >= ns_VERTICAL_THRESHOLD;
  const XMVECTOR up_vector = is_vertical ? XMVectorSet(0.0f,0.0f,1.0f,0.0f) : XMVectorSet(0.0f,1.0f,0.0f,0.0f);

  // 光の位置と向きを演算用型へ読み込み、LookToLHで、位置から向きの方向を見るView行列にする。
  const XMVECTOR position_vector = XMLoadFloat3(&m_settings.position);
  const XMVECTOR direction_vector = XMLoadFloat3(&m_settings.direction);
  return XMMatrixLookToLH(position_vector,direction_vector,up_vector);
}

// 円錐の外側の角度を覆う、正方形の透視投影行列を作る。
XMMATRIX ShadowLight::GetProjectionMatrix() const
{
  // 外側の半角の2倍が、円錐全体を覆う視野角。ラジアンへ変換して使う。縦横比1で、シャドウマップの正方形に合わせる。
  const float field_of_view = XMConvertToRadians(m_settings.outerConeDegrees) * 2.0f;
  return XMMatrixPerspectiveFovLH(field_of_view,1.0f,m_settings.nearPlane,m_settings.range);
}

// View行列とProjection行列を、行ベクトルの順（view*projection）で合成する。
XMMATRIX ShadowLight::GetViewProjectionMatrix() const
{
  return XMMatrixMultiply(GetViewMatrix(),GetProjectionMatrix());
}

//========= 転送データ生成関数=========
// 光1灯分の転送データを作る。
SHADOW_LIGHT_CONSTANTS ShadowLight::MakeConstants(float depthBias,float shadowTexelSize,bool isShadowEnabled) const
{
  SHADOW_LIGHT_CONSTANTS constants{};

  // 行列は、HLSLの列優先の格納に合わせて転置してから保存する。
  XMStoreFloat4x4(&constants.lightViewProjectionMatrix,XMMatrixTranspose(GetViewProjectionMatrix()));

  // 位置・射程・向き・色・強さは、補正済みの設定をそのまま転送する。
  constants.position = m_settings.position;
  constants.range = m_settings.range;
  constants.direction = m_settings.direction;
  constants.color = m_settings.color;
  constants.intensity = m_settings.intensity;

  // 円錐の内外の角度は、Shaderで角度計算をしなくて済むよう、cosineへ変換する。内側ほどcosineが大きい。
  constants.innerConeCos = std::cos(XMConvertToRadians(m_settings.innerConeDegrees));
  constants.outerConeCos = std::cos(XMConvertToRadians(m_settings.outerConeDegrees));

  // 影の判定に使う値と、影の有効フラグ（HLSLのuintに合わせて0または1）を設定する。
  constants.depthBias = depthBias;
  constants.shadowTexelSize = shadowTexelSize;
  constants.isShadowEnabled = isShadowEnabled ? 1u : 0u;
  return constants;
}