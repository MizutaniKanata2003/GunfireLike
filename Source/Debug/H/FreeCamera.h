#pragma once

// 自由に飛び回るデバッグ用カメラの位置・Yaw・Pitchを保持し、マウスとキーで更新して、方向ベクトルと左手系View行列を生成する。
// 影のジオラマや、GunfireLikeのデバッグ表示で、ゲームの操作とは独立して視点を動かすために使う。
// 描画・衝突判定・ゲームの移動規則は担当しない。FpsCameraとは別のクラスで、FpsCameraの状態（反動など）には触れない。
// 操作は、マウスCaptureが有効な間だけ受け付ける。Captureの切替は、呼出側がInputSystemへ行う。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

//========= 前方宣言=========
class InputSystem;

// マウスで向きを変え、キーで空間を自由に移動するデバッグ用カメラ。
class FreeCamera final
{
public:
  //========= 更新関数=========
  // マウス差分で向きを更新し、キー入力で位置を移動する。Captureが無効の間は、向きも位置も変更しない。
  // 移動: W/Sで視線方向の前後、A/Dで左右、E/Qでワールドの上下。左Shiftを押している間は、速度が増える。
  // input: マウス差分とキー状態の取得先。ConsumeMouseDeltaで、取得先の差分をクリアする。
  // deltaTime: この更新で進める経過時間。単位は秒。移動量に掛ける。0以下なら、位置は変更しない。
  void Update(InputSystem& input,float deltaTime);

  //========= Getter関数=========
  // 保持するワールド座標への読み取り専用参照を返す。参照先の寿命はこのCameraの寿命まで。
  [[nodiscard]] const XMFLOAT3& GetPosition() const { return m_position; }
  // 水平方向の回転角をラジアンで返す。周期内へ折り返す処理は行わない。
  [[nodiscard]] float GetYaw() const { return m_yaw; }
  // 垂直方向の回転角をラジアンで返す。正値は上向きの視線に対応する。
  [[nodiscard]] float GetPitch() const { return m_pitch; }
  // YawとPitchから、単位前方向ベクトルを返す。全てが0なら+Z方向。
  [[nodiscard]] XMFLOAT3 GetForward() const;
  // 水平面上の単位右方向ベクトルを返す。Pitchには依存しない。
  [[nodiscard]] XMFLOAT3 GetRight() const;
  // 現在位置・前方向・ワールド上方向から、左手系View行列を返す。Roll回転は加えない。
  [[nodiscard]] XMMATRIX GetViewMatrix() const;

  //========= Setter関数=========
  // 位置をコピーする。向きの変更や、移動範囲の制限は行わない。
  // position: 設定するワールド座標。呼出後に引数への参照は保持しない。
  void SetPosition(const XMFLOAT3& position) { m_position = position; }
  // 向きを設定する。Pitchは、Updateと同じ上下限へ収める。位置は変更しない。
  // yawRadians: 水平方向の回転角。単位はラジアン。正は右向き。
  // pitchRadians: 垂直方向の回転角。単位はラジアン。正は上向き。
  void SetRotation(float yawRadians,float pitchRadians);
  // 通常の移動速度を設定する。Shiftによる増加は、この値へ倍率を掛けて行う。
  // moveSpeed: 1秒あたりに移動するワールド距離。0以下の値は、停止になる。
  void SetMoveSpeed(float moveSpeed) { m_moveSpeed = moveSpeed; }

private:
  //========= 補助関数=========
  // キー入力から移動方向と速度を求め、位置へ加える。方向は正規化し、斜め移動でも速さが変わらないようにする。
  // input: キー状態の取得先。状態は消費しない。
  // deltaTime: この更新で進める経過時間。単位は秒。
  void UpdatePosition(const InputSystem& input,float deltaTime);

  //========= カメラ操作設定=========
  // マウス差分1pixelに対する回転倍率。単位はラジアン/pixel。FpsCameraと同じ値にして、操作感をそろえる。
  float m_mouseSensitivity{0.0025f};
  // 通常の移動速度。単位は、1秒あたりのワールド距離。ワールド距離を、根拠なくメートルとは呼ばない。
  float m_moveSpeed{6.0f};

  //========= カメラTransform情報=========
  // カメラのワールド座標。既定値は、原点の上方で、少し後ろ。
  XMFLOAT3 m_position{0.0f,2.0f,-6.0f};
  // 水平方向の回転角。単位はラジアン。
  float m_yaw{};
  // 垂直方向の回転角。単位はラジアン。Updateで上下限へ収める。
  float m_pitch{};
};
