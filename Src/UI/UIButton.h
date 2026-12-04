#pragma once
#include "UIBase.h"
#include "../Common/Vector2.h"
#include "../Utility/UtilityMath.h"

class UIButton : public UIBase
{
public:

    /// @brief コンストラクタ
    /// @param uiType UIの種類
    /// @param handle 画像ハンドル
    /// @param pos 画像位置
    /// @param scale 画像スケール
    UIButton(UIBase::UI_TYPE uiType, int handle, const Vector2& pos, float scale = 1.0f);

    /// @brief デストラクタ
    ~UIButton(void)override = default;

    /// @brief 更新処理
    void Update(void)override;

    /// @brief 描画処理
    void Draw(void)override;


private:

    int handleBack_ = -1;
};