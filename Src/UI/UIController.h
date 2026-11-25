#pragma once
#include <map>
#include <string>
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

	void AddImage(const std::string& type, int handle, const Vector2& pos, float scale = 1.0f);

	void AddBer(int handle, Vector2 offset, float berRateLeft = 0.0f, float berRateRight = 1.0f);

	void ClearAll(void);

	UIBase& GetUI(const std::string& type);


private:

	std::map<std::string, std::unique_ptr<UIBase>> uiList_;

	std::unique_ptr<UIBase> dummyUI_ = nullptr;

	bool IsSuccessFind(const std::string& type);
};