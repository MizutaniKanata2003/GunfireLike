#pragma once

// OBJ・FBXなどのファイルを、Assimpで読み込み、静的モデルのCPU側のデータ（STATIC_MODEL_DATA）へ変換するクラス。
// 読み込むのは、メッシュ（位置・法線・UV）、材質の色（拡散色・自発光）、拡散色の画像（ファイルに埋め込まれたもの、または、ファイルの外のもの）。ボーン・アニメーションは扱わない。
// ノードの階層は、頂点へ反映して消す。座標系は、左手系へ変換する。GPU Buffer・画像の読込・描画は担当しない。Assimpのヘッダーは、実装側だけが使う。状態を持たない。

//========= C++標準ライブラリ インクルード=========
#include <string> // std::wstringで、ファイルのパスを受け取る。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticModelData.h"

// ファイルから静的モデルを読み込むクラス。
class StaticModelLoader final
{
public:
  //========= 読込関数=========
  // ファイルを読み込み、材質ごとの部品・材質・境界の箱へ変換する。成功した場合は、概要（頂点数・部品数・境界の箱の大きさなど）を、Infoのログへ出す。
  // filePath: モデルのファイルのパス。相対パスは、プロセスの作業ディレクトリ基準。参照は保持しない。
  // outModel: 読み込んだデータの出力先。呼出前の内容は、捨てる。失敗した場合は、空にする。
  // 戻り値: 読み込めて、描画できる部品が1つ以上あればtrue。失敗の理由（ファイルがない・形式が不正・描画できる部品がない）は、Errorのログへ記録する。
  [[nodiscard]] bool Load(const std::wstring& filePath,STATIC_MODEL_DATA& outModel) const;
};