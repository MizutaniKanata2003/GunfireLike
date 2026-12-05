#include "../H/InitCheck.h"

// 初期化の成否の判定と、失敗の記録を実装する。

//========= 判定関数=========
// 初期化の結果を判定し、失敗していた場合だけ、エラーとしてログへ記録する。
bool InitCheck::Succeeded(bool isSuccess,LOG_CATEGORY logCategory,std::wstring_view failureMessage)
{
  // 初期化に失敗していた場合だけ、失敗した対象のメッセージをエラーとして記録する。成功時は記録しない。
  if(!isSuccess)Logger::Write(LOG_LEVEL::e_ERROR,logCategory,failureMessage);
  return isSuccess;
}
