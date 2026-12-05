#pragma once

// BackBufferの内側へ収まる最大の16:9の描画領域（位置と大きさ）を計算する。
// 3D・HUD・文字を描く領域の決定だけを担当する。Viewportの設定・黒帯の塗りつぶし・Resourceの所有は行わない。

// BackBufferの内側に収めた16:9の描画領域。左上のBackBuffer上の位置と大きさ。単位はpixel。
struct VIEWPORT_AREA
{
  // 領域の左端のX。
  unsigned int left{};
  // 領域の上端のY。
  unsigned int top{};
  // 領域の幅。計算結果は1以上。
  unsigned int width{};
  // 領域の高さ。計算結果は1以上。
  unsigned int height{};
};

// 16:9の描画領域を計算する。インスタンスは作らない。
class ViewportFit final
{
public:
  //========= 比率定数=========
  // 基準比率の横。16:9の16。
  static constexpr unsigned int m_ASPECT_WIDTH = 16;
  // 基準比率の縦。16:9の9。
  static constexpr unsigned int m_ASPECT_HEIGHT = 9;

  //========= 計算関数=========
  // BackBuffer全体へ収まる最大の16:9の領域を求め、余白を左右または上下へ均等に配る。端数は切り捨てる。
  // targetWidth: BackBufferの幅。単位はpixel。1以上であること。
  // targetHeight: BackBufferの高さ。単位はpixel。1以上であること。
  // 戻り値: 収まる最大の16:9の領域。幅と高さは1以上。
  [[nodiscard]] static VIEWPORT_AREA Calculate(unsigned int targetWidth,unsigned int targetHeight);

private:
  //========= 生成禁止関数=========
  // ViewportFitのインスタンス生成を禁止する。
  ViewportFit() = delete;
};