#include "../H/StaticModelLoader.h"

// 静的モデルの読込を実装する。Assimpの読込と、左手系への変換、ノードの変換の頂点への反映、部品・材質・境界の箱の取り出し、概要のログを行う。
// 厚みのない水平な部品（モデルの底面に置かれた、足元の板や床の目印）は、床と同じ高さで重なって、ちらつくため、描かずに除く。
// 材質の自発光色は、OBJ（mtlのKe）だけ読む。FBXは、書き出しの既定値（白など）が入りやすく、モデル全体が光ってしまうため、読まない。
// 画像のファイルを探す補助関数は、SkinnedModelLoader.cppと同じ作りになり、重複として検出されるが、例外とする（規約02の13.8）。
// 理由は、SkinnedModelLoader.cppが500行の上限に近く、共通化のために、既存の読込を変更すると、スキニングのモデル（敵・銃）の回帰を招くこと。共通化は、Framework整理（S22）で別に扱う。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::min・std::maxで、境界の箱を更新する。
#include <filesystem> // std::filesystem::pathで、モデルのあるフォルダーと、画像を探すフォルダーを組み立てる。
#include <fstream> // std::ifstreamで、モデルの外にある画像のファイルを、バイト列として読む。
#include <iterator> // std::istreambuf_iteratorで、ファイルの中身を、バイト列へ読み込む。
#include <limits> // std::numeric_limitsで、境界の箱の初期値を作る。
#include <utility> // std::moveで、部品を、出力へ移す。

//========= Windows インクルード=========
#include <windows.h> // WideCharToMultiByte・MultiByteToWideCharで、パスとログの文字列を、UTF-8とワイド文字の間で変換する。_wcsicmpで、拡張子を比べる。

//========= 外部ライブラリ インクルード=========
#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

//========= Framework インクルード=========
#include "Framework/Etc/H/Logger.h"

// 読込の設定と、読込の補助関数をまとめる。
namespace
{
  //========= 読込の設定=========
  // 読込後に行う処理。三角形化・同じ頂点の統合・法線の生成・ノードの変換の頂点への反映（階層を消し、材質ごとにメッシュを1つへまとめる）・左手系への変換（座標・UV・面の向き）。
  constexpr unsigned int ns_IMPORT_FLAGS = aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_GenSmoothNormals
    | aiProcess_PreTransformVertices | aiProcess_ConvertToLeftHanded;
  // モデルの外の画像を探す時の、モデルと同じ階層にある、画像のフォルダーの名前。モデルのフォルダー、その中のこのフォルダー、モデルのフォルダーの親の中のこのフォルダーの順に探す。
  constexpr wchar_t ns_TEXTURE_FOLDER_NAME[] = L"Textures";
  // 材質の自発光色を読まない、モデルのファイルの拡張子。
  constexpr wchar_t ns_FBX_EXTENSION[] = L".fbx";
  // 部品のY方向の厚みが、この値以下なら、厚みのない水平な部品として、描かずに除く。単位は、モデルの空間の長さ。
  constexpr float ns_FLAT_PART_THICKNESS = 0.0001f;
  // 境界の箱の初期値に使う、floatの最大値。
  constexpr float ns_FLOAT_MAX = std::numeric_limits<float>::max();

  //========= 文字列の補助関数=========
  // ワイド文字列を、UTF-8の文字列へ変換する。Assimpが、UTF-8のパスを受け取るため。
  std::string ToUtf8(const std::wstring& text)
  {
    if(text.empty())return std::string{};
    const int size = WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);
    std::string result(static_cast<std::size_t>(size),'\0');
    WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),result.data(),size,nullptr,nullptr);
    return result;
  }

  // UTF-8の文字列を、ワイド文字列へ変換する。Assimpの文字列を、ログへ出すため。
  std::wstring ToWide(const std::string& text)
  {
    if(text.empty())return std::wstring{};
    const int size = MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0);
    std::wstring result(static_cast<std::size_t>(size),L'\0');
    MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),result.data(),size);
    return result;
  }

  //========= 画像の補助関数=========
  // パスの名前で、モデルに埋め込まれた画像を探し、ファイルの中身を、そのままコピーして返す。圧縮された形式（高さ0）だけ、対応する。なければ空。
  std::vector<std::uint8_t> ExtractEmbeddedImage(const aiScene& scene,const char* texturePath)
  {
    const aiTexture* texture = scene.GetEmbeddedTexture(texturePath);
    if(texture == nullptr || texture->mHeight != 0 || texture->pcData == nullptr)return std::vector<std::uint8_t>{};

    const std::uint8_t* head = reinterpret_cast<const std::uint8_t*>(texture->pcData);
    return std::vector<std::uint8_t>(head,head + texture->mWidth);
  }

  // ファイルの中身を、バイト列として読む。開けない場合は、空を返す。
  std::vector<std::uint8_t> ReadFileBytes(const std::filesystem::path& filePath)
  {
    std::ifstream stream(filePath,std::ios::binary);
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
    const std::filesystem::path file_name{ToWide(file_name_utf8)};

    // 3つの場所を順に探し、最初に読めたものを返す。
    const std::filesystem::path model_directory = modelFilePath.parent_path();
    const std::filesystem::path candidates[]{model_directory / file_name,model_directory / ns_TEXTURE_FOLDER_NAME / file_name,
      model_directory.parent_path() / ns_TEXTURE_FOLDER_NAME / file_name};
    for(const std::filesystem::path& candidate : candidates){
      std::vector<std::uint8_t> bytes = ReadFileBytes(candidate);
      if(!bytes.empty())return bytes;
    }
    return std::vector<std::uint8_t>{};
  }

  //========= 材質の補助関数=========
  // 材質の拡散色の画像のパスを、取り出す。拡散色（Diffuse）がなければ、基本色（Base Color）を試す。
  // 戻り値: 画像のパスが見つかったらtrue。
  bool FindDiffuseTexturePath(const aiMaterial& material,aiString& outPath)
  {
    return material.GetTexture(aiTextureType_DIFFUSE,0,&outPath) == AI_SUCCESS || material.GetTexture(aiTextureType_BASE_COLOR,0,&outPath) == AI_SUCCESS;
  }

  // 1つの材質から、色と画像を取り出す。画像の中身が取り出せた場合は、拡散色を白にして、画像の色が暗くならないようにする。自発光色は、FBX以外だけ読む。
  // material: 取り出し元の材質。
  // modelFilePath: モデルのパス。モデルの外の画像を探す起点で、拡張子から、自発光色を読むかも決める。
  // scene: 埋め込まれた画像の取得先。
  STATIC_MODEL_MATERIAL ConvertMaterial(const aiMaterial& material,const std::filesystem::path& modelFilePath,const aiScene& scene)
  {
    // 拡散色を、取れたら入れる。取れなければ、既定値（白）のまま。
    STATIC_MODEL_MATERIAL result{};
    aiColor4D diffuse{};
    if(material.Get(AI_MATKEY_COLOR_DIFFUSE,diffuse) == AI_SUCCESS){
      result.diffuseColor = XMFLOAT4{diffuse.r,diffuse.g,diffuse.b,1.0f};
    }

    // 自発光色は、FBX以外だけ、取れたら入れる。FBXは、既定値が入りやすいため、黒（発光なし）のまま。
    aiColor3D emissive{};
    const bool is_fbx = _wcsicmp(modelFilePath.extension().c_str(),ns_FBX_EXTENSION) == 0;
    if(!is_fbx && material.Get(AI_MATKEY_COLOR_EMISSIVE,emissive) == AI_SUCCESS){
      result.emissiveColor = XMFLOAT3{emissive.r,emissive.g,emissive.b};
    }

    // 画像のパスがなければ、色だけを使う。
    aiString texture_path;
    if(!FindDiffuseTexturePath(material,texture_path))return result;

    // 画像は、埋め込みを先に探し、なければ、モデルの外のファイルを探す。取り出せたら、拡散色は白にする。
    result.diffuseTexturePath = texture_path.C_Str();
    result.diffuseImageData = ExtractEmbeddedImage(scene,texture_path.C_Str());
    if(result.diffuseImageData.empty()){
      result.diffuseImageData = LoadExternalImage(modelFilePath,result.diffuseTexturePath);
    }
    if(!result.diffuseImageData.empty()){
      result.diffuseColor = XMFLOAT4{1.0f,1.0f,1.0f,1.0f};
    }
    return result;
  }

  //========= メッシュの補助関数=========
  // 境界の箱を、1つの位置を含むように広げる。
  // position: 含める位置。
  // minimum: 更新する最小の角。
  // maximum: 更新する最大の角。
  void ExpandBounds(const XMFLOAT3& position,XMFLOAT3& minimum,XMFLOAT3& maximum)
  {
    minimum = XMFLOAT3{std::min(minimum.x,position.x),std::min(minimum.y,position.y),std::min(minimum.z,position.z)};
    maximum = XMFLOAT3{std::max(maximum.x,position.x),std::max(maximum.y,position.y),std::max(maximum.z,position.z)};
  }

  // 1つのメッシュを、部品として追加する。位置か面がないメッシュと、厚みのない水平な部品は、何も追加しない。追加した部品の分だけ、境界の箱を広げる。
  // mesh: 変換するメッシュ。
  // model: 部品の出力先。
  // minimum: 全体の境界の箱の最小の角の、更新先。
  // maximum: 全体の境界の箱の最大の角の、更新先。
  void AppendPart(const aiMesh& mesh,STATIC_MODEL_DATA& model,XMFLOAT3& minimum,XMFLOAT3& maximum)
  {
    if(!mesh.HasPositions() || !mesh.HasFaces())return;

    // 頂点を追加し、この部品だけの境界の箱を求める。法線とUVがない場合は、既定値のままにする。
    STATIC_MODEL_PART part{};
    part.materialIndex = mesh.mMaterialIndex;
    XMFLOAT3 part_minimum{ns_FLOAT_MAX,ns_FLOAT_MAX,ns_FLOAT_MAX};
    XMFLOAT3 part_maximum{-ns_FLOAT_MAX,-ns_FLOAT_MAX,-ns_FLOAT_MAX};
    for(unsigned int vertex_index = 0; vertex_index < mesh.mNumVertices; ++vertex_index){
      STATIC_MESH_VERTEX vertex{};
      vertex.position = XMFLOAT3{mesh.mVertices[vertex_index].x,mesh.mVertices[vertex_index].y,mesh.mVertices[vertex_index].z};
      if(mesh.HasNormals()){
        vertex.normal = XMFLOAT3{mesh.mNormals[vertex_index].x,mesh.mNormals[vertex_index].y,mesh.mNormals[vertex_index].z};
      }
      if(mesh.HasTextureCoords(0)){
        vertex.uv = XMFLOAT2{mesh.mTextureCoords[0][vertex_index].x,mesh.mTextureCoords[0][vertex_index].y};
      }
      part.mesh.vertices.push_back(vertex);
      ExpandBounds(vertex.position,part_minimum,part_maximum);
    }

    // 三角形のIndexを追加する。三角形でない面は、無視する。
    for(unsigned int face_index = 0; face_index < mesh.mNumFaces; ++face_index){
      const aiFace& face = mesh.mFaces[face_index];
      if(face.mNumIndices != 3)continue;
      part.mesh.indices.push_back(face.mIndices[0]);
      part.mesh.indices.push_back(face.mIndices[1]);
      part.mesh.indices.push_back(face.mIndices[2]);
    }

    // 三角形が1つもない部品は、描けないため、追加しない。
    if(part.mesh.indices.empty())return;

    // Y方向の厚みがない部品は、床と同じ高さで重なり、ちらつくため、除く。除いた部品は、境界の箱へ含めない。
    if(part_maximum.y - part_minimum.y <= ns_FLAT_PART_THICKNESS){
      Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_ASSET,L"  厚みのない水平な部品を、描かずに除きました: " + ToWide(mesh.mName.C_Str()) + L" | 頂点 " + std::to_wstring(part.mesh.vertices.size()));
      return;
    }

    ExpandBounds(part_minimum,minimum,maximum);
    ExpandBounds(part_maximum,minimum,maximum);
    model.parts.push_back(std::move(part));
  }

  //========= ログの補助関数=========
  // 読み込んだデータの概要を、Infoのログへ出す。境界の箱の大きさは、縮尺の確認に使う。
  void LogSummary(const std::wstring& filePath,const STATIC_MODEL_DATA& model)
  {
    std::size_t vertex_count = 0;
    std::size_t index_count = 0;
    for(const STATIC_MODEL_PART& part : model.parts){
      vertex_count += part.mesh.vertices.size();
      index_count += part.mesh.indices.size();
    }

    const XMFLOAT3 size{model.boundsMax.x - model.boundsMin.x,model.boundsMax.y - model.boundsMin.y,model.boundsMax.z - model.boundsMin.z};
    Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_ASSET,
                  L"静的モデルを読み込みました: " + filePath + L" | 頂点 " + std::to_wstring(vertex_count) + L" / Index " + std::to_wstring(index_count)
                  + L" / 部品 " + std::to_wstring(model.parts.size()) + L" / 材質 " + std::to_wstring(model.materials.size())
                  + L" | 大きさ " + std::to_wstring(size.x) + L" x " + std::to_wstring(size.y) + L" x " + std::to_wstring(size.z)
                  + L" | 最小Y " + std::to_wstring(model.boundsMin.y));

    // 材質ごとに、拡散色と、画像の有無を出す。
    for(std::size_t material_index = 0; material_index < model.materials.size(); ++material_index){
      const STATIC_MODEL_MATERIAL& material = model.materials[material_index];
      Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_ASSET,
                    L"  材質 " + std::to_wstring(material_index) + L" | 色 " + std::to_wstring(material.diffuseColor.x) + L", "
                    + std::to_wstring(material.diffuseColor.y) + L", " + std::to_wstring(material.diffuseColor.z)
                    + L" | 画像 " + ToWide(material.diffuseTexturePath) + L" | 取り出した画像 " + std::to_wstring(material.diffuseImageData.size()) + L" バイト");
    }
  }

  // 読込の失敗を、Errorのログへ出す。
  void LogFailure(const std::wstring& filePath,const std::wstring& reason)
  {
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,L"静的モデルの読込に失敗しました: " + filePath + L" | " + reason);
  }
}

//========= 読込関数=========
// ファイルを読み込み、静的モデルのデータへ変換する。
bool StaticModelLoader::Load(const std::wstring& filePath,STATIC_MODEL_DATA& outModel) const
{
  outModel = STATIC_MODEL_DATA{};

  // ファイルを読み込む。FBXの軸の補助ノード（Pivot）は、保持しない。階層は、頂点へ反映して消すため、不要。
  Assimp::Importer importer;
  importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS,false);
  const aiScene* scene = importer.ReadFile(ToUtf8(filePath).c_str(),ns_IMPORT_FLAGS);
  if(scene == nullptr || scene->mRootNode == nullptr){
    LogFailure(filePath,ToWide(importer.GetErrorString()));
    return false;
  }

  // 全てのメッシュを部品へ変換し、境界の箱を求める。
  XMFLOAT3 minimum{ns_FLOAT_MAX,ns_FLOAT_MAX,ns_FLOAT_MAX};
  XMFLOAT3 maximum{-ns_FLOAT_MAX,-ns_FLOAT_MAX,-ns_FLOAT_MAX};
  for(unsigned int mesh_index = 0; mesh_index < scene->mNumMeshes; ++mesh_index){
    AppendPart(*scene->mMeshes[mesh_index],outModel,minimum,maximum);
  }

  // 描画できる部品がなければ、失敗として、空のデータを返す。
  if(outModel.parts.empty()){
    LogFailure(filePath,L"描画できる部品（位置と三角形を持つメッシュ）がありません。");
    outModel = STATIC_MODEL_DATA{};
    return false;
  }

  // 材質（色と画像の中身）と境界の箱を記録して、概要を出す。
  outModel.boundsMin = minimum;
  outModel.boundsMax = maximum;
  for(unsigned int material_index = 0; material_index < scene->mNumMaterials; ++material_index){
    outModel.materials.push_back(ConvertMaterial(*scene->mMaterials[material_index],std::filesystem::path{filePath},*scene));
  }
  LogSummary(filePath,outModel);
  return true;
}