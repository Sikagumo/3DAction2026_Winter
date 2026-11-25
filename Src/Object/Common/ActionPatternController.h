#pragma once
#include <vector>
#include <map>
#include <memory>
#include <functional>

class ActionController;
class AnimationController;

class ActionPatternController
{
public:

    // 行動のパラメータ
    struct ActionParam
    {
        // 行動の番号
        int actionNum = -1;

        // アニメーションの番号
        int animationType = -1;

        // 行動有効までの時間
        float activeTiming = 0.0f;

        // 次の行動までの時間
        float nextStateTime = 0.0f;
    };

    using ActionParamList = std::vector<ActionParam>;

    // 1モーションの処理
    struct PatternParam
    {
        // 行動
        ActionParamList pattern = {};

        // 遷移可能なモーション番号と発動条件
        std::map<int, std::function<bool(void)>> nextActionFlagFunc = {};
    };

    /// @brief コンストラクタ
    /// @param action 行動管理クラス
    /// @param animation アニメーション管理クラス
    ActionPatternController(std::unique_ptr<ActionController>& action, std::unique_ptr<AnimationController>& animation);

    /// @brief デストラクタ
    ~ActionPatternController(void) = default;

    /// @brief モーション更新処理
    void Update(void);

    /// @brief 行動パターン管理情報生成
    /// @param actionNum 行動番号
    /// @param animationNum アニメーション番号
    /// @param activeTiming 有効
    /// @param nextStateTime 次の行動までの時間
    static ActionParam CreateActionPatternParam(int actionNum, int animationNum, float activeTiming, float nextStateTime);

    /// @brief パターン割り当て
    /// @param type パターンの種類
    /// @param patternActions 各行動パラメータのタイミング
    /// @param nextStateActionFlagFuncList 遷移可能なモーション番号と発動条件のリスト
    void SetActionPattern(int type, ActionParamList patternActions
        , std::map<int, std::function<bool(void)>> nextActionFlagFuncList);

    /// @brief パターン呼び出し処理
    /// @param typePattern 指定のパターン番号
    void ActiveActionPattern(int typePattern);

    /// @brief 現在のモーションをリセット
    void MotionReset(void);

    /// @brief モーションが完全に終了したか否か
    bool GetIsActiveMotionEnd(void)const;

    /// @brief モーションが進んだか否か
    bool GetIsChangeMotionState(void)const { return (curPatternNum_ > prePatternNum_); }

    /// @brief 再生中のパターン番号を取得
    int GetCurPatternState(void)const { return curPatternState_; } // 現在フレーム
    int GetPrePatternState(void)const { return prePatternState_; } // 前フレーム

    /// @brief 現在パターン進行値を取得
    int GetCurPatternNum(void)const { return curPatternNum_; }
    
    /// @brief 再生中のパターンの最大数取得
    int GetCurPatternMax(void)const;


private:

    // 行動管理クラス
    std::unique_ptr<ActionController>& action_;

    // アニメーション管理クラス
    std::unique_ptr<AnimationController>& animation_;

    std::map<int, std::unique_ptr<PatternParam>> patternList_;

    // 更新処理
    std::function<void(void)> updateFunc_;

    // 現在の行動パターン番号
    int curPatternState_ = -1;
    int prePatternState_ = -1;

    // 現在の行動パターン進行
    int curPatternNum_ = 0;
    int prePatternNum_ = 0;

    // 行動を実行済みか否か
    bool isActiveAction_ = false;

    ActionParam curActionParam_;

    // 同一アニメーションを再生するか否か
    bool isAnimationReStart_ = false;

    // 次のモーションの遷移条件
    std::map<int, std::function<bool(void)>> curNextActionFlagFunc_;


    void ChangePatternNum(void);

    /// @brief 行動処理
    void UpdateMotionNone(void){}; // 無効中の処理
    void UpdateMotionActive(void); // 実行中の処理
    void UpdateMotionEnd(void);    // 終了時の処理
};