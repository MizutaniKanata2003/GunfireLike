#pragma once

// 3D Objectが共有して使うRendererを所有する。Cube用のBasicMeshRendererを1個保持する。
// Rendererへの借用ポインターを返すだけで、Objectの配置や描画順は担当しない。Resource生成は初期化の時点だけで、描画中は行わない。
// 借用ポインターは、Uninitまたは自身の破棄でRendererが解放された時点で無効になる。コピー・移動は禁止する。

//========= Framework インクルード=========
#include "Framework/3D/H/BasicMeshRenderer.h"

//========= 前方宣言=========
class GraphicsSystem;

// Cubeの共有Rendererを所有し、全Objectが同じRendererを借用できるようにする。
class ModelRegistry final
{
public:
  //========= 生成・コピー設定=========
  // 未初期化の状態で生成する。コピー禁止の宣言により暗黙の既定コンストラクターが消えるため、明示する。
  ModelRegistry() = default;
  // 借用ポインターの指す先を複製しないよう、コピー構築を禁止する。
  ModelRegistry(const ModelRegistry&) = delete;
  // 借用ポインターの指す先を複製しないよう、コピー代入を禁止する。
  ModelRegistry& operator=(const ModelRegistry&) = delete;

  //========= 初期化・終了関数=========
  // 旧Resourceを先にUninitし、Cube用Rendererを初期化して、成功後だけ描画基盤を登録する。
  // graphicsSystem: Rendererの生成に使うDeviceの取得元。登録後Uninitまで有効な実体を渡す。参照は保持する。
  // 戻り値: Cube用Rendererの初期化に成功すればtrue。失敗時は保持するResourceをUninitしてfalse。
  // 旧状態へは復帰しない。下位処理の例外は捕捉しない。
  bool Initialize(GraphicsSystem& graphicsSystem);
  // Cube用Rendererを解放し、描画基盤の登録を解除する。未初期化・終了済みでも呼出可能。
  // 先に借用しているObjectを破棄または無効化してから呼ぶ。ContextのBind解除やGPU完了待機は行わない。
  void Uninit();

  //========= 取得関数=========
  // Cube用の共有Rendererへの借用ポインターを返す。所有権は移さない。
  // 戻り値: 初期化成功後はRendererへのポインター。未初期化または終了後はnullptr。
  [[nodiscard]] BasicMeshRenderer* GetCubeRenderer();

private:
  //========= 描画基盤参照=========
  // 初期化済みかの判定に使う描画基盤。非所有で、Initialize成功からUninitまで有効であること。未初期化はnullptr。
  GraphicsSystem* m_graphicsSystem{};

  //========= 共有Renderer=========
  // 全Cube Objectで共有するRenderer。Initializeで生成し、Uninitで解放する。
  BasicMeshRenderer m_cubeRenderer{};
};