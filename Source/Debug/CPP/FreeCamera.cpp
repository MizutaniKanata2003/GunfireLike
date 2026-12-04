#include "../H/FreeCamera.h"

// マウス差分を視線角度へ変換し、キー入力から位置を移動して、方向ベクトルと左手系View行列を計算する。
// FPSCameraと同じ回転符号・Pitch制限・LookToLH生成を使い、移動だけを自由飛行にする。

//========= Windows インクルード=========
#include <windows.h> // ConsumeMouseDeltaが返すPOINTを受け取り、VK_SHIFTの仮想キーコードをIsKeyPressedへ渡す。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::clampでPitchを上下限内に収める。
#include <cmath> // std::sin・std::cosで前方向と右方向を求め、std::sqrtで移動方向の長さを求める。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"
#include "Framework/Input/H/InputSystem.h"

// 視線の上下回転の制限と、移動の倍率をまとめる。
namespace
{
  //========= Pitch制限定数=========
  // 上下に許可する角度の絶対値。FPSCameraと同じ89度を使い、視線が真上・真下で反転することを避ける。
  constexpr float ns_MAX_PITCH_DEGREES = 89.0f;
  // 保持角度がラジアンのため、上限を度から変換した値。
  constexpr float ns_MAX_PITCH_RADIANS = XMConvertToRadians(ns_MAX_PITCH_DEGREES);

  //========= 移動定数=========
  // 左Shiftを押している間に、移動速度へ掛ける倍率。単位なし。
  constexpr float ns_BOOST_MULTIPLIER = 4.0f;
  // 移動方向の長さが、この値以下なら、停止とみなして正規化しない。0除算を避ける。
  constexpr float ns_MIN_DIRECTION_LENGTH = 0.0001f;

  // 正のキーと負のキーの押下状態から、-1・0・+1の軸入力を返す。両方を押している場合は、打ち消し合って0になる。
  // input: キー状態の取得先。
  // positiveKey: 押すと+1になるキーの仮想キーコード。
  // negativeKey: 押すと-1になるキーの仮想キーコード。
  float GetKeyAxis(const InputSystem& input,unsigned char positiveKey,unsigned char negativeKey)
  {
    const float positive_value = input.IsKeyPressed(positiveKey) ? 1.0f : 0.0f; // 正のキーの押下を1へ変換する。
    const float negative_value = input.IsKeyPressed(negativeKey) ? 1.0f : 0.0f; // 負のキーの押下を1へ変換し、差し引く。
    return positive_value - negative_value;
  }
}

//========= 更新関数=========
// Capture中だけ、マウス差分で向きを変え、キー入力で位置を動かす。
void FreeCamera::Update(InputSystem& input,float deltaTime)
{
  // Capture解除中は、向きも位置も変えず、累積差分も消費しない。差分破棄やCapture切替はInputSystem側が担当する。
  if(!input.IsMouseCaptureEnabled())return;

  // 取得時に入力側の差分がクリアされるので、一度取得したPOINTを両軸へ使用する。deltaTimeは掛けない。
  const POINT mouse_delta = input.ConsumeMouseDelta();
  m_yaw += static_cast<float>(mouse_delta.x) * m_mouseSensitivity; // 右向きの正のX差分でYawを増やす。
  m_pitch -= static_cast<float>(mouse_delta.y) * m_mouseSensitivity; // 下向きの正のY差分でPitchを減らす。

  // Pitchだけを上下限へ収める。Yawの累積値や周期は変更しない。
  m_pitch = std::clamp(m_pitch,-ns_MAX_PITCH_RADIANS,ns_MAX_PITCH_RADIANS);

  // 向きを更新した後に、同じ向きを使って位置を移動する。
  UpdatePosition(input,deltaTime);
}

// キー入力を前後・左右・上下の軸入力へ変換し、方向を正規化して、速度と経過時間を掛けた量だけ位置を動かす。
void FreeCamera::UpdatePosition(const InputSystem& input,float deltaTime)
{
  // 経過時間と速度が正でなければ、移動量が0以下になるため、位置を変えず戻る。
  if(deltaTime <= 0.0f || m_moveSpeed <= 0.0f)return;

  // W/Sを前後、D/Aを左右、E/Qを上下の軸入力へ変換する。各値は-1・0・+1。
  const float forward_axis = GetKeyAxis(input,'W','S');
  const float right_axis = GetKeyAxis(input,'D','A');
  const float up_axis = GetKeyAxis(input,'E','Q');

  // 視線方向・水平右方向・ワールド上方向を、軸入力の重みで合成し、移動方向（正規化前）を求める。
  const XMFLOAT3 forward = GetForward();
  const XMFLOAT3 right = GetRight();
  XMFLOAT3 direction{forward.x * forward_axis + right.x * right_axis,
    forward.y * forward_axis + up_axis,
    forward.z * forward_axis + right.z * right_axis};

  // 方向の長さを求める。
  const float direction_length = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);

  // 方向の長さが十分に小さい場合は、入力なしとして戻る。長さ0のベクトルは正規化しない。
  if(direction_length <= ns_MIN_DIRECTION_LENGTH)return;

  // 長さで割って単位方向にし、斜め移動でも速さが一定になるようにする。
  direction.x /= direction_length;
  direction.y /= direction_length;
  direction.z /= direction_length;

  // 左Shiftを押している間だけ、速度へ倍率を掛け、今回の移動距離を求めて位置へ加える。
  const float boost = input.IsKeyPressed(VK_SHIFT) ? ns_BOOST_MULTIPLIER : 1.0f;
  const float move_distance = m_moveSpeed * boost * deltaTime;
  m_position.x += direction.x * move_distance;
  m_position.y += direction.y * move_distance;
  m_position.z += direction.z * move_distance;
}

//========= Setter関数=========
// 向きを設定し、Pitchを上下限へ収める。
void FreeCamera::SetRotation(float yawRadians,float pitchRadians)
{
  m_yaw = yawRadians;
  m_pitch = std::clamp(pitchRadians,-ns_MAX_PITCH_RADIANS,ns_MAX_PITCH_RADIANS);
}

//========= Getter関数=========
// 保持角度から、位置を加えない前方向ベクトルを生成する。
XMFLOAT3 FreeCamera::GetForward() const
{
  // Pitchが上下へ傾くほど水平成分を縮め、Yへsin(Pitch)を使う。角度はラジアンで解釈する。
  const float cos_pitch = std::cos(m_pitch);
  return
  {
    std::sin(m_yaw) * cos_pitch, // X: Yawの左右成分へ水平面への投影倍率を掛ける。
    std::sin(m_pitch), // Y: Pitchの正値は上向き、負値は下向きの成分になる。
    std::cos(m_yaw) * cos_pitch // Z: Yaw=0かつPitch=0で+Zを向く。
  };
}

// Yawだけから、水平面上の単位右方向を求める。
XMFLOAT3 FreeCamera::GetRight() const
{
  // ワールド上方向(0,1,0)と前方向の外積を水平へ投影し、正規化した結果と同じ値になる。FPSCameraと同じ左右の符号。
  return
  {
    std::cos(m_yaw), // X: Yaw=0で+X（右）。
    0.0f, // Y: 水平移動のため、上下成分は持たない。
    -std::sin(m_yaw) // Z: Yawが増えて右を向くと、右方向は-Z側へ回る。
  };
}

// 現在の位置と向きから、World座標をCameraのView座標へ変換する行列を返す。
XMMATRIX FreeCamera::GetViewMatrix() const
{
  // LookToは注視点ではなく方向を受け取るため、位置を足さずGetForwardの結果をそのまま読み込む。
  const XMVECTOR position_vector = XMLoadFloat3(&m_position); // 視点のワールド座標を演算用型へ読み込む。
  const XMFLOAT3 forward = GetForward(); // YawとPitchを反映した前方向を求める。
  const XMVECTOR forward_vector = XMLoadFloat3(&forward); // 同じ前方向を行列生成へ渡せる型へ変換する。
  const XMVECTOR up_vector = XMVectorSet(0.0f,1.0f,0.0f,0.0f); // ワールド上方向を使い、Roll回転は加えない。
  return XMMatrixLookToLH(position_vector,forward_vector,up_vector);
}