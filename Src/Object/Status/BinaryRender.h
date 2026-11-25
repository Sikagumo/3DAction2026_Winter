#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

/// @brief メモリ上のバイナリを範囲チェックしながら読む
class BinaryReader
{
public:

	BinaryReader(void) = default;

	BinaryReader(std::vector<char>&& data)
		: data_(std::move(data)) {}


	/// @brief 指定サイズ分を読み込む
	/// @return サイズが足りているか否か
	bool ReadBytes(void* out, size_t size)
	{
		if (pos_ + size > data_.size()) { return false; }

		std::memcpy(out, data_.data() + pos_, size);
		pos_ += size;

		return true;
	}

	template<typename t_Param>
	bool Read(t_Param& out)
	{
		return ReadBytes(&out, sizeof(t_Param));
	}

	/// @brief「長さ(uint16_t) + 本体」の文字列を読み込む
	bool ReadString(std::string& out)
	{
		uint16_t size = 0;

		if (!Read(size)
			|| (pos_ + size) > data_.size()) { return false; }

		out.assign(data_.data() + pos_, size);
		pos_ += size;

		return true;
	}


private:

	std::vector<char> data_;
	size_t pos_ = 0;
};
