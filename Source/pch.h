#pragma once

// プリコンパイル済みヘッダー。変更の少ない、重い外部ヘッダー（Windows・Direct3D・DirectXMath・C++標準ライブラリ）だけを、1回だけ解析して、全てのソースで使い回し、ビルド時間を短くする。
// プロジェクトのヘッダー（GunfireLikeの自作のヘッダー）は、入れない。変更のたびに、全てのソースが、再コンパイルされるため。
// 設定: pch.cppを「作成（/Yc）」、他のソースを「使用（/Yu）」にし、「必ず使用されるインクルード ファイル」へ、pch.hを指定する。ソースの先頭に、#include "pch.h"を書く必要はない。
// 外部ライブラリー（Dear ImGuiのソース）は、PCHを使わない設定にする。

//========= Windows インクルード=========
#include <windows.h> // Win32のAPI・型。ほぼ全てのソースが、直接・間接に使う。

//========= DirectX・COM インクルード=========
#include <d3d11.h> // Direct3D 11のDevice・Context・各Stateの型。
#include <dxgi.h> // DXGIのSwapChain・Adapterの型。
#include <wrl/client.h> // ComPtr。
#include <DirectXMath.h> // XMFLOAT3・XMMATRIXなどの、数学の型と関数。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::min・std::max・std::clamp。
#include <array> // 固定長の配列。
#include <cmath> // 三角関数・平方根。
#include <cstddef> // std::size_t。
#include <cstdint> // 固定幅の整数。
#include <functional> // std::function。
#include <memory> // std::unique_ptr・std::shared_ptr。
#include <string> // std::string・std::wstring。
#include <unordered_map> // ハッシュを使う連想配列。
#include <vector> // 可変長配列。
