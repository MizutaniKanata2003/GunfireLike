#pragma once

// Assimpでモデルを読み込む3つのローダー（StaticModelLoader・SkinnedModelLoader・SkinnedAnimationLoader）が、共通で使う補助関数をまとめる。
// 文字列の変換（UTF-8とワイド文字）、Assimpによるファイルの読込、材質の画像（拡散色の画像のパス・モデルに埋め込まれた画像・モデルの外のファイル）の取り出しを担当する。
// 頂点・ボーン・アニメーションの変換は担当しない。各ローダーが行う。

//========= C++標準ライブラリ インクルード=========
#include <cstdint> // std::uint8_tで、画像のファイルの中身を、バイト列として返す。
#include <filesystem> // std::filesystem::pathで、モデルのパスを受け取る。
#include <string> // std::stringとstd::wstringで、パスと名前を受け渡す。
#include <vector> // std::vectorで、画像のファイルの中身を返す。

//========= 外部ライブラリ インクルード=========
#include <assimp/Importer.hpp> // Assimp::Importerを、読込の引数に使う。
#include <assimp/material.h> // aiMaterialとaiStringを、材質の画像の取得に使う。
#include <assimp/scene.h> // aiSceneを、読込の結果と、埋め込まれた画像の取得元に使う。

// Assimpで読み込むローダーの共通の補助関数をまとめる。
namespace ASSIMP_SUPPORT
{
  //========= 文字列の変換関数=========
  // ワイド文字列を、UTF-8の文字列へ変換する。Assimpが、UTF-8のパスを受け取るため。
  // text: 変換する文字列。
  // 戻り値: UTF-8の文字列。空の文字列なら、空。
  [[nodiscard]] std::string ToUtf8(const std::wstring& text);
  // UTF-8の文字列を、ワイド文字列へ変換する。Assimpの文字列を、ログへ出すため。
  // text: 変換する文字列。
  // 戻り値: ワイド文字列。空の文字列なら、空。
  [[nodiscard]] std::wstring ToWide(const std::string& text);

  //========= 読込関数=========
  // Assimpでファイルを読み込み、シーンを返す。軸の補助ノード（Pivot）は、保持しない。保持しないと、アニメーションを1つのノードにまとめられ、階層が単純になる。
  // 読み込めない場合、または根のノードがない場合は、失敗のログへ、メッセージ・パス・Assimpのエラー文字列を出す。
  // importer: 読込の結果（シーン）を所有する読込器。戻り値のシーンは、この読込器が生きている間だけ有効。
  // filePath: 読み込むファイルのパス。
  // importFlags: 読込後に行う処理（aiProcessの組合せ）。
  // failureMessage: 失敗のログの先頭に付ける文字列。「〜の読込に失敗しました: 」の形で、パスの直前まで含める。静的な文字列であること。
  // 戻り値: 読み込んだシーン。失敗した場合は、nullptr。
  [[nodiscard]] const aiScene* ReadScene(Assimp::Importer& importer,const std::wstring& filePath,unsigned int importFlags,const wchar_t* failureMessage);

  //========= 材質の画像の関数=========
  // 材質の拡散色の画像のパスを、取り出す。拡散色（Diffuse）がなければ、基本色（Base Color）を試す。
  // material: 取り出し元の材質。
  // outPath: 画像のパスの出力先。
  // 戻り値: 画像のパスが見つかったらtrue。
  [[nodiscard]] bool FindDiffuseTexturePath(const aiMaterial& material,aiString& outPath);
  // 材質の画像の中身を、返す。モデルに埋め込まれた画像を先に探し、なければ、モデルの外のファイルを探す。
  // モデルに書かれたパスは、作った人のPCのパスのため使わず、最後のファイル名だけで探す。探す場所は、モデルのフォルダー、その中のTexturesフォルダー、モデルのフォルダーの親の中のTexturesフォルダーの順。
  // scene: 埋め込まれた画像の取得元。
  // modelFilePath: モデルのパス。モデルの外の画像を探す起点。
  // texturePath: モデルに書かれた画像のパス。
  // 戻り値: 画像のファイルの中身。見つからなければ空。
  [[nodiscard]] std::vector<std::uint8_t> LoadMaterialImage(const aiScene& scene,const std::filesystem::path& modelFilePath,const std::string& texturePath);
}
