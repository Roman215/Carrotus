#pragma once

#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>

namespace SdlKit
{
	/**
	 * For systems where a program opens no folders of the player's (Android): they pick one in the system's dialog, and the folders in it that the program
	 * looks for are copied into one of its own, while the system shows how far that is.
	 */
	class FFolderCopy
	{
	public:
		/** This system has it, and needs it. */
		static bool IsAvailable();

		/** Asks for the folder. Copied is each folder in it that holds a file by one of these names, however its letters are written, with all that is in it. */
		void Begin(const std::string& Into, std::initializer_list<std::string_view> Marks);
		/** Until its result has been taken. */
		bool IsUnderWay() const { return bUnderWay; }

		enum class EEnd
		{
			Copied,
			/** None of the folders is one the program looks for. */
			NothingFound,
			/** Not all of it could be copied: the rest is not there. */
			Failed,
			/** The player has picked none. */
			GivenUp,
		};
		/** How it has ended, once it has. */
		std::optional<EEnd> TakeEnd();

	private:
		bool bUnderWay = false;
	};
}
