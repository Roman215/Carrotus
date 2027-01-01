#include "Mods/CharacterContent.h"

#include "Guests/BonusGuest.h"
#include "Jazz1/Mods/GameContent.h"
#include "Jazz2/Mods/GameContent.h"
#include "Jazz2/Mods/Look.h"

namespace Carrotus::Mods
{
	std::vector<FContentPart> CharacterContent(EPlaysLike Base, const FHomes& Homes)
	{
		if (!Homes.Of(Base))
		{
			return {};
		}
		if (Base == EPlaysLike::FirstJazz)
		{
			return Jazz1::CharacterContent(*Homes.First);
		}
		std::vector<FContentPart> Parts = Jazz2::CharacterContent(*Homes.Second, Jazz2::RabbitOf(FCharacter{.Base = Base}));
		Parts.push_back([Base, First = Homes.First] {
			FContent Content;
			const std::optional<FGameFolder> Folder = First ? std::optional(FGameFolder(First->Folder())) : std::nullopt;
			if (std::optional<FGamePicture> Sheet = BonusSheetOf(Base, Folder ? &*Folder : nullptr))
			{
				Content.Pictures.push_back(std::move(*Sheet));
			}
			return Content;
		});
		return Parts;
	}

	std::unique_ptr<FPutOut> PutOutCharacter(const std::filesystem::path& Folder, std::string_view Name, EPlaysLike Base, const FHomes& Homes)
	{
		// Its own file comes last: a folder is a character's once everything is in it.
		return std::make_unique<FPutOut>([Base, Homes] { return CharacterContent(Base, Homes); }, Folder, FContentFile{std::string(CharacterFile), WriteCharacter(Name, Base)});
	}

	FToShare ToShare(const FCharacter& Who, const FHomes& Homes, const std::filesystem::path& Player, const std::string& Mod)
	{
		return {.From = Who.Folder,
			.To = FolderOfCharacters(Player, Mod) / Who.Folder.filename(),
			.Content = [Base = Who.Base, Homes] { return CharacterContent(Base, Homes); },
			.Along = std::string(CharacterFile),
			.bOwnColours = true};
	}
}
