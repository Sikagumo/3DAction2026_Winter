#pragma once
#include <concepts>
#include <functional>
#include <memory>
#include <utility>

/// @brief 行動コマンドの基底
class IActionCommand
{
public:

	virtual ~IActionCommand(void) = default;

	/// @brief 行動の実行(行動有効タイミングで1度だけ呼ばれる)
	virtual void Execute(void) = 0;
};

/// @brief 関数ポインタを包む汎用コマンド
class FunctionActionCommand final : public IActionCommand
{
public:

	FunctionActionCommand(std::function<void(void)> func)
		: func_(std::move(func))
	{
	}

	void Execute(void) override
	{
		if (func_) { func_(); }
	}

private:

	std::function<void(void)> func_;
};

/// @brief 呼び出し可能オブジェクトからコマンドを生成
inline std::unique_ptr<IActionCommand> MakeActionCommand(std::function<void(void)> _func)
{
	return std::make_unique<FunctionActionCommand>(std::move(_func));
}