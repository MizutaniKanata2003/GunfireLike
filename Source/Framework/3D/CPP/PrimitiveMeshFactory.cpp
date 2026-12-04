#include "../H/PrimitiveMeshFactory.h"

// 箱・板・円柱の、頂点とIndexの生成を実装する。三角形の向きは、法線の向きとの内積で判定して、外側から見て時計回りになるよう、Indexの順を決める。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::maxで、円周の分割数を下限以上にする。
#include <cmath> // std::sin・std::cosで、円周上の位置と法線を求める。

// 面の生成に使う、データ型と補助関数をまとめる。
namespace
{
  //========= 定数=========
  // 円周の分割数の下限。2以下では、面積を持つ多角形にならない。
  constexpr unsigned int ns_MIN_SEGMENT_COUNT = 3;

  //========= 面の指定=========
  // 長方形の面1つの指定。面の中心は、法線方向へ半分の奥行きだけ離れた位置。
  struct FACE_SPEC
  {
    // 面の外側を向く単位ベクトル。
    XMFLOAT3 normal{};
    // 面の横方向（U）の単位ベクトル。
    XMFLOAT3 uAxis{};
    // 面の縦方向（V）の単位ベクトル。
    XMFLOAT3 vAxis{};
    // 横方向の半分の長さ。
    float halfU{};
    // 縦方向の半分の長さ。
    float halfV{};
    // 原点から面の中心までの距離。法線方向。
    float halfDepth{};
    // UVの倍率。(1,1)で画像を1回貼る。
    XMFLOAT2 UVScale{1.0f,1.0f};
  };

  //========= 円柱の指定=========
  // 円柱の寸法と分割数。補助関数の引数の数を減らすためにまとめる。
  struct CYLINDER_SPEC
  {
    // 半径。
    float radius{};
    // 高さ。
    float height{};
    // 円周の分割数。3以上。
    unsigned int segmentCount{};
  };

  //========= 三角形の指定=========
  // 三角形1つの指定。補助関数の引数の数を減らすためにまとめる。
  struct TRIANGLE_SPEC
  {
    // 三角形の頂点の添字。メッシュへ、追加済みであること。
    unsigned int a{};
    unsigned int b{};
    unsigned int c{};
    // 面の外側を向く向き。三角形の実際の向きと比べ、逆なら、bとcを入れ替える。
    XMFLOAT3 referenceNormal{};
  };

  // 三角形のIndexを、外側から見て時計回りになる順で追加する。
  // mesh: 追加先。三角形の頂点は、既に追加済みであること。
  // triangle: 三角形の頂点の添字と、面の外側を向く向き。
  void AppendTriangle(STATIC_MESH_DATA& mesh,const TRIANGLE_SPEC& triangle)
  {
    // 辺ABと辺ACの外積で、三角形の向きを求める。左手系で、外側から見て時計回りなら、外積は外側を向く（内積が正になる）。
    const XMFLOAT3& point_a = mesh.vertices[triangle.a].position;
    const XMFLOAT3& point_b = mesh.vertices[triangle.b].position;
    const XMFLOAT3& point_c = mesh.vertices[triangle.c].position;
    const XMFLOAT3 edge_ab{point_b.x - point_a.x,point_b.y - point_a.y,point_b.z - point_a.z};
    const XMFLOAT3 edge_ac{point_c.x - point_a.x,point_c.y - point_a.y,point_c.z - point_a.z};
    const float cross_x = edge_ab.y * edge_ac.z - edge_ab.z * edge_ac.y;
    const float cross_y = edge_ab.z * edge_ac.x - edge_ab.x * edge_ac.z;
    const float cross_z = edge_ab.x * edge_ac.y - edge_ab.y * edge_ac.x;
    const float facing = cross_x * triangle.referenceNormal.x + cross_y * triangle.referenceNormal.y + cross_z * triangle.referenceNormal.z;

    // 向きが外側なら、そのままの順で追加する。逆向きなら、bとcを入れ替えて、表裏を揃える。
    mesh.indices.push_back(triangle.a);
    mesh.indices.push_back(facing >= 0.0f ? triangle.b : triangle.c);
    mesh.indices.push_back(facing >= 0.0f ? triangle.c : triangle.b);
  }

  // 長方形の面を1つ、4頂点と2つの三角形として追加する。
  // mesh: 追加先。
  // face: 面の指定。
  void AppendFace(STATIC_MESH_DATA& mesh,const FACE_SPEC& face)
  {
    // 4隅のU・V方向の符号と、対応するUV（上がV=0）。左下、右下、右上、左上の順。
    constexpr float u_signs[4]{-1.0f,1.0f,1.0f,-1.0f};
    constexpr float v_signs[4]{-1.0f,-1.0f,1.0f,1.0f};
    constexpr float uv_u[4]{0.0f,1.0f,1.0f,0.0f};
    constexpr float uv_v[4]{1.0f,1.0f,0.0f,0.0f};
    const unsigned int base_index = static_cast<unsigned int>(mesh.vertices.size());

    // 4隅の頂点を作る。位置は、面の中心（法線 * 奥行き）から、U・V方向へ半分の長さだけ離す。
    for(int corner = 0; corner < 4; ++corner){
      STATIC_MESH_VERTEX vertex{};
      vertex.position.x = face.normal.x * face.halfDepth + face.uAxis.x * u_signs[corner] * face.halfU + face.vAxis.x * v_signs[corner] * face.halfV;
      vertex.position.y = face.normal.y * face.halfDepth + face.uAxis.y * u_signs[corner] * face.halfU + face.vAxis.y * v_signs[corner] * face.halfV;
      vertex.position.z = face.normal.z * face.halfDepth + face.uAxis.z * u_signs[corner] * face.halfU + face.vAxis.z * v_signs[corner] * face.halfV;
      vertex.normal = face.normal;
      vertex.UV = XMFLOAT2{uv_u[corner] * face.UVScale.x,uv_v[corner] * face.UVScale.y};
      mesh.vertices.push_back(vertex);
    }

    // 四角形を、2つの三角形に分ける。
    AppendTriangle(mesh,TRIANGLE_SPEC{base_index,base_index + 1,base_index + 2,face.normal});
    AppendTriangle(mesh,TRIANGLE_SPEC{base_index,base_index + 2,base_index + 3,face.normal});
  }

  // 円柱の側面を、分割数ぶんの四角形として追加する。各四角形は、角ごとに、外側を向く滑らかな法線を持つ。
  // mesh: 追加先。
  // spec: 円柱の寸法と分割数。
  void AppendCylinderSide(STATIC_MESH_DATA& mesh,const CYLINDER_SPEC& spec)
  {
    const float half_height = spec.height * 0.5f;

    // 円周を一周し、隣り合う2つの角度の間に、四角形を1つ作る。
    for(unsigned int segment = 0; segment < spec.segmentCount; ++segment){
      const float angle_start = XM_2PI * static_cast<float>(segment) / static_cast<float>(spec.segmentCount);
      const float angle_end = XM_2PI * static_cast<float>(segment + 1) / static_cast<float>(spec.segmentCount);
      const float angles[4]{angle_start,angle_start,angle_end,angle_end};
      const float heights[4]{-half_height,half_height,half_height,-half_height};
      const float UV_u[4]{static_cast<float>(segment) / static_cast<float>(spec.segmentCount),static_cast<float>(segment) / static_cast<float>(spec.segmentCount),
        static_cast<float>(segment + 1) / static_cast<float>(spec.segmentCount),static_cast<float>(segment + 1) / static_cast<float>(spec.segmentCount)};
      const float UV_v[4]{1.0f,0.0f,0.0f,1.0f};
      const unsigned int base_index = static_cast<unsigned int>(mesh.vertices.size());

      // 下の角、上の角、上の次の角、下の次の角の順に、頂点を追加する。法線は、水平で、円の外側を向く。
      for(int corner = 0; corner < 4; ++corner){
        STATIC_MESH_VERTEX vertex{};
        vertex.normal = XMFLOAT3{std::cos(angles[corner]),0.0f,std::sin(angles[corner])};
        vertex.position = XMFLOAT3{vertex.normal.x * spec.radius,heights[corner],vertex.normal.z * spec.radius};
        vertex.UV = XMFLOAT2{UV_u[corner],UV_v[corner]};
        mesh.vertices.push_back(vertex);
      }

      // 四角形の向きの判定には、2つの角度の中間の、外側を向く向きを使う。
      const float angle_middle = (angle_start + angle_end) * 0.5f;
      const XMFLOAT3 middle_normal{std::cos(angle_middle),0.0f,std::sin(angle_middle)};
      AppendTriangle(mesh,TRIANGLE_SPEC{base_index,base_index + 1,base_index + 2,middle_normal});
      AppendTriangle(mesh,TRIANGLE_SPEC{base_index,base_index + 2,base_index + 3,middle_normal});
    }
  }

  // 円柱の上面または下面を、中心から円周へ広がる三角形の扇として追加する。
  // mesh: 追加先。
  // spec: 円柱の寸法と分割数。
  // isTop: trueなら上面（法線+Y）、falseなら下面（法線-Y）。
  void AppendCylinderCap(STATIC_MESH_DATA& mesh,const CYLINDER_SPEC& spec,bool isTop)
  {
    // 上面は+Y、下面は-Yの高さと法線を使う。
    const float sign = isTop ? 1.0f : -1.0f;
    const XMFLOAT3 cap_normal{0.0f,sign,0.0f};
    const float cap_height = spec.height * 0.5f * sign;
    const unsigned int center_index = static_cast<unsigned int>(mesh.vertices.size());

    // 中心の頂点を追加する。UVは、円形の画像の中心。
    mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{0.0f,cap_height,0.0f},cap_normal,XMFLOAT2{0.5f,0.5f}});

    // 円周の頂点を、分割数 + 1個（始点と終点を重ねる）追加する。UVは、円の画像の位置。
    for(unsigned int segment = 0; segment <= spec.segmentCount; ++segment){
      const float angle = XM_2PI * static_cast<float>(segment) / static_cast<float>(spec.segmentCount);
      const float cos_angle = std::cos(angle);
      const float sin_angle = std::sin(angle);
      mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{cos_angle * spec.radius,cap_height,sin_angle * spec.radius},cap_normal,
                              XMFLOAT2{0.5f + 0.5f * cos_angle,0.5f + 0.5f * sin_angle}});
    }

    // 隣り合う円周の頂点と、中心で、三角形を作る。
    for(unsigned int segment = 0; segment < spec.segmentCount; ++segment){
      AppendTriangle(mesh,TRIANGLE_SPEC{center_index,center_index + 1 + segment,center_index + 2 + segment,cap_normal});
    }
  }
}

//========= 生成関数=========
// 原点を中心にした直方体を生成する。
STATIC_MESH_DATA PrimitiveMeshFactory::CreateBox(const XMFLOAT3& size)
{
  // 生成するメッシュ。範囲外の引数では、空のまま返す。
  STATIC_MESH_DATA mesh{};

  // 辺の長さが1つでも0以下なら、面積のない形になるため、空のメッシュを返す。
  if(size.x <= 0.0f || size.y <= 0.0f || size.z <= 0.0f)return mesh;

  // 6面の指定。法線・横方向・縦方向・半分の長さ・奥行きを、面ごとに並べる。縦方向は、側面ではY、上下面ではZを使う。
  const float half_x = size.x * 0.5f;
  const float half_y = size.y * 0.5f;
  const float half_z = size.z * 0.5f;
  const FACE_SPEC faces[6]
  {
    {XMFLOAT3{1.0f,0.0f,0.0f},XMFLOAT3{0.0f,0.0f,1.0f},XMFLOAT3{0.0f,1.0f,0.0f},half_z,half_y,half_x,XMFLOAT2{1.0f,1.0f}},
    {XMFLOAT3{-1.0f,0.0f,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT3{0.0f,1.0f,0.0f},half_z,half_y,half_x,XMFLOAT2{1.0f,1.0f}},
    {XMFLOAT3{0.0f,1.0f,0.0f},XMFLOAT3{1.0f,0.0f,0.0f},XMFLOAT3{0.0f,0.0f,1.0f},half_x,half_z,half_y,XMFLOAT2{1.0f,1.0f}},
    {XMFLOAT3{0.0f,-1.0f,0.0f},XMFLOAT3{1.0f,0.0f,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},half_x,half_z,half_y,XMFLOAT2{1.0f,1.0f}},
    {XMFLOAT3{0.0f,0.0f,1.0f},XMFLOAT3{-1.0f,0.0f,0.0f},XMFLOAT3{0.0f,1.0f,0.0f},half_x,half_y,half_z,XMFLOAT2{1.0f,1.0f}},
    {XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT3{1.0f,0.0f,0.0f},XMFLOAT3{0.0f,1.0f,0.0f},half_x,half_y,half_z,XMFLOAT2{1.0f,1.0f}}
  };

  // 6面を順に追加する。
  for(const FACE_SPEC& face : faces)AppendFace(mesh,face);
  return mesh;
}

// XZ平面に置く、原点を中心にした板を生成する。
STATIC_MESH_DATA PrimitiveMeshFactory::CreatePlane(const XMFLOAT2& size,const XMFLOAT2& UVRepeat)
{
  // 生成するメッシュ。範囲外の引数では、空のまま返す。
  STATIC_MESH_DATA mesh{};

  // 長さまたは繰り返し回数が0以下なら、面積または画像のない板になるため、空のメッシュを返す。
  if(size.x <= 0.0f || size.y <= 0.0f || UVRepeat.x <= 0.0f || UVRepeat.y <= 0.0f)return mesh;

  // 法線+Y、横方向+X、縦方向+Zの面を、奥行き0で1つ追加する。
  const FACE_SPEC face{XMFLOAT3{0.0f,1.0f,0.0f},XMFLOAT3{1.0f,0.0f,0.0f},XMFLOAT3{0.0f,0.0f,1.0f},size.x * 0.5f,size.y * 0.5f,0.0f,UVRepeat};
  AppendFace(mesh,face);
  return mesh;
}

// Y軸を中心にした円柱を生成する。
STATIC_MESH_DATA PrimitiveMeshFactory::CreateCylinder(float radius,float height,unsigned int segmentCount)
{
  // 生成するメッシュ。範囲外の引数では、空のまま返す。
  STATIC_MESH_DATA mesh{};

  // 半径または高さが0以下なら、体積のない形になるため、空のメッシュを返す。
  if(radius <= 0.0f || height <= 0.0f)return mesh;

  // 分割数を下限以上にして、側面、上面、下面の順に追加する。
  const CYLINDER_SPEC spec{radius,height,std::max(segmentCount,ns_MIN_SEGMENT_COUNT)};
  AppendCylinderSide(mesh,spec);
  AppendCylinderCap(mesh,spec,true);
  AppendCylinderCap(mesh,spec,false);
  return mesh;
}