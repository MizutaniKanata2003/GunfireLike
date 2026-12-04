#include "../H/TextureLoader.h"

// WIC Factory→Decoder→Frame→Converter→CPU画素配列→GPU Texture→SRVの順で、画像を描画用Resourceへ変換する。
// COM初期化、Shader Bind、Sampler設定は呼出側の責務。

//========= Windows インクルード=========
#include <windows.h> // HRESULT判定、CoCreateInstance、プロセス内COM生成や読取アクセスの指定に使用する。

//========= C++標準ライブラリ インクルード=========
#include <string> // std::wstringで終端付きファイル名と、API名・画像パス・HRESULTを含むログを組み立てる。
#include <vector> // std::vector<unsigned char>で変換済みBGRA画素の連続したCPU領域を所有する。

//========= 外部ライブラリ インクルード=========
#include <wincodec.h> // WICのFactory・Decoder・Frame・Converter、変換先BGRA形式とデコード設定を使用する。

//========= Framework インクルード=========
#include "Framework/Etc/H/Logger.h"

// BGRA形式のバイト幅と、WICの読込・変換・GPU生成の補助処理、画像処理・GPU生成の失敗を区別するログ補助処理をまとめる。
namespace
{
  //========= ピクセル形式定数=========
  // BGRAの各8bit成分を4個持つため1pixelは4バイト。WIC出力形式、行間隔、D3D Formatを対応させる。
  constexpr UINT ns_BYTES_PER_PIXEL = 4;

  //========= 構造体=========
  // 画像の読込中に保持するWICのCOM参照。Factory・Decoder・Frameを、Frameの使用が終わるまで、まとめて所有する。
  struct WIC_SOURCE
  {
    // プロセス内のWIC Factory。Converterの生成に使う。
    ComPtr<IWICImagingFactory> factory{};
    // 画像ファイルを開いたDecoder。Frameの使用中は、解放しない。
    ComPtr<IWICBitmapDecoder> decoder{};
    // 先頭フレーム（Index 0）。全フレーム列挙やアニメーション再生は行わない。
    ComPtr<IWICBitmapFrameDecode> frame{};
  };

  // BGRAへ変換済みの、CPU側の画素配列と寸法。
  struct DECODED_IMAGE
  {
    // 画像の幅。単位はpixel。変換の成功後は、0ではない。
    UINT width{};
    // 画像の高さ。単位はpixel。変換の成功後は、0ではない。
    UINT height{};
    // 1行のバイト数。width*4で、pixel数ではない。
    UINT rowPitch{};
    // 全行のBGRA画素。総容量はrowPitch*heightのバイト数。
    std::vector<unsigned char> pixels{};
  };

  // GPU TextureとSRVを生成する共通処理へ渡す要求。Textureの記述・初期データ・失敗ログの表示をまとめる。
  struct TEXTURE_CREATE_REQUEST
  {
    // 生成するTextureの記述。
    D3D11_TEXTURE2D_DESC description{};
    // 初期データ。nullptrなら、初期データなしで生成する。生成呼出の間だけ、有効であればよい。
    const D3D11_SUBRESOURCE_DATA* initialData{};
    // ログに使う画像のパス。呼出中に読み取り、参照は保持しない。
    std::wstring_view filePath{};
    // Texture生成の失敗ログに使うAPI名。有効な終端付きワイド文字列。nullptr不可。
    const wchar_t* textureApiName{};
    // SRV生成の失敗ログに使うAPI名。有効な終端付きワイド文字列。nullptr不可。
    const wchar_t* viewApiName{};
  };

  //========= ログ補助関数=========
  // HRESULTを0x付き大文字16進数8桁へ変換する。エラーの検出やResource解放は呼出側で行う。
  // result: 表示対象のHRESULT。unsigned表現で各桁を抽出する。
  std::wstring GetHRESULTText(HRESULT result)
  {
    // 先頭表記と数字表を用意する。4bitの値0〜15を数字・A〜Fへ対応させる。
    std::wstring result_text{L"0x"};
    constexpr wchar_t HEX_DIGITS[]{L"0123456789ABCDEF"};
    const unsigned long result_value = static_cast<unsigned long>(result);

    // 桁番号7から0へ逆順走査し、上位から8桁を出力する。先頭の0も省略しない。
    for(int digit_index = 7; digit_index >= 0; --digit_index){
      // 1桁4bitなので対象桁を下位へ移動し、0x0fでその4bitだけを抽出する。
      const unsigned long digit = (result_value >> digit_index * 4) & 0x0f;
      result_text += HEX_DIGITS[digit]; // 抽出値を対応文字へ置換し、表示文字列へ加える。
    }
    return result_text;
  }

  // 画像ファイルの取得・デコード失敗をAsset分類へ出力する。
  // functionName: 失敗APIを示す有効な終端付きワイド文字列。nullptr不可。
  // filePath: 対象画像のパス。呼出中に読み取り、参照は保持しない。
  // result: WIC等で発生した失敗のHRESULT。
  void WriteTextureAssetError(const wchar_t* functionName,std::wstring_view filePath,HRESULT result)
  {
    // API名・画像パス・失敗値を同じログへ連結する。viewは長さ付きで内容をコピーする。
    std::wstring message{functionName};
    message += L" に失敗しました。Texture: ";
    message += filePath;
    message += L" HRESULT: ";
    message += GetHRESULTText(result);

    // ログ生成の例外は捕捉しない。Resource解放や出力SRVのResetは、この関数では行わない。
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,message);
  }

  // GPU Texture・SRV生成失敗をGraphics分類へ出力する。
  // functionName: 失敗APIを示す有効な終端付きワイド文字列。nullptr不可。
  // filePath: 対象画像のパス。呼出中に読み取り、参照は保持しない。
  // result: GPU Resource生成で発生した失敗のHRESULT。
  void WriteTextureGraphicsError(const wchar_t* functionName,std::wstring_view filePath,HRESULT result)
  {
    // 画像処理側と同じ表示形式を使い、分類だけでなくAPI名でも失敗段階を追えるようにする。
    std::wstring message{functionName};
    message += L" に失敗しました。Texture: ";
    message += filePath;
    message += L" HRESULT: ";
    message += GetHRESULTText(result);

    // Graphics分類で記録する。メモリ確保等の例外捕捉やResource復旧は行わない。
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,message);
  }

  //========= 読込・変換・生成の補助関数=========
  // WIC Factoryを生成し、画像ファイルを開いて、先頭フレームを取得する。失敗はAsset分類へ記録する。
  // filePath: 画像のワイド文字パス。相対パスは作業ディレクトリ基準。埋込NULLの検査や正規化は行わない。
  // source: Factory・Decoder・Frameの出力先。呼出中は、Frameの使用が終わるまで、保持する。
  // 戻り値: 全て成功したらtrue。
  bool OpenFirstFrame(std::wstring_view filePath,WIC_SOURCE& source)
  {
    // プロセス内WIC Factoryを生成する。集約指定なしで、IID_PPV_ARGSによりInterfaceと出力先を対応させる。
    const HRESULT factory_result = CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(source.factory.GetAddressOf()));
    // Factory生成失敗では、API名・パス・HRESULTを記録して失敗を返す。
    if(FAILED(factory_result)){
      WriteTextureAssetError(L"CoCreateInstance(IWICImagingFactory)",filePath,factory_result);
      return false;
    }

    // viewは終端を保証しないため、Filename API用に終端付きwstringを作る。メモリ確保の例外は捕捉しない。
    const std::wstring file_path_text{filePath};

    // 読取専用で開き、Vendorは指定しない。CacheOnLoadはメタデータの方針で、全画素配列の取得はまだ行わない。
    const HRESULT decoder_result = source.factory->CreateDecoderFromFilename(file_path_text.c_str(),nullptr,GENERIC_READ,
                                                                             WICDecodeMetadataCacheOnLoad,source.decoder.GetAddressOf());
    // Decoder生成失敗では画像取得を中止する。生成済みのFactoryの解放は、呼出側のローカルの寿命に従う。
    if(FAILED(decoder_result)){
      WriteTextureAssetError(L"IWICImagingFactory::CreateDecoderFromFilename",filePath,decoder_result);
      return false;
    }
    // Index 0の先頭フレームだけを取得する。全フレーム列挙やアニメーション再生は行わない。
    const HRESULT frame_result = source.decoder->GetFrame(0,source.frame.GetAddressOf());
    // 先頭フレーム取得失敗ならデコードを続けず、Assetログを出してfalseを返す。
    if(FAILED(frame_result)){
      WriteTextureAssetError(L"IWICBitmapDecoder::GetFrame",filePath,frame_result);
      return false;
    }
    return true;
  }

  // WIC Factoryを生成し、メモリ上の画像を、Streamとして開き、先頭フレームを取得する。失敗はAsset分類へ記録する。
  // image: 画像のファイルの中身。デコードが終わるまで、有効であること。
  // source: Factory・Decoder・Frameの出力先。
  // 戻り値: 全て成功したらtrue。
  bool OpenFirstFrameFromMemory(const ENCODED_IMAGE_VIEW& image,WIC_SOURCE& source)
  {
    // プロセス内WIC Factoryを生成する。失敗では、画像の名前・HRESULTを記録して失敗を返す。
    const HRESULT factory_result = CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(source.factory.GetAddressOf()));
    // Factory生成失敗なら、以降のStream・Decoderを作らず戻る。
    if(FAILED(factory_result)){
      WriteTextureAssetError(L"CoCreateInstance(IWICImagingFactory)",image.name,factory_result);
      return false;
    }

    // メモリの範囲を、読取専用のStreamとして開く。WICは、読込の間だけ、このメモリを参照する。
    ComPtr<IWICStream> stream{};
    const HRESULT stream_result = source.factory->CreateStream(stream.GetAddressOf());
    // Stream生成失敗なら、メモリの範囲を結び付けず戻る。
    if(FAILED(stream_result)){
      WriteTextureAssetError(L"IWICImagingFactory::CreateStream",image.name,stream_result);
      return false;
    }
    const HRESULT stream_initialize_result = stream->InitializeFromMemory(const_cast<BYTE*>(image.data),static_cast<DWORD>(image.size));
    // メモリの範囲の結び付けに失敗したら、Decoderを作らず戻る。
    if(FAILED(stream_initialize_result)){
      WriteTextureAssetError(L"IWICStream::InitializeFromMemory",image.name,stream_initialize_result);
      return false;
    }

    // StreamからDecoderを作り、Index 0の先頭フレームだけを取得する。
    const HRESULT decoder_result = source.factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,source.decoder.GetAddressOf());
    // Decoder生成失敗なら、フレームの取得へ進まず戻る。
    if(FAILED(decoder_result)){
      WriteTextureAssetError(L"IWICImagingFactory::CreateDecoderFromStream",image.name,decoder_result);
      return false;
    }
    const HRESULT frame_result = source.decoder->GetFrame(0,source.frame.GetAddressOf());
    // 先頭フレーム取得失敗なら、デコードを続けずfalseを返す。
    if(FAILED(frame_result)){
      WriteTextureAssetError(L"IWICBitmapDecoder::GetFrame",image.name,frame_result);
      return false;
    }
    return true;
  }

  // 先頭フレームの寸法を取得し、32bit BGRAへ変換してCPU配列へ取り出す。失敗はAsset分類へ記録する。
  // source: OpenFirstFrameで準備したWICの参照。
  // filePath: ログに使う画像のパス。
  // image: 寸法・行間隔・画素配列の出力先。
  // 戻り値: 全て成功したらtrue。
  bool ConvertToBGRA(const WIC_SOURCE& source,std::wstring_view filePath,DECODED_IMAGE& image)
  {
    // pixel単位の幅・高さを取得する。取得後にサイズ0も別条件で除外する。
    const HRESULT image_size_result = source.frame->GetSize(&image.width,&image.height);
    // サイズ取得APIが失敗した場合は、未取得の寸法で容量計算やGPU生成を行わない。
    if(FAILED(image_size_result)){
      WriteTextureAssetError(L"IWICBitmapFrameDecode::GetSize",filePath,image_size_result);
      return false;
    }
    // どちらかの寸法が0なら画像として処理せず、失敗を返す。
    if(image.width == 0 || image.height == 0){
      Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,L"Textureの幅または高さが0です。");
      return false;
    }

    // 元画像形式を固定の32bit BGRAへ変換するためのConverterを作る。
    ComPtr<IWICFormatConverter> converter{};
    const HRESULT converter_result = source.factory->CreateFormatConverter(converter.GetAddressOf());
    // Converter生成失敗なら画素を取得せず戻る。
    if(FAILED(converter_result)){
      WriteTextureAssetError(L"IWICImagingFactory::CreateFormatConverter",filePath,converter_result);
      return false;
    }

    // BGRA各8bitの出力形式をD3DのB8G8R8A8と対応させる。Ditherなし・Paletteなし・閾値0で変換する。
    // 閾値0は画像全体のAlphaを0へ書き換える指定ではない。CanConvertによる事前確認や色空間変換は行わない。
    const HRESULT converter_initialize_result = converter->Initialize(source.frame.Get(),GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,
                                                                      nullptr,0.0,WICBitmapPaletteTypeCustom);
    // BGRA変換の初期化に失敗した場合は、未準備のConverterから画素を読まずAssetログとfalseを返す。
    if(FAILED(converter_initialize_result)){
      WriteTextureAssetError(L"IWICFormatConverter::Initialize",filePath,converter_initialize_result);
      return false;
    }

    // rowPitchは1行のバイト数でwidth*4、image_sizeは全行の総容量。pixel数とバイト数を区別する。
    // UINTの乗算はオーバーフローを検査しない。CPU配列確保の例外はfalseへ変換せず、そのまま伝播する。
    image.rowPitch = image.width * ns_BYTES_PER_PIXEL;
    const UINT image_size = image.rowPitch * image.height;
    image.pixels.resize(image_size);

    // nullptrの領域指定で画像全体をCPU配列へ取得する。Strideと容量はバイト単位で、GPUへ直接転送する段階ではない。
    const HRESULT copy_pixels_result = converter->CopyPixels(nullptr,image.rowPitch,image_size,image.pixels.data());
    // 画素コピー失敗ならGPU Resourceを作らず戻る。
    if(FAILED(copy_pixels_result)){
      WriteTextureAssetError(L"IWICBitmapSource::CopyPixels",filePath,copy_pixels_result);
      return false;
    }
    return true;
  }

  // 変換済みBGRA画像に対応するTextureの記述を作る。Mipの段数・Bind用途・Misc用途だけが、生成する種類ごとに変わる。
  // image: BGRA変換済みの画像。幅と高さをTextureの寸法に使う。
  // mipLevels: Mipの段数。1は1段のみ、0は1×1までの全てのMip。
  // bindFlags: Textureの用途を示すD3D11_BIND_FLAGの組合せ。
  // miscFlags: その他の指定を示すD3D11_RESOURCE_MISC_FLAGの組合せ。指定がなければ0。
  // 戻り値: 生成に渡すTextureの記述。
  D3D11_TEXTURE2D_DESC MakeTextureDescription(const DECODED_IMAGE& image,UINT mipLevels,UINT bindFlags,UINT miscFlags)
  {
    // Width/Heightはpixel、ArraySize=1は1画像、Count=1は非MSAA。
    // B8G8R8A8_UNORMは変換済みBGRAに対応し、sRGB形式ではない。UsageのDEFAULTは、GPUが読み書きする用途。
    // ゼロ初期化したQuality・CPUAccessFlagsは0で、CPUからのMapは使わない。
    D3D11_TEXTURE2D_DESC texture_description{};
    texture_description.Width = image.width;
    texture_description.Height = image.height;
    texture_description.MipLevels = mipLevels;
    texture_description.ArraySize = 1;
    texture_description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    texture_description.SampleDesc.Count = 1;
    texture_description.Usage = D3D11_USAGE_DEFAULT;
    texture_description.BindFlags = bindFlags;
    texture_description.MiscFlags = miscFlags;
    return texture_description;
  }

  // GPU TextureとSRVを生成する。失敗はGraphics分類へ記録する。
  // device: 生成に使うDevice。nullptr不可。
  // request: Textureの記述・初期データ・失敗ログのAPI名。
  // texture: 生成したTextureの出力先。SRVを作るため、成功時に呼出側へ残す。
  // textureView: SRVの出力先。成功時だけ、所有参照を受け取る。SRV生成の失敗時は、空にする。
  // 戻り値: Textureと、全てのMipを含む既定のSRVの両方の生成に成功したらtrue。
  bool CreateTextureAndView(ID3D11Device* device,const TEXTURE_CREATE_REQUEST& request,ComPtr<ID3D11Texture2D>& texture,ComPtr<ID3D11ShaderResourceView>& textureView)
  {
    // 記述と初期データでTextureを生成し、出力ComPtrへ所有参照を渡す。
    const HRESULT texture_result = device->CreateTexture2D(&request.description,request.initialData,texture.GetAddressOf());
    // GPU Texture生成失敗をGraphicsへ記録し、SRVの出力先には触れずに失敗を返す。
    if(FAILED(texture_result)){
      WriteTextureGraphicsError(request.textureApiName,request.filePath,texture_result);
      return false;
    }

    // nullptrのView記述でResourceに基づく既定SRVを生成し、出力ComPtrへ所有参照を渡す。BindやSampler設定はしない。
    const HRESULT texture_view_result = device->CreateShaderResourceView(texture.Get(),nullptr,textureView.GetAddressOf());
    // SRV生成失敗ならログ後に出力先を明示的に空へ戻す。Textureの所有参照は、呼出側のComPtrが解放する。
    if(FAILED(texture_view_result)){
      WriteTextureGraphicsError(request.viewApiName,request.filePath,texture_view_result);
      textureView.Reset();
      return false;
    }
    return true;
  }

  // CPU側の画素配列から、GPU TextureとSRVを生成する。失敗はGraphics分類へ記録する。
  // device: 生成に使うDevice。nullptr不可。
  // image: BGRAの画素配列と寸法。呼出中に有効であること。
  // filePath: ログに使う画像のパス。
  // textureView: SRVの出力先。成功時だけ、所有参照を受け取る。失敗時は、空にする。
  // 戻り値: 成功したらtrue。
  bool CreateShaderResource(ID3D11Device* device,const DECODED_IMAGE& image,std::wstring_view filePath,ComPtr<ID3D11ShaderResourceView>& textureView)
  {
    // 1Mip×1画像に対して初期データ記述を1個用意する。WICで使った行間隔をそのままD3Dにも渡す。
    // CPU配列の所有権は移さず、生成呼出中に有効に保つ。2Dで不要なSysMemSlicePitchは0のまま。
    D3D11_SUBRESOURCE_DATA texture_data{};
    texture_data.pSysMem = image.pixels.data();
    texture_data.SysMemPitch = image.rowPitch;

    // MipLevels=1は1段、Shader参照用途だけを指定する。自動Mip生成とRender Targetの指定は持たない。
    // 一時Textureはローカルで所有する。SRV生成後はView側の参照でTextureの寿命を保持する構成。
    const TEXTURE_CREATE_REQUEST request{
      MakeTextureDescription(image,1,D3D11_BIND_SHADER_RESOURCE,0),&texture_data,filePath,
      L"ID3D11Device::CreateTexture2D",L"ID3D11Device::CreateShaderResourceView"};
    ComPtr<ID3D11Texture2D> texture{};
    return CreateTextureAndView(device,request,texture,textureView);
  }

  // CPU側の画素配列から、全てのMipを持つGPU TextureとSRVを生成する。Mipは、GPUで、最上位の画像から生成する。失敗はGraphics分類へ記録する。
  // device: 生成に使うDevice。nullptr不可。
  // image: BGRAの画素配列と寸法。呼出中に有効であること。
  // filePath: ログに使う画像のパス。
  // textureView: SRVの出力先。成功時だけ、所有参照を受け取る。失敗時は、空にする。
  // 戻り値: 成功したらtrue。
  bool CreateMippedShaderResource(ID3D11Device* device,const DECODED_IMAGE& image,std::wstring_view filePath,ComPtr<ID3D11ShaderResourceView>& textureView)
  {
    // MipLevels=0は、1×1までの全てのMipを作る指定。Mipの生成には、Render Target用途とGENERATE_MIPSの指定が要る。初期データは渡さない。
    const TEXTURE_CREATE_REQUEST request{
      MakeTextureDescription(image,0,D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,D3D11_RESOURCE_MISC_GENERATE_MIPS),nullptr,filePath,
      L"ID3D11Device::CreateTexture2D(Mip)",L"ID3D11Device::CreateShaderResourceView(Mip)"};
    ComPtr<ID3D11Texture2D> texture{};
    // Textureと全てのMipを含む既定のSRVを生成する。失敗は、共通処理がログに記録し、SRVを空にする。
    if(!CreateTextureAndView(device,request,texture,textureView))return false;

    // 最上位の画像を転送し、残りのMipを、GPUで生成する。即時Contextは、読込を呼んだスレッドで使う。
    ComPtr<ID3D11DeviceContext> context{};
    device->GetImmediateContext(context.GetAddressOf());
    context->UpdateSubresource(texture.Get(),0,nullptr,image.pixels.data(),image.rowPitch,0);
    context->GenerateMips(textureView.Get());
    return true;
  }
}

//========= Texture読込関数=========
// WICで先頭フレームをBGRAへ揃えてからTextureとSRVを生成し、成功したViewだけを出力先へ残す。
bool TextureLoader::LoadWicTexture(ID3D11Device* device,std::wstring_view filePath,ComPtr<ID3D11ShaderResourceView>& textureView)
{
  // 引数検証より先に旧SRVの所有参照を解放する。失敗しても旧画像へ戻さない。
  // Context等が別に保持する参照のUnbindや、GPU完了待機を行うResetではない。
  textureView.Reset();

  // Device未指定なら画像処理へ進まず、Graphics分類へ記録して空の出力先のままfalseを返す。
  if(device == nullptr){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"TextureLoaderにDeviceが渡されていません。");
    return false;
  }

  // パスが空ならAsset分類へ記録して失敗にする。空パスを正常な単色指定へ読み替える処理は行わない。
  if(filePath.empty()){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,L"Textureファイルパスが空です。");
    return false;
  }

  // 先頭フレームの取得→BGRAへの変換→GPU生成の順に進め、最初の失敗で止める。呼出スレッドのCOM初期化は外部の前提。
  // 一時WIC参照とCPU画素配列は、ローカルが所有し、各returnや例外で解放する。
  WIC_SOURCE source{};
  DECODED_IMAGE image{};
  // 先頭フレームの取得に失敗したら、変換とGPU生成へ進まずfalseを返す。
  if(!OpenFirstFrame(filePath,source))return false;
  // BGRAへの変換に失敗したら、GPU生成へ進まずfalseを返す。
  if(!ConvertToBGRA(source,filePath,image))return false;

  // 成功した出力SRVだけを残す。
  return CreateShaderResource(device,image,filePath,textureView);
}

// メモリ上の画像から、TextureとSRVを生成し、成功したViewだけを出力先へ残す。
bool TextureLoader::LoadWicTextureFromMemory(ID3D11Device* device,const ENCODED_IMAGE_VIEW& image,ComPtr<ID3D11ShaderResourceView>& textureView)
{
  // 引数検証より先に、旧SRVの所有参照を解放する。失敗しても、旧画像へ戻さない。
  textureView.Reset();

  // Device未指定なら画像処理へ進まず、Graphics分類へ記録してfalseを返す。
  if(device == nullptr){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"TextureLoaderにDeviceが渡されていません。");
    return false;
  }
  // 画像の中身が空（先頭がnullptrまたはサイズ0）なら、Asset分類へ記録してfalseを返す。
  if(image.data == nullptr || image.size == 0){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,L"Textureの画像データが空です。");
    return false;
  }

  // 先頭フレームの取得→BGRAへの変換→GPU生成の順に進め、最初の失敗で止める。
  WIC_SOURCE source{};
  DECODED_IMAGE decoded{};
  // 先頭フレームの取得に失敗したら、変換とGPU生成へ進まずfalseを返す。
  if(!OpenFirstFrameFromMemory(image,source))return false;
  // BGRAへの変換に失敗したら、GPU生成へ進まずfalseを返す。
  if(!ConvertToBGRA(source,image.name,decoded))return false;
  Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_ASSET,
                L"画像を展開しました: " + std::wstring{image.name} + L" | " + std::to_wstring(decoded.width) + L" x " + std::to_wstring(decoded.height));
  // Mipの指定がある場合だけ、Mip付きのTextureを作る。ない場合は、1段のTextureにする。
  return image.generateMips ? CreateMippedShaderResource(device,decoded,image.name,textureView) : CreateShaderResource(device,decoded,image.name,textureView);
}