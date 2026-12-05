#include "../H/FrameMonitor.h"

// 1フレームの段階ごとの処理時間の測定と、FPSのタイトルへの表示、低FPSのログ出力を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::maxで集計区間の最悪の処理時間を求め、std::max_elementで最も長い段階を求める。
#include <cstdio> // swprintf_sで、タイトルとログの文字列を組み立てる。

//========= Framework インクルード=========
#include "Framework/Etc/H/Logger.h"

//========= 初期化関数=========
// 表示先のWindowと基準のタイトルを登録し、集計を始める。
void FrameMonitor::Initialize(HWND windowHandle,const wchar_t* baseTitle)
{
  m_windowHandle = windowHandle;
  m_baseTitle = baseTitle;
  m_windowSeconds = 0.0f;
  m_windowFrames = 0;
  m_windowWorstMilliseconds = 0.0f;
  m_secondsSinceLastLog = FRAME_MONITOR_TABLE::ns_LOG_INTERVAL_SECONDS;
  m_suppressedCount = 0;
}

//========= 測定関数=========
// 1フレームの測定を始める。
void FrameMonitor::BeginFrame()
{
  m_frameStart = std::chrono::steady_clock::now();
  m_phaseStart = m_frameStart;
  m_phaseMilliseconds.fill(0.0f);
}

// 現在の段階の終わりを記録する。
void FrameMonitor::EndPhase(FRAME_PHASE phase)
{
  const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
  m_phaseMilliseconds[static_cast<std::size_t>(phase)] = ToMilliseconds(now - m_phaseStart);
  m_phaseStart = now;
}

// 1フレームの測定を終え、集計とタイトルの更新、低FPSの判定を行う。
void FrameMonitor::EndFrame()
{
  EndPhase(FRAME_PHASE::e_PRESENT);
  const float frame_milliseconds = ToMilliseconds(m_phaseStart - m_frameStart);
  const float frame_seconds = frame_milliseconds * 0.001f;

  // 集計区間へ、このフレームの時間を加える。
  m_windowSeconds += frame_seconds;
  ++m_windowFrames;
  m_windowWorstMilliseconds = std::max(m_windowWorstMilliseconds,frame_milliseconds);

  // 区間が一定の長さに達したら、平均のFPSをタイトルへ表示する。
  if(m_windowSeconds >= FRAME_MONITOR_TABLE::ns_TITLE_UPDATE_SECONDS)UpdateTitle();

  // 前回のログからの時間を進める。
  m_secondsSinceLastLog += frame_seconds;

  // 低FPSに相当する長いフレームなら、内訳をログへ出す。
  if(frame_milliseconds > 1000.0f / FRAME_MONITOR_TABLE::ns_LOW_FPS)WriteSlowFrameLog(frame_milliseconds);
}

//========= 補助関数=========
// 集計区間の平均FPSと、1フレームの平均・最悪の時間を、Windowのタイトルへ表示し、集計区間を新しく始める。
void FrameMonitor::UpdateTitle()
{
  const float average_milliseconds = m_windowSeconds * 1000.0f / static_cast<float>(m_windowFrames);
  const float frames_per_second = static_cast<float>(m_windowFrames) / m_windowSeconds;
  wchar_t buffer[160]{};
  swprintf_s(buffer,L"  |  FPS %.1f  (平均 %.1f ms / 最悪 %.1f ms)",frames_per_second,average_milliseconds,m_windowWorstMilliseconds);
  SetWindowTextW(m_windowHandle,(m_baseTitle + buffer).c_str());

  m_windowSeconds = 0.0f;
  m_windowFrames = 0;
  m_windowWorstMilliseconds = 0.0f;
}

// 低FPSに相当する長いフレームの、段階ごとの内訳と、最も長かった段階を、ログへ出す。
void FrameMonitor::WriteSlowFrameLog(float frameMilliseconds)
{
  // 前回のログから一定の時間が経っていない場合は、ログを出さず、抑制した回数へ加える。
  if(m_secondsSinceLastLog < FRAME_MONITOR_TABLE::ns_LOG_INTERVAL_SECONDS){
    ++m_suppressedCount;
    return;
  }

  // 最も長かった段階を求める。同じ長さの段階がある場合は、先の段階にする。
  const std::size_t longest_index = static_cast<std::size_t>(std::max_element(m_phaseMilliseconds.begin(),m_phaseMilliseconds.end()) - m_phaseMilliseconds.begin());

  wchar_t buffer[512]{};
  swprintf_s(buffer,L"低FPSを検出: 1フレーム %.1f ms (%.1f FPS相当) | %ls %.1f / %ls %.1f / %ls %.1f / %ls %.1f / %ls %.1f ms | 最も長い段階: %ls | 直前のログ以降に抑制した回数: %u",
             frameMilliseconds,1000.0f / frameMilliseconds,
             FRAME_MONITOR_TABLE::ns_PHASE_NAMES[0],m_phaseMilliseconds[0],FRAME_MONITOR_TABLE::ns_PHASE_NAMES[1],m_phaseMilliseconds[1],
             FRAME_MONITOR_TABLE::ns_PHASE_NAMES[2],m_phaseMilliseconds[2],FRAME_MONITOR_TABLE::ns_PHASE_NAMES[3],m_phaseMilliseconds[3],
             FRAME_MONITOR_TABLE::ns_PHASE_NAMES[4],m_phaseMilliseconds[4],FRAME_MONITOR_TABLE::ns_PHASE_NAMES[longest_index],m_suppressedCount);
  Logger::Write(LOG_LEVEL::e_WARNING,LOG_CATEGORY::e_GAME,buffer);
  m_secondsSinceLastLog = 0.0f;
  m_suppressedCount = 0;
}
