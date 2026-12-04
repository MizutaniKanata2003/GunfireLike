#include "../H/StaticModelLoader.h"

// 静的モデルの読込を実装する。Assimpの読込と、左手系への変換、ノードの変換の頂点への反映、部品・材質・境界の箱の取り出し、概要のログを行う。
// 厚みのない水平な部品（モデルの底面に置かれた、足元の板や床の目印）は、床と同じ高さで重なって、ちらつくため、描かずに除く。
// 材質の自発光色は、OBJ（mtlのKe）だけ読む。FBXは、書き出しの既定値（白など）が入りやすく、モデル全体が光ってしまうため、読まない。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::min・std::maxで、境界の箱を更新する。
#include <filesystem> // std::filesystem::pathで、モデルの拡張子を調べる。
#include <limits> // std::numeric_limitsで、境界の箱の初期値を作る。
#include <utility> // std::moveで、部品を、出力へ移す。

//========= Windows インクルード=========
#include <windows.h> // _wcsicmpで、拡張子を比べる。

//========= 外部ライブラリ インクルード=========
#include <assimp/Importer.hpp> // Assimp::Importerで、モデルのファイルを読み込む。
#include <assimp/material.h> // aiMaterialと、材質の色の取得に使うAI_MATKEYを使う。
#include <assimp/postprocess.h> // aiProcessで、読込後に行う処理を指定する。
#include <assimp/scene.h> // aiScene・aiMesh・aiFaceから、頂点と面を取り出す。

//========= Framework インクルード=========
#include "Framework/3D/H/AssimpModelSupport.h"
#include "Framework/Etc/H/Logger.h"

// 読込の設定と、読込の補助関数をまとめる。
namespace
{
  //========= 読込の設定=========
  // 読込後に行う処理。三角形化・同じ頂点の統合・法線の生成・ノードの変換の頂点への反映（階層を消し、材質ごとにメッシュを1つへまとめる）・左手系への変換（座標・UV・面の向き）。
  constexpr unsigned int ns_IMPORT_FLAGS = aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_GenSmoothNormals
    | aiProcess_PreTransformVertices | aiProcess_ConvertToLeftHanded;
  // 材質の自発光色を読まない、モデルのファイルの拡張子。
  constexpr wchar_t ns_FBX_EXTENSION[] = L".fbx";
  // 部品のY方向の厚みが、この値以下なら、厚みのない水平な部品として、描かずに除く。単位は、モデルの空間の長さ。
  constexpr float ns_FLAT_PART_THICKNESS = 0.0001f;
  // 境界の箱の初期値に使う、floatの最大値。
  constexpr float ns_FLOAT_MAX = std::numeric_limits<float>::max();
  // 読込の失敗のログの先頭に付ける文字列。
  constexpr wchar_t ns_FAILURE_MESSAGE[] = L"静的モデルの読込に失敗しました: ";

  //========= 材質の補助関数=========
  // 1つの材質から、色と画像を取り出す。画像の中身が取り出せた場合は、拡散色を白にして、画像の色が暗くならないようにする。自発光色は、FBX以外だけ読む。
  // material: 取り出し元の材質。
  // modelFilePath: モデルのパス。モデルの外の画像を探す起点で、拡張子から、自発光色を読むかも決める。
  // scene: 埋め込まれた画像の取得先。
  STATIC_MODEL_MATERIAL ConvertMaterial(const aiMaterial& material,const std::filesystem::path& modelFilePath,const aiScene& scene)
  {
    // 拡散色を、取れたら入れる。取れなければ、既定値（白）のまま。
    STATIC_MODEL_MATERIAL result{};
    aiColor4D diffuse{};
    // 拡散色が取れた場合だけ、拡散色を入れる。
    if(material.Get(AI_MATKEY_COLOR_DIFFUSE,diffuse) == AI_SUCCESS)result.diffuseColor = XMFLOAT4{diffuse.r,diffuse.g,diffuse.b,1.0f};

    // 自発光色は、FBX以外だけ、取れたら入れる。FBXは、既定値が入りやすいため、黒（発光なし）のまま。
    aiColor3D emissive{};
    const bool is_fbx = _wcsicmp(modelFilePath.extension().c_str(),ns_FBX_EXTENSION) == 0;
    // FBX以外で、自発光色が取れた場合だけ、自発光色を入れる。
    if(!is_fbx && material.Get(AI_MATKEY_COLOR_EMISSIVE,emissive) == AI_SUCCESS)result.emissiveColor = XMFLOAT3{emissive.r,emissive.g,emissive.b};

    aiString texture_path;
    // 画像のパスがなければ、色だけを使う。
    if(!ASSIMP_SUPPORT::FindDiffuseTexturePath(material,texture_path))return result;

    // 画像の中身を取り出す。取り出せたら、拡散色は白にする。
    result.diffuseTexturePath = texture_path.C_Str();
    result.diffuseImageData = ASSIMP_SUPPORT::LoadMaterialImage(scene,modelFilePath,result.diffuseTexturePath);
    // 画像の中身が取り出せた場合は、拡散色を白にする。
    if(!result.diffuseImageData.empty())result.diffuseColor = XMFLOAT4{1.0f,1.0f,1.0f,1.0f};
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
    // 位置か面がないメッシュは、何も追加しない。
    if(!mesh.HasPositions() || !mesh.HasFaces())return;

    // 頂点を追加し、この部品だけの境界の箱を求める。法線とUVがない場合は、既定値のままにする。
    STATIC_MODEL_PART part{};
    part.materialIndex = mesh.mMaterialIndex;
    XMFLOAT3 part_minimum{ns_FLOAT_MAX,ns_FLOAT_MAX,ns_FLOAT_MAX};
    XMFLOAT3 part_maximum{-ns_FLOAT_MAX,-ns_FLOAT_MAX,-ns_FLOAT_MAX};
    // 全ての頂点を、順に追加する。
    for(unsigned int vertex_index = 0; vertex_index < mesh.mNumVertices; ++vertex_index){
      STATIC_MESH_VERTEX vertex{};
      vertex.position = XMFLOAT3{mesh.mVertices[vertex_index].x,mesh.mVertices[vertex_index].y,mesh.mVertices[vertex_index].z};
      // 法線がある場合だけ、法線を入れる。
      if(mesh.HasNormals())vertex.normal = XMFLOAT3{mesh.mNormals[vertex_index].x,mesh.mNormals[vertex_index].y,mesh.mNormals[vertex_index].z};
      // UVがある場合だけ、UVを入れる。
      if(mesh.HasTextureCoords(0))vertex.UV = XMFLOAT2{mesh.mTextureCoords[0][vertex_index].x,mesh.mTextureCoords[0][vertex_index].y};
      part.mesh.vertices.push_back(vertex);
      ExpandBounds(vertex.position,part_minimum,part_maximum);
    }

    // 三角形のIndexを追加する。三角形でない面は、無視する。
    for(unsigned int face_index = 0; face_index < mesh.mNumFaces; ++face_index){
      const aiFace& face = mesh.mFaces[face_index];
      // 三角形でない面は、無視する。
      if(face.mNumIndices != 3)continue;
      part.mesh.indices.push_back(face.mIndices[0]);
      part.mesh.indices.push_back(face.mIndices[1]);
      part.mesh.indices.push_back(face.mIndices[2]);
    }

    // 三角形が1つもない部品は、描けないため、追加しない。
    if(part.mesh.indices.empty())return;

    // Y方向の厚みがない部品は、床と同じ高さで重なり、ちらつくため、除く。除いた部品は、境界の箱へ含めない。
    if(part_maximum.y - part_minimum.y <= ns_FLAT_PART_THICKNESS){
      Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_ASSET,
                    L"  厚みのない水平な部品を、描かずに除きました: " + ASSIMP_SUPPORT::ToWide(mesh.mName.C_Str()) + L" | 頂点 " + std::to_wstring(part.mesh.vertices.size()));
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
    // 部品ごとに、頂点とIndexの数を足す。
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
                    + L" | 画像 " + ASSIMP_SUPPORT::ToWide(material.diffuseTexturePath) + L" | 取り出した画像 " + std::to_wstring(material.diffuseImageData.size()) + L" バイト");
    }
  }

  // 読込の失敗を、Errorのログへ出す。
  void LogFailure(const std::wstring& filePath,const std::wstring& reason)
  {
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,ns_FAILURE_MESSAGE + filePath + L" | " + reason);
  }
}

//========= 読込関数=========
// ファイルを読み込み、静的モデルのデータへ変換する。
bool StaticModelLoader::Load(const std::wstring& filePath,STATIC_MODEL_DATA& outModel) const
{
  outModel = STATIC_MODEL_DATA{};

  // ファイルを読み込む。階層は、頂点へ反映して消す。失敗のログは、ReadSceneが記録する。
  Assimp::Importer importer;
  const aiScene* scene = ASSIMP_SUPPORT::ReadScene(importer,filePath,ns_IMPORT_FLAGS,ns_FAILURE_MESSAGE);
  // 読み込めなかった場合は、falseを返す。
  if(scene == nullptr)return false;

  // 全てのメッシュを部品へ変換し、境界の箱を求める。
  XMFLOAT3 minimum{ns_FLOAT_MAX,ns_FLOAT_MAX,ns_FLOAT_MAX};
  XMFLOAT3 maximum{-ns_FLOAT_MAX,-ns_FLOAT_MAX,-ns_FLOAT_MAX};
  // 全てのメッシュを、順に部品へ変換する。
  for(unsigned int mesh_index = 0; mesh_index < scene->mNumMeshes; ++mesh_index)AppendPart(*scene->mMeshes[mesh_index],outModel,minimum,maximum);

  // 描画できる部品がなければ、失敗として、空のデータを返す。
  if(outModel.parts.empty()){
    LogFailure(filePath,L"描画できる部品（位置と三角形を持つメッシュ）がありません。");
    outModel = STATIC_MODEL_DATA{};
    return false;
  }

  // 材質（色と画像の中身）と境界の箱を記録して、概要を出す。
  outModel.boundsMin = minimum;
  outModel.boundsMax = maximum;
  // 材質ごとに、色と画像を取り出す。
  for(unsigned int material_index = 0; material_index < scene->mNumMaterials; ++material_index){
    const aiMaterial& source_material = *scene->mMaterials[material_index];
    outModel.materials.push_back(ConvertMaterial(source_material,std::filesystem::path{filePath},*scene));
  }
  LogSummary(filePath,outModel);
  return true;
}