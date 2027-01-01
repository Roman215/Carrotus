#include "Episodes/OwnLevel.h"

#include <algorithm>

namespace Carrotus::Episodes
{
	namespace
	{
		constexpr std::string_view ModelLine = "from";
		constexpr std::string_view BeginsLine = "begins";
		constexpr std::string_view NameLine = "name";
		constexpr std::string_view NextLine = "next";
		constexpr std::string_view SecretLine = "secret";
		constexpr std::string_view IsSecretLine = "is secret";
		constexpr std::string_view Empty = "empty";
		constexpr std::string_view AsItIs = "as it is";
		constexpr std::string_view Yes = "yes";

		void SetOrDrop(FLevelText& Text, std::string_view Name, const std::string& Value)
		{
			Value.empty() ? Text.DropWord(Name) : Text.SetWord(Name, Value);
		}
	}

	std::optional<FGameLevel> ReadGameLevel(std::string_view Text)
	{
		const std::size_t Slash = Text.find('/');
		const FEdition* const Edition = FindEdition(Text.substr(0, std::min(Slash, Text.size())));
		const bool bHasFile = Slash != std::string_view::npos && Slash + 1 < Text.size();
		return Edition != nullptr && bHasFile ? std::optional(FGameLevel{Edition->Id, std::string(Text.substr(Slash + 1))}) : std::nullopt;
	}

	std::string WriteGameLevel(const FGameLevel& Level) { return std::string(EditionOf(Level.Edition).Key) + '/' + Level.File; }

	std::optional<FLevelHead> ReadHead(const FLevelText& Text)
	{
		const std::optional<FGameLevel> Model = ReadGameLevel(Text.Word(ModelLine).value_or(std::string()));
		if (!Model)
		{
			return std::nullopt;
		}
		FLevelHead Head;
		Head.Model = *Model;
		Head.bBeginsEmpty = Text.Word(BeginsLine) != AsItIs;
		Head.Name = Text.Word(NameLine).value_or(std::string());
		Head.Next = Text.Word(NextLine).value_or(std::string());
		Head.Secret = Text.Word(SecretLine).value_or(std::string());
		Head.bIsSecret = Text.Word(IsSecretLine) == Yes;
		return Head;
	}

	void WriteHead(const FLevelHead& Head, FLevelText& Text)
	{
		SetOrDrop(Text, NameLine, Head.Name);
		Text.SetWord(ModelLine, WriteGameLevel(Head.Model));
		Text.SetWord(BeginsLine, std::string(Head.bBeginsEmpty ? Empty : AsItIs));
		SetOrDrop(Text, NextLine, Head.Next);
		SetOrDrop(Text, SecretLine, Head.Secret);
		SetOrDrop(Text, IsSecretLine, std::string(Head.bIsSecret ? Yes : std::string_view()));
	}
}
