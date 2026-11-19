#pragma once
#include <vector>
#include <memory>
#include "../Common/Vector2.h"
#include "../Utility/UtilityMath.h"

class UIBase;

class UIController
{
public:

	UIController(void);

	~UIController(void);

	void Update(void);

	void Draw(void);

	void AddImage(int handle, const Vector2& pos, float scale = 1.0f);

	void AddBer(int handle, Vector2 offset, float berRateLeft = 0.0f, float berRateRight = 1.0f);

	void ClearAll(void);

private:

	std::vector<std::unique_ptr<UIBase>> uiList_;
};