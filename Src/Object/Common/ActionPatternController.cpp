#include "../../Manager/SceneManager.h"
#include "ActionController.h"
#include "AnimationController.h"
#include <string>
#include <memory>
#include <cassert>
#include "ActionPatternController.h"

ActionPatternController::ActionPatternController(std::unique_ptr<ActionController>& action, std::unique_ptr<AnimationController>& animation)
    : action_(action)
    , animation_(animation)
    , curActionParam_(ActionParam())
    , updateFunc_([this]() { UpdateMotionNone(); })
{
}

void ActionPatternController::Update(void)
{
    if (curPatternState_ == -1) { return; }

    prePatternState_ = curPatternState_;

    // 更新処理
    updateFunc_();
}

void ActionPatternController::UpdateMotionActive(void)
{
    float delta = SceneManager::GetInstance().GetDeltaTime();

    if (curActionParam_.nextStateTime <= 0.0f
        && action_->IsActionEnd()
        && isActiveAction_)
    {
        // 次の行動に遷移
        ChangePatternNum();
    }

    if (!isActiveAction_ && curActionParam_.activeTiming <= 0.0f)
    {
        // 行動を実行
        isActiveAction_ = true;
        action_->Active(curActionParam_.actionNum);

        // アニメーションを再生・再度再生
        if (isAnimationReStart_)
        {
            animation_->ReStart();
        }
        else
        {
            animation_->Play(patternList_.at(curPatternState_)->pattern.at(curPatternNum_).animationType, false);
        }
    }

    // タイマー減少処理
    curActionParam_.activeTiming = ((curActionParam_.activeTiming > 0.0f) ? (curActionParam_.activeTiming - delta) : 0.0f);
    curActionParam_.nextStateTime = ((curActionParam_.nextStateTime > 0.0f) ? (curActionParam_.nextStateTime - delta) : 0.0f);
}

void ActionPatternController::UpdateMotionEnd(void)
{
    bool isMotionReset = true;

    for (auto& flag : curNextActionFlagFunc_)
    {
        if (!flag.second()) { continue; }

        // モーションはリセットせずに次の行動に遷移
        ActiveActionPattern(flag.first);
        isMotionReset = false;

        break;
    }

    if (isMotionReset)
    {
        // 遷移条件に引っかからなかったらモーション停止
        MotionReset();
    }
}

ActionPatternController::ActionParam ActionPatternController::CreateActionPatternParam(int actionNum, int animationNum, float activeTiming, float nextStateTime)
{
    // 行動パターン情報生成
    ActionParam param;
    param.actionNum = actionNum;
    param.animationType = animationNum;
    param.activeTiming = activeTiming;
    param.nextStateTime = nextStateTime;
    return param;
}

void ActionPatternController::SetActionPattern(int type
    , ActionPatternController::ActionParamList patternActions
    , std::map<int, std::function<bool(void)>> nextActionFlagFuncList)
{
    if (type <= -1) { return; }

    // 行動パターン登録処理
    std::unique_ptr<PatternParam> param = std::make_unique<PatternParam>();
    param->nextActionFlagFunc = std::move(nextActionFlagFuncList);
    for (auto& action : patternActions)
    {
        param->pattern.emplace_back(action);
    }

    patternList_.emplace(type, std::move(param));
}

void ActionPatternController::ActiveActionPattern(int typePattern)
{
    if (typePattern == -1) { return; }

    const auto it = patternList_.find(typePattern);
    if (it == patternList_.end())
    {
#ifdef _DEBUG
        std::string text = "\n行動パターンが未割当です。登録しようとした番号:";
        text += std::to_string(typePattern);
        OutputDebugString(text.c_str());
        assert(false); // 例外スロー
#endif
        return;
    }

    // 行動状態リセット
    curPatternState_ = typePattern;
    curPatternNum_ = -1;
    ChangePatternNum();

    // 終了後の遷移条件
    curNextActionFlagFunc_ = patternList_.at(typePattern)->nextActionFlagFunc;

    // 行動呼び出し
    action_->Active(typePattern);

    // 有効状態に遷移
    updateFunc_ = [this]() { UpdateMotionActive(); };
}

void ActionPatternController::MotionReset(void)
{
    curActionParam_ = ActionParam();
    curNextActionFlagFunc_ = {};

    // 行動状態リセット
    curPatternState_ = -1;
    curPatternNum_  = 0;
    isActiveAction_ = false;

    // 無効状態に遷移
    updateFunc_ = [this]() { UpdateMotionNone(); };
}

bool ActionPatternController::GetIsActiveMotionEnd(void) const
{
    return (curPatternNum_ != prePatternState_
        && curPatternNum_ == -1);
}

int ActionPatternController::GetCurPatternMax(void) const
{
    if (curPatternState_ == -1) { return 0; }

    const int PATTERN_SIZE = static_cast<int>(patternList_.at(curPatternState_)->pattern.size());
    return PATTERN_SIZE;
}

void ActionPatternController::ChangePatternNum(void)
{
    const size_t PATTERN_SIZE = patternList_.at(curPatternState_)->pattern.size();

    if (++curPatternNum_ < PATTERN_SIZE)
    {
        // 行動管理
        ActionParam param = patternList_.at(curPatternState_)->pattern.at(curPatternNum_);
        curActionParam_.actionNum     = param.actionNum;
        curActionParam_.activeTiming  = param.activeTiming;
        curActionParam_.nextStateTime = param.nextStateTime;

        isAnimationReStart_ = (animation_->GetPlayType() == param.animationType);

        isActiveAction_ = false;
    }

    if (curPatternNum_ >= PATTERN_SIZE)
    {
        // 行動パターン終了時、終了状態に遷移
        updateFunc_ = [this]() { UpdateMotionEnd(); };
    }
}