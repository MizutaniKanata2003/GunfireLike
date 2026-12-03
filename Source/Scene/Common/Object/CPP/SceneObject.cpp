#include "../H/SceneObject.h"

// 設定からの状態コピーと共有Rendererの借用、および描画の呼出しを実装する。
// GPU Resourceの生成・所有は担当しない。例外の捕捉や、借用先の寿命管理は行わない。

//========= Framework インクルード=========
#include "Framework/3D/H/BasicMeshRenderer.h"
#include "Framework/3D/H/CameraMatrices.h"

//========= Scene インクルード=========
#include "Scene/Common/Object/H/ModelRegistry.h"

//========= 初期化関数=========
// 設定をコピーし、共有Rendererを借用する。
bool SceneObject::Initialize(const OBJECT_CONFIG& config,ModelRegistry& registry)
{
  // 前回の借用ポインターを消し、失敗時に古いRendererが残らないようにする。
  m_cubeRenderer = nullptr;

  // 画像選択・見た目・初期Transformをコピーする。
  m_cubeTexture = config.cubeTexture;
  m_color = config.color;
  m_uvTiling = config.uvTiling;
  m_transform.SetPosition(config.position);
  m_transform.SetRotation(config.rotation);
  m_transform.SetScale(config.scale);

  // Cube以外の形状は、対応するRendererがないため、失敗として戻す。
  if(config.meshKind != OBJECT_MESH_KIND::e_CUBE)return false;

  // Cubeは全Objectで共通の1個を借用する。Registry未初期化ならnullptrが返り、失敗として戻す。
  m_cubeRenderer = registry.GetCubeRenderer();
  return m_cubeRenderer != nullptr;
}

//========= 描画関数=========
// 現在のTransformから求めたWorld行列と色を、共有Rendererへ渡す。
void SceneObject::Draw(GraphicsSystem& graphicsSystem,const XMMATRIX& viewMatrix,const XMMATRIX& projectionMatrix) const
{
  // Rendererを借用できていなければ、Initialize失敗または未実行のため描画しない。
  if(m_cubeRenderer == nullptr)return;

  // Scale・Rotation・Translationの順に合成したLocal→World行列を、描画ごとに求める。GPU用の転置はRendererが行う。
  const XMMATRIX world_matrix = m_transform.GetWorldMatrix();

  // View行列とProjection行列を、1つの構造体にまとめる。
  const CAMERA_MATRICES camera{viewMatrix,projectionMatrix};

  // 色・UV倍率・画像選択を、1つの構造体にまとめて描画する。
  const BasicMeshRenderer::CUBE_APPEARANCE appearance{m_color,m_uvTiling,m_cubeTexture};
  m_cubeRenderer->DrawCube(graphicsSystem,world_matrix,camera,appearance);
}