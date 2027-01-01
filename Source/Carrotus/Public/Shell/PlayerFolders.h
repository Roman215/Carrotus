#pragma once

#include "CoreMinimal.h"

#include <filesystem>
#include <span>

/**
 * Carrotus's folder among the user's settings, in the one Romasters' ports share, or the folder Portable beside a package's
 * program (Settings/PlayerProfile.h); the app's own folder on Android's shared storage. A package's first call moves what an
 * earlier version kept elsewhere, or copies it into Portable.
 */
CARROTUS_API FString PlayerSettingsFolder();

/** The folder that has their mods and own files, and where the game's are put out for them. */
CARROTUS_API FString PlayerModsFolder();

/** Its folder for the player's saves. */
CARROTUS_API FString PlayerSavesFolder();

/**
 * Folder made, and the folders above it, for the player to copy files into. On Android a computer reaches the app's own
 * folder over USB and finds there only what the app made, open to the shared storage's group, as the app's folders are not.
 */
CARROTUS_API void MakePlayerFolder(const FString& Folder);

/** A path as the core's file reading takes it. */
CARROTUS_API std::filesystem::path ToPath(const FString& Path);

/** A path of the core's as the engine takes it. */
CARROTUS_API FString ToText(const std::filesystem::path& Path);

/**
 * Writes a file whole, its folder made first: a new file put in the old one's place, so a write cut short leaves the
 * old one. False, and the reason logged, when it cannot be written.
 */
CARROTUS_API bool WriteFileWhole(const FString& Path, std::span<const uint8> Bytes);
