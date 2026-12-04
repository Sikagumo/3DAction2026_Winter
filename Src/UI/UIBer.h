#pragma once
#include "UIBase.h"
#include "../Common/Vector2.h"
#include "../Utility/UtilityMath.h"

class UIBer : public UIBase
{
public:

    /// @brief コンストラクタ
    /// @param uiType UIの種類
    /// @param handle 画像ハンドル
    /// @param pos 画像位置
    /// @param scale 画像スケール
    /// @param isVisibleBackImage 背景画像を表示させるか否か
    /// @param remapRangeLeft 
    /// @param remapRangeRight 
    UIBer(UIBase::UI_TYPE uiType, int handle, const Vector2& pos
        , float scale = 1.0f, int handleBack = -1, bool isVisibleBackImage = true
        , float remapRangeLeft = 0.0f, float remapRangeRight = 1.0f);

    /// @brief デストラクタ
    ~UIBer(void)override = default;

    /// @brief 描画処理
    void Draw(void)override;

    /// @brief バー割合適応
    /// @param rate 割合(0.0～1.0)
    void SetBerRate(float rate) { rate_ = rate; };


private:

    int handleBack_ = -1;

    float rate_ = 0.0f;

    bool isVisibleBackImage_ = true;

    // リマップ範囲
    float remapRangeMin_  = 0.0f; // 左側
    float remapRangeMax_ = 1.0f; // 右側
};