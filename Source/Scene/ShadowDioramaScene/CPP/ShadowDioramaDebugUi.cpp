#include "../H/ShadowDioramaDebugUi.h"

// 影のジオラマの調整用のImGuiウィンドウの表示と、調整値の編集と、部屋の光の状態の表示を実装する。値の適用は、呼出側が行う。

//========= 外部ライブラリ インクルード=========
#include "imgui.h"

// 入力欄の範囲と、ウィンドウの各区画の描画をまとめる。
namespace
{
  //========= 入力欄の範囲=========
  // 影のバイアスの上限。
  constexpr float ns_MAX_DEPTH_BIAS = 0.01f;
  // PCFの間隔の倍率の上限。
  constexpr float ns_MAX_PCF_SPREAD = 4.0f;
  // 円錐の半角の下限・上限。単位は度。ShadowLightの補正範囲と同じ。
  constexpr float ns_MIN_CONE_DEGREES = 1.0f;
  constexpr float ns_MAX_CONE_DEGREES = 85.0f;
  // 光の射程の上限と、光の強さの上限。
  constexpr float ns_MAX_RANGE = 60.0f;
  constexpr float ns_MAX_INTENSITY = 5.0f;
  // カメラの移動速度の下限・上限。
  constexpr float ns_MIN_CAMERA_SPEED = 1.0f;
  constexpr float ns_MAX_CAMERA_SPEED = 30.0f;
  // 位置・向きの入力欄を、ドラッグした時の、1pixelあたりの変化量。
  constexpr float ns_DRAG_SPEED = 0.05f;

  // 操作の案内と、カメラの位置・マウス操作の状態を表示する。
  // cameraPosition: 表示するカメラの位置。
  // isCaptureEnabled: マウス操作が有効か。
  void DrawStatus(const XMFLOAT3& cameraPosition,bool isCaptureEnabled)
  {
    ImGui::TextUnformatted("Mouse: Look / WASD: Move / Q,E: Down,Up / Shift: Boost");
    ImGui::TextUnformatted("Tab: Mouse capture ON/OFF (OFF to use this window) / F2: Title");
    ImGui::Text("Camera: %.2f, %.2f, %.2f   Capture: %s",cameraPosition.x,cameraPosition.y,cameraPosition.z,isCaptureEnabled ? "ON" : "OFF");
  }

  // 部屋の光の今の状態を表示する。種類（LED・常夜灯・夜空）と、ON/OFFを表示し、LEDの時だけ、明るさ（%）も表示する。表示だけで、編集はできない。
  // roomLight: 表示する、部屋の光の設定。
  void DrawRoomLightStatus(const ROOM_LIGHT_SETTINGS& roomLight)
  {
    ImGui::Separator();
    ImGui::TextUnformatted("Room light (R: ON/OFF, N: mode, B: LED brightness)");

    // 種類の名前を選んで表示する。LEDの時だけ、明るさを、百分率で表示する。
    const char* mode_name = "LED";
    if(roomLight.mode == e_ROOM_LIGHT_MODE::e_WARM){
      mode_name = "Night lamp (warm)";
    }
    else if(roomLight.mode == e_ROOM_LIGHT_MODE::e_NIGHT_SKY){
      mode_name = "Night sky";
    }
    ImGui::Text("Power: %s",roomLight.isOn ? "ON" : "OFF");
    ImGui::Text("Mode: %s",mode_name);
    if(roomLight.mode == e_ROOM_LIGHT_MODE::e_WHITE_LED){
      ImGui::Text("LED brightness: %d%%",roomLight.brightnessPercent);
    }
  }

  // 影の判定の調整値（有効・バイアス・PCFの間隔・前面Cull）を入力する。
  // settings: 編集する調整値。
  void DrawShadowControls(SHADOW_DEBUG_SETTINGS& settings)
  {
    ImGui::Separator();
    ImGui::TextUnformatted("Shadow");
    ImGui::Checkbox("Shadow enabled",&settings.isShadowEnabled);
    ImGui::SliderFloat("Depth bias",&settings.depthBias,0.0f,ns_MAX_DEPTH_BIAS,"%.5f");
    ImGui::SliderFloat("PCF spread",&settings.pcfSpread,0.0f,ns_MAX_PCF_SPREAD,"%.2f");
    ImGui::Checkbox("Cull front faces (depth pass)",&settings.isFrontFaceCull);
  }

  // 光0の位置・向き・円錐・射程・色・強さを入力する。
  // light: 編集する光の設定。
  void DrawLightControls(SHADOW_LIGHT_SETTINGS& light)
  {
    ImGui::Separator();
    ImGui::TextUnformatted("Light 0 (spot)");
    ImGui::DragFloat3("Position",&light.position.x,ns_DRAG_SPEED);
    ImGui::DragFloat3("Direction",&light.direction.x,ns_DRAG_SPEED);

    // 原点を向く向きへ、ワンボタンで揃える。位置の逆向きにする。
    if(ImGui::Button("Aim at origin")){
      light.direction = XMFLOAT3{-light.position.x,-light.position.y,-light.position.z};
    }
    ImGui::SliderFloat("Inner cone (deg)",&light.innerConeDegrees,ns_MIN_CONE_DEGREES,ns_MAX_CONE_DEGREES,"%.1f");
    ImGui::SliderFloat("Outer cone (deg)",&light.outerConeDegrees,ns_MIN_CONE_DEGREES,ns_MAX_CONE_DEGREES,"%.1f");
    ImGui::SliderFloat("Range",&light.range,light.nearPlane,ns_MAX_RANGE,"%.1f");
    ImGui::ColorEdit3("Light color",&light.color.x);
    ImGui::SliderFloat("Intensity",&light.intensity,0.0f,ns_MAX_INTENSITY,"%.2f");
  }
}

//========= 描画関数=========
// 調整用のウィンドウを開き、各区画を表示する。
void ShadowDioramaDebugUi::Draw(SHADOW_DEBUG_SETTINGS& settings,const XMFLOAT3& cameraPosition,bool isCaptureEnabled,const ROOM_LIGHT_SETTINGS& roomLight)
{
  ImGui::Begin("Shadow Diorama");
  DrawStatus(cameraPosition,isCaptureEnabled);
  DrawRoomLightStatus(roomLight);
  DrawShadowControls(settings);
  DrawLightControls(settings.light);

  // 環境光とカメラの移動速度を入力する。
  ImGui::Separator();
  ImGui::ColorEdit3("Ambient color",&settings.ambientColor.x);
  ImGui::SliderFloat("Camera speed",&settings.cameraMoveSpeed,ns_MIN_CAMERA_SPEED,ns_MAX_CAMERA_SPEED,"%.1f");
  ImGui::End();
}