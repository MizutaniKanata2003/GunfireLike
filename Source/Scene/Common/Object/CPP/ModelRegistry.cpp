#include "../H/ModelRegistry.h"

// Cubeの共有Rendererの初期化・取得・解放を実装する。
// Rendererの描画やObjectの配置は担当しない。生成失敗は戻り値で返し、例外の捕捉や再試行は行わない。

//========= Framework インクルード=========
#include "Framework/DirectX/H/GraphicsSystem.h"

//========= 初期化・終了関数=========
// 旧Resourceを解放した後、Cube用Rendererを初期化し、成功後に描画基盤を登録する。
bool ModelRegistry::Initialize(GraphicsSystem& graphicsSystem)
{
  // 旧状態を先に解放し、再初期化で前回のRendererや登録を残さない。以後の失敗でも旧状態へは復帰しない。
  Uninit();

  // Cube用Rendererの初期化失敗を検出し、部分Resourceを含めて解放してfalseを返す。描画基盤は登録しない。
  if(!m_cubeRenderer.Initialize(graphicsSystem)){
    Uninit();
    return false;
  }

  // 成功後にだけ描画基盤を登録し、以後の取得で初期化済みと判定できるようにする。
  m_graphicsSystem = &graphicsSystem;
  return true;
}

// 借用されているRendererを解放する。呼出前に、借用しているObjectを破棄または無効化しておく必要がある。
void ModelRegistry::Uninit()
{
  // Cube用Rendererの所有参照を解放し、未初期化と同じ状態へ戻す。
  m_cubeRenderer.Uninit();
  m_graphicsSystem = nullptr;
}

//========= 取得関数=========
// 初期化成功後だけCube用Rendererを借用させる。
BasicMeshRenderer* ModelRegistry::GetCubeRenderer()
{
  // 描画基盤の登録はInitialize成功後だけ行うため、nullptrなら未初期化または終了後として借用させない。
  if(m_graphicsSystem == nullptr)return nullptr;

  return &m_cubeRenderer;
}