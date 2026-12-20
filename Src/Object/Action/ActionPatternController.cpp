#include "ActionController.h"
#include "../../Manager/SceneManager.h"
#include "../Common/AnimationController.h"
#include <string>
#include <memory>
#include <cassert>
#include "ActionPatternController.h"

ActionPatternController::ActionPatternController(int modelId)
    : animation_(std::make_unique<AnimationController>(modelId))
    , action_(std::make_unique<ActionController>(animation_))
    , curActionParam_(ActionParam())
    , updateFunc_([this](void) { UpdateMotionNone(); })
{
}

void ActionPatternController::Update(void)
{
    // 行動更新
    action_->Update();

    // 行動パターン更新
    if (curPatternState_ != -1)
    {
        UpdatePattern();
    }
}

void ActionPatternController::UpdatePattern(void)
{
    prePatternState_ = curPatternState_;

    // 経過時間の取得
    const float delta = SceneManager::GetInstance().GetDeltaTime() * speedPlayBack_;
    if (curActionParam_.activeTiming <= 0.0f)
    {
        curActionParam_.nextStateTime = ((curActionParam_.nextStateTime > 0.0f) ? (curActionParam_.nextStateTime - delta) : 0.0f);
    }
    curActionParam_.activeTiming = ((curActionParam_.activeTiming > 0.0f) ? (curActionParam_.activeTiming - delta) : 0.0f);

    // 更新処理
    updateFunc_();
}

void ActionPatternController::UpdateMotionActive(void)
{
    if (curActionParam_.activeTiming <= 0.0f)
    {
        // 単発行動で実行済み時、処理終了
        if (isActiveAction_)
        {
            bool temp = action_->IsActiveInput();

            // 行動が終了しているか入力する行動で入力時
            if ((curActionParam_.nextStateTime <= 0.0f
                && action_->IsActionEnd())
                || (curActionParam_.isInputAction
                && action_->IsActiveInput()))
            {
                // 次の行動に遷移
                ChangePatternNum();
            }

            return;
        }
        
        // 行動を実行
        isActiveAction_ = true;
        action_->Active(curActionParam_.actionName);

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
}

void ActionPatternController::UpdateMotionEnd(void)
{
    bool isMotionReset = true;


    for (auto& flag : curNextActionFlagFunc_)
    {
        if (!flag.second()) { continue; }

        // -1 は「パターン終了 → 通常移動へ戻る」。リセット対象のままループを抜ける
        if (flag.first == -1) { break; }

        // モーションはリセットせずに次の行動に遷移
        ActiveActionPattern(flag.first);
        isMotionReset = false;
        break;
    }

    // 入力待ち行動で行動終了していないときは処理終了
    if (curActionParam_.isInputAction
        && curActionParam_.nextStateTime > 0.0f)
    {
        return;
    }

    if (isMotionReset)
    {
        // 遷移条件に引っかからなかったらモーション停止
        ResetMotion();
    }
}

ActionPatternController::ActionParam ActionPatternController::CreateActionPatternParam(
    const std::string& actionName, int animationNum, float nextStateTime, float activeTiming, bool isInputAction)
{
    // 行動パターン情報生成
    ActionParam param;
    param.actionName    = actionName;
    param.animationType = animationNum;
    param.activeTiming  = activeTiming;
    param.nextStateTime = nextStateTime;
    param.isInputAction = isInputAction;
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
#endif
        assert(false); // 例外スロー
        return;
    }

    // 行動状態リセット
    curPatternState_ = typePattern;
    curPatternNum_ = -1;
    ChangePatternNum();

    // 終了後の遷移条件
    curNextActionFlagFunc_ = patternList_.at(typePattern)->nextActionFlagFunc;

    // 有効状態に遷移
    updateFunc_ = [this](void) { UpdateMotionActive(); };
}

void ActionPatternController::ResetMotion(void)
{
    curActionParam_ = ActionParam();
    curNextActionFlagFunc_ = {};

    // 行動状態リセット
    curPatternState_ = -1;
    curPatternNum_  = 0;
    isActiveAction_ = false;

    action_->ResetAction();

    // 無効状態に遷移
    updateFunc_ = [this](void) { UpdateMotionNone(); };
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
        // 行動
        ActionParam param = patternList_.at(curPatternState_)->pattern.at(curPatternNum_);
        curActionParam_ = param;

        isAnimationReStart_ = (animation_->GetPlayType() == param.animationType);

        isActiveAction_ = false;
    }

    if (curPatternNum_ >= PATTERN_SIZE)
    {
        // 行動パターン終了時、終了状態に遷移
        updateFunc_ = [this](void) { UpdateMotionEnd(); };
    }
}

void ActionPatternController::SetSpeedPlayBack(float speedPlayBack)
{
    speedPlayBack_ = speedPlayBack;
    action_->SetSpeedPlayBack(speedPlayBack);
    animation_->SetSpeedPlayBack(speedPlayBack);
}