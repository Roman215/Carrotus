#pragma once

#include "Foundation/Types.h"

#include <cstring>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

namespace Carrotus
{
	/** Goes over a saved game's contents in their order: the same routine writes them and reads them. */
	class FPlainWriter
	{
	public:
		static constexpr bool bReads = false;

		template <typename T>
		void Plain(const T& Value)
		{
			static_assert(std::is_trivially_copyable_v<T>);
			const auto* const From = reinterpret_cast<const uint8*>(&Value);
			Bytes.insert(Bytes.end(), From, From + sizeof(T));
		}

		void Text(const std::string& Value) { List(Value); }

		template <typename TList>
		void List(const TList& Values)
		{
			static_assert(std::is_trivially_copyable_v<typename TList::value_type>);
			Plain(static_cast<uint32>(Values.size()));
			const auto* const From = reinterpret_cast<const uint8*>(Values.data());
			Bytes.insert(Bytes.end(), From, From + Values.size() * sizeof(typename TList::value_type));
		}

		std::vector<uint8> Bytes;
	};

	class FPlainReader
	{
	public:
		static constexpr bool bReads = true;

		explicit FPlainReader(std::span<const uint8> InBytes) : Bytes(InBytes) {}

		template <typename T>
		void Plain(T& Value)
		{
			static_assert(std::is_trivially_copyable_v<T>);
			Take(&Value, sizeof(T));
		}

		void Text(std::string& Value) { List(Value); }

		template <typename TList>
		void List(TList& Values)
		{
			uint32 Count = 0;
			Plain(Count);
			if (Count > Bytes.size() / sizeof(typename TList::value_type))
			{
				bFailed = true;
				return;
			}
			Values.resize(Count);
			Take(Values.data(), Count * sizeof(typename TList::value_type));
		}

		bool Ok() const { return !bFailed; }

	private:
		void Take(void* To, std::size_t Size)
		{
			if (bFailed || Size > Bytes.size())
			{
				bFailed = true;
				return;
			}
			if (Size != 0)
			{
				std::memcpy(To, Bytes.data(), Size);
			}
			Bytes = Bytes.subspan(Size);
		}

		std::span<const uint8> Bytes;
		bool bFailed = false;
	};
}
