#pragma once

// 影のジオラマの、静的モデルのファイル・置き方（倍率・向き・机の上の位置）と、そこから決まる光の位置・向きを、まとめて決める。
// 机・モニター2つ・キーボード・マウス・PC・ライトを、実寸の2倍の大きさで、奥の壁へ背面を付けた机の上と横へ置く。机の上のモデルは、接地面が天板の内側に入るよう寄せる。
// 光は、デスクライトの頭の位置から机の上へ向ける光と、モニターの画面から手前へ向ける淡い光（モニターごとに1灯）を求める。
// 値を計算して返すだけで、描画・Resourceの生成・光の適用は担当しない。状態を持たない。

//========= C++標準ライブラリ インクルード=========
#include <array> // 読み込んだモデルと、置いた変換行列を、固定長の配列で受け渡す。
#include <cstddef> // std::size_tで、モデルの数・番号を表す。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowModel.h"
#include "Framework/DirectX/H/ShadowLight.h"
#include "Framework/Etc/H/MathTypes.h"

// 影のジオラマの、静的モデルの置き方と光の位置を決めるクラス。
class ShadowDioramaLayout final
{
public:
  //========= 定数=========
  // 読み込む静的モデルの数。机・モニター・キーボード・マウス・PC・ライトの6つ。
  static constexpr std::size_t ns_MODEL_COUNT = 6;
  // 置く静的モデルの数。モニターを2回置くため、モデルの数より1つ多い。置く順は、机・モニター2つ・キーボード・マウス・PC・ライト。
  static constexpr std::size_t ns_PLACEMENT_COUNT = 7;

  //========= 型=========
  // 読み込んだ静的モデルの配列。
  using MODEL_ARRAY = std::array<ShadowModel,ns_MODEL_COUNT>;
  // 置く静的モデルごとの、モデルの空間からワールドへの変換行列の配列。置く順。
  using WORLD_ARRAY = std::array<XMFLOAT4X4,ns_PLACEMENT_COUNT>;

  //========= Getter関数=========
  // 静的モデルのファイルのパスを返す。作業ディレクトリ基準。
  // modelIndex: モデルの番号。0〜ns_MODEL_COUNT-1。範囲外の場合は、空の文字列を返す。
  [[nodiscard]] static const wchar_t* GetModelPath(std::size_t modelIndex);
  // 置く順の番号から、使うモデルの番号を返す。
  // placementIndex: 置く順の番号。0〜ns_PLACEMENT_COUNT-1。範囲外の場合は、0を返す。
  [[nodiscard]] static std::size_t GetPlacementModelIndex(std::size_t placementIndex);

  //========= 配置の計算関数=========
  // 読み込めたモデルの変換行列を、置く順に求める。机は、背面が奥の壁へ付く位置。机の上のモデルは、天板の高さへ置き、接地面を天板の内側へ寄せる。読み込めなかったモデルの変換行列は、変更しない。
  // models: 読み込んだ静的モデル。
  // worlds: 変換行列の出力先。
  // lampTarget: デスクライトの光を向ける、ワールドの位置の出力先。天板の上の、キーボードとモニターの間あたり。
  static void CalculateWorlds(const MODEL_ARRAY& models,WORLD_ARRAY& worlds,XMFLOAT3& lampTarget);

  //========= 光の計算関数=========
  // デスクライトの光の、位置と向きを求める。位置は、ライトのモデルの最も高い頂点から、一定の割合だけ下げた位置（かさの縁より少し下）。向きは、頭から目標へ。
  // models: 読み込んだ静的モデル。
  // worlds: CalculateWorldsで求めた変換行列。
  // target: 光を向ける、ワールドの位置。
  // light: 光の設定。位置と向きだけを書き換え、他の値は、変更しない。
  // 戻り値: ライトを置けていて、求められたらtrue。置けていなければ、falseで、lightは変更しない。
  [[nodiscard]] static bool CalculateLampLight(const MODEL_ARRAY& models,const WORLD_ARRAY& worlds,const XMFLOAT3& target,SHADOW_LIGHT_SETTINGS& light);
  // モニターの画面から、手前へ向ける淡い光の設定を求める。位置は、画面の中央の手前、向きは、画面の向きを、少し下へ傾けた方向。色は、画面と同じ、青白い光。
  // models: 読み込んだ静的モデル。
  // worlds: CalculateWorldsで求めた変換行列。
  // monitorNumber: モニターの番号。0または1。
  // light: 光の設定の出力先。全ての値を書き換える。
  // 戻り値: モニターを置けていて、求められたらtrue。置けていなければ、falseで、lightは変更しない。
  [[nodiscard]] static bool CalculateMonitorLight(const MODEL_ARRAY& models,const WORLD_ARRAY& worlds,std::size_t monitorNumber,SHADOW_LIGHT_SETTINGS& light);

private:
  //========= 生成禁止関数=========
  // 静的な関数だけを使用するため、インスタンス生成を禁止する。
  ShadowDioramaLayout() = delete;
};
