#pragma once

#include "GameFiles.h"
#include "GameSound.h"
#include "Jazz2/Mods/Card.h"
#include "Jazz2/Mods/Look.h"
#include "Mods/Characters.h"
#include "Shell/ShellHost.h"

#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The characters that the player or a mod has made; without the first game nobody who plays like its Jazz. What they look and sound like is read when it is first asked for. */
	class FOwnCharacters
	{
	public:
		/** Files and sound outlive it. */
		FOwnCharacters(const FGameFiles& InFiles, FGameSound& InSound, const IShellHost& Host);

		/** Each has a number from 1 on; 0 is nobody, and stands for a name of one who is not there today. */
		int32 Count() const { return Cast.Count(); }
		int32 NumberOf(std::string_view Key) const { return Cast.NumberOf(Key); }
		const Mods::FCast& All() const { return Cast; }

		/** The rest is for numbers from 1 on. */
		const Mods::FCharacter& Who(int32 Number) const { return *Cast.Get(Number); }
		/** It stays where it is. */
		const FCard& CardOf(int32 Number);
		/** Also for 0. Nothing for nobody, and for one who looks and sounds like the rabbit they play like. */
		std::shared_ptr<const FLook> LookOf(int32 Number);

	private:
		const FSetsColours& Colours();
		/** Who plays like the first game's Jazz, or he himself where they have nothing but another name. Nothing if they cannot be read. */
		std::shared_ptr<const FFirstJazz> FirstJazzOf(int32 Number);

		const FGameFiles& Files;
		FGameSound& Sound;
		Mods::FCast Cast;
		std::optional<FInstalledEdition> FirstGame;
		std::optional<FSetsColours> ColoursRead;
		std::vector<std::optional<FCard>> Cards;
		std::vector<std::shared_ptr<const FLook>> Looks;
		std::vector<std::shared_ptr<const FFirstJazz>> Jazzes;
	};
}
