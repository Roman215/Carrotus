#include "Support/Jazz1Game.h"

namespace Carrotus::Tests
{
	FJazz1Game OpenJazz1(EEdition Edition)
	{
		const FInstalledEdition* const Found = PlayerGames().Find(Edition);
		REQUIRE(Found != nullptr);
		FJazz1Game Game{FGameFolder(Found->Folder()), {}};
		const TResult<std::vector<uint8>> Program = Game.Folder.Read(Found->Program.filename().string());
		REQUIRE(Program);
		const TResult<Jazz1::FProgramTables> Tables = Jazz1::ReadProgramTables(Program.Value());
		REQUIRE(Tables);
		Game.Tables = Tables.Value();
		return Game;
	}
}
