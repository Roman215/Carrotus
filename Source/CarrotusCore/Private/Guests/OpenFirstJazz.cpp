#include "Guests/OpenFirstJazz.h"

#include "FirstJazzPictures.h"
#include "FirstSet.h"
#include "Jazz1/Menus/PlanetScreen.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Mods/HeroLook.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Library/GameFolder.h"
#include "Mods/Characters.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		/** Every level has him the same. */
		constexpr int32 World = 0;
		constexpr int32 Level = 0;
		constexpr int32 Episode = 0;

		/** The number a sound of the first game gets in his set. */
		int32 TakeSound(const Jazz1::FSoundSet& Sounds, uint8 Number, Jazz2::FFirstJazz& Jazz)
		{
			Jazz.Set.Samples.push_back(Number == 0 || Number > Sounds.Waves.size() ? Jazz2::FSample{} : Guests::InSixteenBits(Sounds.Waves[Number - std::size_t{1}]));
			return static_cast<int32>(Jazz.Set.FirstSample + Jazz.Set.Samples.size() - 1);
		}

		void TakeVoice(const Jazz1::FLevel& Played, const Jazz1::FSoundSet& Sounds, Jazz2::FFirstJazz& Jazz)
		{
			Jazz.JumpSound = TakeSound(Sounds, Played.JumpSound, Jazz);
			Jazz.HurtSound = TakeSound(Sounds, Played.HurtSound, Jazz);
			Jazz.WaitSound = TakeSound(Sounds, Played.IdleSound, Jazz);
			Jazz.EndSound = TakeSound(Sounds, Played.EndSound, Jazz);
			Jazz.PlanetSound = TakeSound(Sounds, Jazz1::TravelSound::Planet, Jazz);
			Jazz.LandingSound = TakeSound(Sounds, Jazz1::TravelSound::Landing, Jazz);
		}

		void TakeArms(const Jazz1::FLevel& Played, const Jazz1::FSoundSet& Sounds, Jazz2::FFirstJazz& Jazz)
		{
			constexpr uint8 Bouncing = 4;
			for (std::size_t Number = 0; Number < Jazz.Weapons.size(); ++Number)
			{
				const Jazz1::FShotKind& Kind = Played.ShotKinds[Number];
				Jazz2::FFirstWeapon& Weapon = Jazz.Weapons[Number];
				for (std::size_t Barrel = 0; Barrel < Kind.Sprites.size(); ++Barrel)
				{
					if (Kind.Sprites[Barrel] != 0 && Kind.SpeedsX[Barrel] > 0)
					{
						Weapon.Shots.push_back({Kind.SpeedsX[Barrel] * Jazz1::PixelsPerColumn, Kind.SpeedsY[Barrel]});
					}
				}
				Weapon.bBounces = Kind.Spread == Bouncing;
				Weapon.Sound = TakeSound(Sounds, Kind.Sound, Jazz);
				Weapon.WallSound = TakeSound(Sounds, Kind.HitSound, Jazz);
			}
		}

		/** Puts what a character brings in the place of his own. */
		void Dress(const Jazz1::FHeroLook& Look, const FGameFolder& Folder, Jazz1::FPlayWorld& Played, Jazz1::FMenuPictures& Menu, Jazz1::FSoundSet& Sounds)
		{
			for (const auto& [Number, Sprite] : Look.Sprites)
			{
				Played.Sprites.Sprites[Number] = Sprite;
			}
			Menu.Difficulties = Look.Difficulties.value_or(std::move(Menu.Difficulties));
			Jazz1::FSoundSet Own = Jazz1::LoadSounds(Folder, Look.Sounds, Played.Level.SoundNames, Played.Level.SoundRates, Episode);
			for (std::size_t Index = 0; Index < Own.Waves.size(); ++Index)
			{
				if (!Own.Waves[Index].Samples.empty())
				{
					Sounds.Waves[Index] = std::move(Own.Waves[Index]);
				}
			}
		}

		struct FFrom
		{
			const FGameFolder& Folder;
			const Jazz1::FProgramTables& Tables;
			const Jazz2::FAnimationSet& SecondJazz;
			std::size_t FirstSample = 0;
			std::size_t FirstColour = 0;
			const Jazz1::FHeroLook* Look = nullptr;
		};

		TResult<Jazz2::FFirstJazz> MakeFirstJazz(const FFrom& From)
		{
			/** Between two waits, by the count of the first game's program. */
			constexpr int32 WaitsFor = 0x200;
			const FGameFolder& Folder = From.Folder;
			const Jazz1::FProgramTables& Tables = From.Tables;
			TResult<Jazz1::FPlayWorld> Played = Jazz1::LoadPlayWorld(Folder, Tables, World, Level);
			if (!Played)
			{
				return Played.Error();
			}
			const TResult<Jazz1::FPlayArt> Art = Jazz1::LoadPlayArt(Folder, Played.Value());
			if (!Art)
			{
				return Art.Error();
			}
			TResult<Jazz1::FSoundSet> Sounds = Jazz1::LoadSounds(Folder, Played.Value().Level, Episode);
			if (!Sounds)
			{
				return Sounds.Error();
			}
			TResult<Jazz1::FMenuPictures> Menu = Jazz1::LoadMenuPictures(Folder);
			if (!Menu)
			{
				return Menu.Error();
			}

			Jazz2::FFirstJazz Jazz;
			Jazz.Set.FirstSample = From.FirstSample;
			if (From.Look != nullptr)
			{
				Dress(*From.Look, Folder, Played.Value(), Menu.Value(), Sounds.Value());
				Jazz.Own = From.Look->ColoursInFull.Moved(From.FirstColour);
				Jazz.OnPanel = From.Look->OnPanel;
			}
			Guests::PaintPoses(Played.Value(), From.SecondJazz, From.FirstColour, Jazz);
			Guests::PaintPortraits(Menu.Value(), Jazz);
			Guests::PaintArms(Played.Value(), static_cast<uint8>(Tables.BlastAnimation), From.FirstColour, Jazz);
			TakeVoice(Played.Value().Level, Sounds.Value(), Jazz);
			TakeArms(Played.Value().Level, Sounds.Value(), Jazz);
			std::ranges::transform(std::span(Art.Value().Blocks.Colours).first(Jazz.Colours.size()), Jazz.Colours.begin(), Guests::InAllShades);
			std::ranges::copy(std::span(Tables.FrameSteps).first(Jazz.StepsOfPicture.size()), Jazz.StepsOfPicture.begin());
			Jazz.StandsFor = Played.Value().Level.IdleLimit;
			Jazz.WaitsFor = WaitsFor;
			return Jazz;
		}
	}

	TResult<Jazz2::FFirstJazz> OpenFirstJazz(const FInstalledEdition& FirstGame, const Jazz2::FAnimationLibrary& SecondGame, std::size_t FirstColour, const Mods::FCharacter* Who)
	{
		const FGameFolder Folder = FirstGame.Files();
		const TResult<std::vector<uint8>> Program = Folder.Read(FirstGame.Program.filename().string());
		if (!Program)
		{
			return Program.Error();
		}
		const TResult<Jazz1::FProgramTables> Tables = Jazz1::ReadProgramTables(Program.Value());
		if (!Tables)
		{
			return Tables.Error();
		}
		const TResult<std::shared_ptr<const Jazz2::FAnimationSet>> SecondJazz = SecondGame.ReadSet(Jazz2::AnimationSet::Jazz);
		if (!SecondJazz)
		{
			return SecondJazz.Error();
		}

		const bool bOwn = Who != nullptr && Who->Files != nullptr;
		const TResult<Jazz1::FHeroLook> Look = bOwn ? Jazz1::ReadHeroLook(Folder, *Who->Files) : TResult<Jazz1::FHeroLook>(Jazz1::FHeroLook{});
		if (!Look)
		{
			return Look.Error();
		}
		const std::size_t FirstSample = Guests::FirstSampleOfOthers(SecondGame);
		const auto Make = [&](const FGameFolder& From, const Jazz1::FHeroLook* Its) { return MakeFirstJazz({From, Tables.Value(), *SecondJazz.Value(), FirstSample, FirstColour, Its}); };
		TResult<Jazz2::FFirstJazz> Jazz = Make(Folder, bOwn ? &Look.Value() : nullptr);
		if (Jazz && (Folder.Mods() != nullptr || bOwn))
		{
			TResult<Jazz2::FFirstJazz> Own = Make(Folder.WithoutMods(), nullptr);
			if (!Own)
			{
				return Own.Error();
			}
			Jazz->Set.Own = std::make_shared<const Jazz2::FAnimationSet>(std::move(Own->Set));
		}
		return Jazz;
	}
}
