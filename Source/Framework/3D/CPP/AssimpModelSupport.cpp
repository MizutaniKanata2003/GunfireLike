#include "../H/AssimpModelSupport.h"

// Assimpでモデルを読み込むローダーの、共通の補助関数を実装する。文字列の変換、Assimpによるファイルの読込、材質の画像の取り出しを行う。

//========= C++標準ライブラリ インクルード=========
#include <fstream> // std::ifstreamで、モデルの外にある画像のファイルを、バイト列として読む。
#include <iterator> // std::istreambuf_iteratorで、ファイルの中身を、バイト列へ読み込む。

//========= Windows インクルード=========
#include <windows.h> // WideCharToMultiByte・MultiByteToWideCharで、パスとログの文字列を、UTF-8とワイド文字の間で変換する。

//========= 外部ライブラリ インクルード=========
#include <assimp/config.h> // AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTSで、FBXの軸の補助ノードを保持しない設定にする。

//========= Framework インクルード=========
#include "Framework/Etc/H/Logger.h"

// 画像のファイルを探す補助関数と、探す場所の設定をまとめる。
namespace
{
  //========= 画像を探す設定=========
  // モデルの外の画像を探す時の、モデルと同じ階層にある、画像のフォルダーの名前。モデルのフォルダー、その中のこのフォルダー、モデルのフォルダーの親の中のこのフォルダーの順に探す。
  constexpr wchar_t ns_TEXTURE_FOLDER_NAME[] = L"Textures";

  //========= 画像の補助関数=========
  // パスの名前で、モデルに埋め込まれた画像を探し、ファイルの中身を、そのままコピーして返す。圧縮された形式（高さ0）だけ、対応する。なければ空。
  std::vector<std::uint8_t> ExtractEmbeddedImage(const aiScene& scene,const char* texturePath)
  {
    const aiTexture* texture = scene.GetEmbeddedTexture(texturePath);
    // 埋め込みがない場合、圧縮されていない形式の場合、中身がない場合は、空を返す。
    if(texture == nullptr || texture->mHeight != 0 || texture->pcData == nullptr)return std::vector<std::uint8_t>{};

    const std::uint8_t* head = reinterpret_cast<const std::uint8_t*>(texture->pcData);
    return std::vector<std::uint8_t>(head,head + texture->mWidth);
  }

  // ファイルの中身を、バイト列として読む。開けない場合は、空を返す。
  std::vector<std::uint8_t> ReadFileBytes(const std::filesystem::path& filePath)
  {
    std::ifstream stream(filePath,std::ios::binary);
    // 開けない場合は、空を返す。
    if(!stream)return std::vector<std::uint8_t>{};

    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>());
  }

  // モデルの外にある画像のファイルを探し、中身を返す。モデルに書かれたパスは、作った人のPCのパスのため使わず、最後のファイル名だけで探す。
  // modelFilePath: モデルのパス。
  // texturePath: モデルに書かれた画像のパス。
  // 戻り値: 画像のファイルの中身。見つからなければ空。
  std::vector<std::uint8_t> LoadExternalImage(const std::filesystem::path& modelFilePath,const std::string& texturePath)
  {
    // パスの区切り（/と\）の、最後より後ろを、ファイル名として取り出す。
    const std::size_t separator_position = texturePath.find_last_of("/\\");
    const std::string file_name_utf8 = separator_position == std::string::npos ? texturePath : texturePath.substr(separator_position + 1);
    const std::filesystem::path file_name{ASSIMP_SUPPORT::ToWide(file_name_utf8)};

    // 3つの場所を順に探し、最初に読めたものを返す。
    const std::filesystem::path model_directory = modelFilePath.parent_path();
    const std::filesystem::path candidates[]{model_directory / file_name,model_directory / ns_TEXTURE_FOLDER_NAME / file_name,
      model_directory.parent_path() / ns_TEXTURE_FOLDER_NAME / file_name};
    // 候補を順に読み、最初に読めたものを返す。
    for(const std::filesystem::path& candidate : candidates){
      std::vector<std::uint8_t> bytes = ReadFileBytes(candidate);
      // 読めた場合は、探すのをやめて、返す。
      if(!bytes.empty())return bytes;
    }
    return std::vector<std::uint8_t>{};
  }
}

namespace ASSIMP_SUPPORT
{
  //========= 文字列の変換関数=========
  // ワイド文字列を、UTF-8の文字列へ変換する。
  std::string ToUtf8(const std::wstring& text)
  {
    // 空の文字列は、変換せずに空を返す。
    if(text.empty())return std::string{};

    const int size = WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);
    std::string result(static_cast<std::size_t>(size),'\0');
    WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),result.data(),size,nullptr,nullptr);
    return result;
  }

  // UTF-8の文字列を、ワイド文字列へ変換する。
  std::wstring ToWide(const std::string& text)
  {
    // 空の文字列は、変換せずに空を返す。
    if(text.empty())return std::wstring{};

    const int size = MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0);
    std::wstring result(static_cast<std::size_t>(size),L'\0');
    MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),result.data(),size);
    return result;
  }

  //========= 読込関数=========
  // Assimpでファイルを読み込み、シーンを返す。
  const aiScene* ReadScene(Assimp::Importer& importer,const std::wstring& filePath,unsigned int importFlags,const wchar_t* failureMessage)
  {
    importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS,false);
    const aiScene* scene = importer.ReadFile(ToUtf8(filePath).c_str(),importFlags);

    // 読み込めない場合、または根のノードがない場合は、失敗をログへ記録して、nullptrを返す。
    if(scene == nullptr || scene->mRootNode == nullptr){
      Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,std::wstring{failureMessage} + filePath + L" | " + ToWide(importer.GetErrorString()));
      return nullptr;
    }
    return scene;
  }

  //========= 材質の画像の関数=========
  // 材質の拡散色の画像のパスを、取り出す。
  bool FindDiffuseTexturePath(const aiMaterial& material,aiString& outPath)
  {
    return material.GetTexture(aiTextureType_DIFFUSE,0,&outPath) == AI_SUCCESS || material.GetTexture(aiTextureType_BASE_COLOR,0,&outPath) == AI_SUCCESS;
  }

  // 材質の画像の中身を、返す。
  std::vector<std::uint8_t> LoadMaterialImage(const aiScene& scene,const std::filesystem::path& modelFilePath,const std::string& texturePath)
  {
    std::vector<std::uint8_t> image = ExtractEmbeddedImage(scene,texturePath.c_str());

    // 埋め込まれていない場合は、モデルの外のファイルを探す。見つからなければ、中身は空のまま。
    if(image.empty())image = LoadExternalImage(modelFilePath,texturePath);
    return image;
  }
}
