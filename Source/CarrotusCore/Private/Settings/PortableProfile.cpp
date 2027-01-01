#include "Settings/PortableProfile.h"

#include "Foundation/FolderMoves.h"
#include "Foundation/PathText.h"
#include "Foundation/WholeFiles.h"

#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace Carrotus
{
	namespace
	{
		namespace fs = std::filesystem;

		constexpr const char* MarkName = ".profile-imported";
		constexpr const char* CopiesName = ".profile-import";

		FError Problem(const char* Action, const fs::path& Path, const std::error_code& Error)
		{
			return MakeError(std::string(Action) + " " + PathText(Path) + ": " + Error.message());
		}

		/**
		 * Files on their way into a portable folder. All are copied aside before the first takes its place, so that a copy cut
		 * short, by a power cut or a drive pulled out, leaves none in a place where the next start would keep it.
		 */
		class FProfileCopy
		{
		public:
			explicit FProfileCopy(const fs::path& Portable) : Aside(Portable / CopiesName) {}

			std::optional<FError> Begin()
			{
				std::error_code Error;
				fs::remove_all(Aside, Error);
				if (!Error)
				{
					fs::create_directory(Aside, Error);
				}
				return Error ? std::optional(Problem("cannot make", Aside, Error)) : std::nullopt;
			}

			/** Copies a file aside, unless the portable folder has one of its name. */
			std::optional<FError> CopyFile(const fs::path& From, const fs::path& To)
			{
				std::error_code Error;
				const fs::file_type There = fs::symlink_status(To, Error).type();
				if (There == fs::file_type::none)
				{
					return Problem("cannot look at", To, Error);
				}
				if (There == fs::file_type::directory)
				{
					return Problem("cannot copy to", To, std::make_error_code(std::errc::is_a_directory));
				}
				if (There != fs::file_type::not_found)
				{
					return std::nullopt;
				}
				fs::path Copy = Aside / std::to_string(Copies.size());
				if (!fs::copy_file(From, Copy, Error))
				{
					return Problem("cannot copy", From, Error);
				}
				Copies.push_back({std::move(Copy), To});
				return std::nullopt;
			}

			std::optional<FError> CopyFolder(const fs::path& From, const fs::path& To)
			{
				std::error_code Error;
				if (!fs::exists(From, Error))
				{
					return Error ? std::optional(Problem("cannot look at", From, Error)) : std::nullopt;
				}
				// A folder of saves may be a link to where the player keeps them.
				fs::recursive_directory_iterator Entry(From, fs::directory_options::follow_directory_symlink, Error);
				for (; !Error && Entry != fs::recursive_directory_iterator(); Entry.increment(Error))
				{
					const fs::path& Path = Entry->path();
					std::error_code Unread;
					const fs::file_type Kind = Entry->status(Unread).type();
					if (Kind == fs::file_type::none)
					{
						return Problem("cannot look at", Path, Unread);
					}
					// What ReplaceWholeFile was writing when it was cut short is no save.
					if (Kind != fs::file_type::regular || Path.extension() == ".new")
					{
						continue;
					}
					if (std::optional<FError> Failed = CopyFile(Path, To / Path.lexically_relative(From)))
					{
						return Failed;
					}
				}
				return Error ? std::optional(Problem("cannot read", From, Error)) : std::nullopt;
			}

			std::optional<FError> PutInPlace()
			{
				for (const FFolderMove& Copy : Copies)
				{
					std::error_code Error;
					fs::create_directories(Copy.To.parent_path(), Error);
					if (Error)
					{
						return Problem("cannot make", Copy.To.parent_path(), Error);
					}
					const TResult<bool> Put = PutNewFile(Copy.From, Copy.To);
					if (!Put)
					{
						return Put.Error();
					}
					if (*Put)
					{
						Placed.push_back(Copy.To);
					}
				}
				return std::nullopt;
			}

			/** Removes what is aside and, where they are not to stay, the files in place. */
			void End(bool bPlacedStay)
			{
				std::error_code Error;
				fs::remove_all(Aside, Error);
				for (std::size_t Index = 0; !bPlacedStay && Index < Placed.size(); ++Index)
				{
					fs::remove(Placed[Index], Error);
				}
			}

		private:
			fs::path Aside;
			std::vector<FFolderMove> Copies;
			std::vector<fs::path> Placed;
		};
	}

	TResult<bool> CopyIntoPortable(const FPlayerProfile& User, const FPlayerProfile& Portable)
	{
		const fs::path Mark = Portable.Settings / MarkName;
		std::error_code Error;
		if (fs::is_regular_file(Mark, Error))
		{
			return false;
		}
		FProfileCopy Copy(Portable.Settings);
		std::optional<FError> Failed = Copy.Begin();
		if (!Failed && fs::exists(User.SettingsFile(), Error))
		{
			Failed = Copy.CopyFile(User.SettingsFile(), Portable.SettingsFile());
		}
		if (!Failed && Error)
		{
			Failed = Problem("cannot look at", User.SettingsFile(), Error);
		}
		if (!Failed)
		{
			Failed = Copy.CopyFolder(User.Saves, Portable.Saves);
		}
		if (!Failed)
		{
			Failed = Copy.PutInPlace();
		}
		if (!Failed)
		{
			Failed = ReplaceWholeFile(Mark, {});
		}
		Copy.End(!Failed);
		if (Failed)
		{
			return *std::move(Failed);
		}
		return true;
	}
}
