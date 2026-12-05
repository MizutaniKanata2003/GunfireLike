#include "../H/AudioSystem.h"

// AudioEngine、BGMの読込・再生・更新・明示終了を実装する。

//========= Windows インクルード=========
#include <windows.h> // OutputDebugStringW・OutputDebugStringAで、読込の進捗と失敗をデバッグ出力へ記録する。

//========= C++標準ライブラリ インクルード=========
#include <exception> // std::exceptionで、AudioEngineと音声データの生成・更新の失敗を捕捉する。
#include <memory> // std::unique_ptrで、AudioEngine・音声データ・再生Instanceを所有する。

//========= 外部ライブラリ インクルード=========
#include <Audio.h> // DirectXTKのAudioEngine・SoundEffect・SoundEffectInstanceを使用する。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

// 音量とAssetパスの固定設定をまとめる。音声の可変状態はImplで所有する。
namespace
{
  //========= BGM音量定数=========
  // 各SceneのBGM再生に使用する音量。
  constexpr float ns_TITLE_BGM_VOLUME = 0.45f;
  constexpr float ns_GAME_BGM_VOLUME = 0.40f;

  //========= BGMファイルパス定数=========
  // 各SceneのBGMファイルパス。
  constexpr const wchar_t* ns_TITLE_BGM_FILE_PATH = L"Assets/Audio/BGM/Bgm_Title.wav";
  constexpr const wchar_t* ns_GAME_BGM_FILE_PATH = L"Assets/Audio/BGM/Bgm_Game.wav";
}

// AudioEngine、BGM、BGM再生Instanceをまとめて保持する。
class AudioSystem::Impl final
{
public:
  //========= AudioEngine=========
  // XAudio2を利用する音声Engineを所有する。SoundEffect群はこの実体を使って生成する。
  std::unique_ptr<AudioEngine> m_audioEngine{};

  //========= BGM=========
  // タイトル用BGMの音声データを所有する。
  std::unique_ptr<SoundEffect> m_titleBGM{};
  // Game用BGMの音声データを所有する。
  std::unique_ptr<SoundEffect> m_gameBGM{};

  //========= BGM再生Instance=========
  // 現在のBGM再生Instanceを所有する。新しいBGMの開始時に置き換える。
  std::unique_ptr<SoundEffectInstance> m_BGMInstance{};
};

//========= 生成・破棄関数=========
// 実装をまだ生成せず、未初期化状態で構築する。
AudioSystem::AudioSystem() = default;

// AudioSystemの終了処理を行う。
AudioSystem::~AudioSystem()
{
  // 明示終了済みでも呼べるUninitで、保持している音声Resourceを終了する。
  Uninit();
}

//========= 初期化・終了関数=========
// AudioEngineと全BGMを読み込み、再生可能な状態にする。
bool AudioSystem::Initialize()
{
  // 二重初期化時に、保持している音声Resourceを安全に終了する。
  Uninit();

  // Engineと音声データの生成を、std::exceptionの捕捉範囲で実行する。
  try{
    // 音声Resourceの所有先を生成する。途中失敗時はUninitで部分解放する。
    m_impl = std::make_unique<Impl>();

    // XAudio2を利用するAudioEngineを生成する。
    OutputDebugStringW(L"[Audio] Creating AudioEngine...\n");
    m_impl->m_audioEngine = std::make_unique<AudioEngine>(AudioEngine_Default,nullptr,nullptr);

    // 各Sceneで使用するBGMを読み込む。
    OutputDebugStringW(L"[Audio] Loading: Bgm_Title.wav\n");
    m_impl->m_titleBGM = std::make_unique<SoundEffect>(m_impl->m_audioEngine.get(),ns_TITLE_BGM_FILE_PATH);
    OutputDebugStringW(L"[Audio] Loading: Bgm_Game.wav\n");
    m_impl->m_gameBGM = std::make_unique<SoundEffect>(m_impl->m_audioEngine.get(),ns_GAME_BGM_FILE_PATH);

    // 全音声の生成成功を記録し、再生可能な状態を呼出側へ通知する。
    OutputDebugStringW(L"[Audio] All sound files loaded.\n");
    return true;
  } catch(const std::exception& exception){
    // 例外内容をデバッグ出力へ記録する。std::exception以外は捕捉しない。
    OutputDebugStringA("[Audio] Failed to initialize audio.\n");
    OutputDebugStringA(exception.what());
    OutputDebugStringA("\n");

    // 読込済みの音声を部分解放し、初期化失敗として返す。
    Uninit();
    return false;
  }
}

// AudioEngineの状態を更新し、音声デバイスの状態変化へ対応する。
void AudioSystem::Update()
{
  // 未初期化や終了後は、Engineの更新・Resetを行わない。
  if(!m_impl || !m_impl->m_audioEngine)return;

  // Engine更新がfalseならResetを試行し、戻り値による分岐は行わない。
  try{
    // 更新に失敗した場合は、AudioEngineをResetする。
    if(!m_impl->m_audioEngine->Update())m_impl->m_audioEngine->Reset();
  } catch(const std::exception& exception){
    // 例外内容をデバッグ出力へ記録する。std::exception以外は捕捉しない。
    OutputDebugStringA("[Audio] AudioEngine update/reset failed.\n");
    OutputDebugStringA(exception.what());
    OutputDebugStringA("\n");
  }
}

// BGM、AudioEngineを安全な順序で終了する。
void AudioSystem::Uninit()
{
  // 未初期化・終了済みなら、再生停止とResource解放を行わない。
  if(!m_impl)return;

  // BGMを停止し、AudioEngineより先に再生Instanceを解放する。
  if(m_impl->m_BGMInstance){
    m_impl->m_BGMInstance->Stop(true);
    m_impl->m_BGMInstance.reset();
  }

  // AudioEngineを終了し、XAudio2の再生VoiceとCallbackを停止する。
  m_impl->m_audioEngine.reset();

  // AudioEngine停止後にBGMを解放する。
  m_impl->m_gameBGM.reset();
  m_impl->m_titleBGM.reset();

  // 最後に実装本体を解放する。
  m_impl.reset();
}

//========= BGM再生関数=========
// Title用BGMをループ再生する。
void AudioSystem::PlayTitleBGM()
{
  // 対象音声が未読込の場合は、現在のBGMへ影響を与えず戻る。
  if(!m_impl || !m_impl->m_titleBGM)return;

  // 現在のBGMを即時停止・解放してから、新しい再生Instanceを生成する。
  StopBGM();
  m_impl->m_BGMInstance = m_impl->m_titleBGM->CreateInstance();

  // 再生Instanceを生成できなかった場合は、再生しない。
  if(!m_impl->m_BGMInstance)return;

  // 固定音量を設定し、ループ再生を開始する。
  m_impl->m_BGMInstance->SetVolume(ns_TITLE_BGM_VOLUME);
  m_impl->m_BGMInstance->Play(true);
}

// Game用BGMをループ再生する。
void AudioSystem::PlayGameBGM()
{
  // 対象音声が未読込の場合は、現在のBGMへ影響を与えず戻る。
  if(!m_impl || !m_impl->m_gameBGM)return;

  // 現在のBGMを即時停止・解放してから、新しい再生Instanceを生成する。
  StopBGM();
  m_impl->m_BGMInstance = m_impl->m_gameBGM->CreateInstance();

  // 再生Instanceを生成できなかった場合は、再生しない。
  if(!m_impl->m_BGMInstance)return;

  // 固定音量を設定し、ループ再生を開始する。
  m_impl->m_BGMInstance->SetVolume(ns_GAME_BGM_VOLUME);
  m_impl->m_BGMInstance->Play(true);
}

// 現在再生しているBGMを即時停止する。
void AudioSystem::StopBGM()
{
  // 再生Instanceがない場合は停止処理を行わない。
  if(!m_impl || !m_impl->m_BGMInstance)return;

  // 即時停止後にInstanceを解放し、次のBGM開始に以前の再生状態を残さない。
  m_impl->m_BGMInstance->Stop(true);
  m_impl->m_BGMInstance.reset();
}