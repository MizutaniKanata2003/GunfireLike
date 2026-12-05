#include "../H/RewardController.h"

// 報酬選択へ入る・抜ける判定、カードのホバーとクリックの更新、選び終えた直後の入力の保護を実装する。

//========= 初期化関数=========
// 報酬の取得数を0へ戻し、カードのボタンの矩形を配置表から設定して、報酬選択を抜ける。
void RewardController::Initialize()
{
  m_acquiredCounts.fill(0);
  m_lastChosenIndex = -1;
  m_wasLastChoiceCapped = false;

  // 配置表のカードの位置と大きさを、ボタンへ設定する。
  for(int card_index = 0; card_index < REWARD_TABLE::ns_CARD_COUNT; ++card_index)
    m_buttons[card_index].Initialize(REWARD_LAYOUT::ns_CARD_POSITIONS[card_index],REWARD_LAYOUT::ns_CARD_SIZE);
  Reset();
}

// 報酬選択を抜け、部屋の進行状態の記録を、初期の状態へ戻す。報酬の取得数は変えない。
void RewardController::Reset()
{
  m_isSelecting = false;
  m_previousPhase = ROOM_PHASE::e_NEEDS_SPAWN;
  m_isInputGuardActive = false;
  m_isGuardFirstFrame = false;
  ClearHover();
}

//========= 更新関数=========
// 部屋の進行状態とカーソルを見て、報酬選択へ入る・抜ける判定を行う。
REWARD_UPDATE_RESULT RewardController::Update(ROOM_PHASE currentPhase,const XMFLOAT2& cursorCanvasPosition,bool isClickTriggered,int keyChoiceIndex)
{
  // 前回の進行状態を取り出し、今回の状態を、次の更新のために記録する。
  const ROOM_PHASE previous_phase = m_previousPhase;
  m_previousPhase = currentPhase;

  // 選択中は、カードのホバーとクリックを更新し、選ばれたカードがあれば、報酬選択を抜ける。
  if(m_isSelecting)return UpdateSelection(cursorCanvasPosition,isClickTriggered,keyChoiceIndex);

  // 出口の開放へ変わった更新だけ、報酬選択へ入る。出口が開いたままの間は、繰り返し入らない。
  if(previous_phase != ROOM_PHASE::e_EXIT_OPEN && currentPhase == ROOM_PHASE::e_EXIT_OPEN){
    m_isSelecting = true;
    return REWARD_UPDATE_RESULT::e_STARTED;
  }
  return REWARD_UPDATE_RESULT::e_NONE;
}

// 選び終えた直後の入力を止めるかを判定する。
bool RewardController::UpdateInputGuard(bool isLeftButtonPressed)
{
  // 選び終えた直後でなければ、止めない。
  if(!m_isInputGuardActive)return false;

  // 選び終えた更新は、押されたキーを、他の操作へ使わせないため止める。
  if(m_isGuardFirstFrame){
    m_isGuardFirstFrame = false;
    return true;
  }

  // 左クリックが押されている間は、選んだクリックが射撃として反応しないよう止め、離された更新で解除する。
  if(isLeftButtonPressed)return true;
  m_isInputGuardActive = false;
  return false;
}

//========= 補助関数=========
// カードのホバーとクリックを更新し、選ばれたカードがあれば、取得数を増やして報酬選択を抜ける。
REWARD_UPDATE_RESULT RewardController::UpdateSelection(const XMFLOAT2& cursorCanvasPosition,bool isClickTriggered,int keyChoiceIndex)
{
  // 範囲内のキーの選択があれば、それを選ばれたカードとして始める。
  int chosen_index = (keyChoiceIndex >= 0 && keyChoiceIndex < REWARD_TABLE::ns_CARD_COUNT) ? keyChoiceIndex : -1;

  // ホバーを解除してから、全てのカードを更新する。
  m_hoveredIndex = -1;

  // 全てのカードのホバーを更新する。複数のカードがクリックされた場合や、キーとクリックが同時の場合は、先に決まった選択を残す。
  for(int card_index = 0; card_index < REWARD_TABLE::ns_CARD_COUNT; ++card_index){
    const bool is_clicked = m_buttons[card_index].Update(cursorCanvasPosition,isClickTriggered);

    // カーソルが乗っているカードの添字を記録する。
    if(m_buttons[card_index].IsHovered())m_hoveredIndex = card_index;

    // クリックされ、まだ選択が決まっていなければ、このカードを選ぶ。
    if(is_clicked && chosen_index < 0)chosen_index = card_index;
  }

  // 選ばれたカードがなければ、選択を続ける。
  if(chosen_index < 0)return REWARD_UPDATE_RESULT::e_NONE;

  // 上限に達した報酬は、取得数を増やさず、呼出側が通貨へ置き換えられるよう記録する。取得数は、上限を超えない。
  m_wasLastChoiceCapped = m_acquiredCounts[chosen_index] >= REWARD_TABLE::ns_MAX_LEVEL;

  // 上限未満の場合だけ、取得数を増やす。
  if(!m_wasLastChoiceCapped)++m_acquiredCounts[chosen_index];

  // 選択を終え、選び終えた直後の入力を止める状態にする。
  m_lastChosenIndex = chosen_index;
  m_isSelecting = false;
  m_isInputGuardActive = true;
  m_isGuardFirstFrame = true;
  ClearHover();
  return REWARD_UPDATE_RESULT::e_FINISHED;
}

// 全てのカードのホバーを解除する。
void RewardController::ClearHover()
{
  m_hoveredIndex = -1;

  // 全てのボタンのホバーを解除する。
  for(UiButton& button : m_buttons)button.ClearHover();
}
