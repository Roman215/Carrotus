#include "Support/Jazz2Game.h"
#include "Support/OracleDigest.h"

#include <array>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	struct FPlayedLevel
	{
		std::string_view Level;
		uint32 Seed;
		EGameMode Mode;
		int32 Difficulty;
		/** Who plays; 0 for nobody. */
		std::array<int32, 2> Characters;
		/** The tile the players are put to at the start, armed and with the boss awake; below 0 they start where the level does. */
		std::array<int32, 2> Place;
		/** Fewer than all where play leaves the level with the last of them. */
		int32 Steps;
		std::string_view Digest;
		/** A boss that no level has, in place of what is at the tile; 0 for none. */
		uint8 Boss = 0;
	};

	constexpr std::size_t AllSteps = 500;

	/** The original's values, made by the oracle. */
	constexpr std::array PlayedLevels = std::to_array<FPlayedLevel>({
		{"70's grove", 1, EGameMode{0}, 1, {0x59, 0x00}, {-1, -1}, 500, "5e902c7a8e18ae5e08a4ea48bd167cb6c8068548"},
		{"abattle1", 2, EGameMode{2}, 2, {0x3d, 0x37}, {-1, -1}, 500, "2f4712dd5dd3aeb6210936419206cd3d29ed3905"},
		{"arace1", 3, EGameMode{3}, 3, {0x37, 0x59}, {-1, -1}, 500, "34c0e56bc35e3ebf41ab64d25b6bb897f936cf6b"},
		{"battle1", 4, EGameMode{2}, 0, {0x59, 0x3d}, {-1, -1}, 500, "97a26f12f21f7e03bd2db8d550c73c3723489443"},
		{"battle2", 5, EGameMode{2}, 1, {0x3d, 0x37}, {-1, -1}, 500, "9e506ecc97809694069bf141284806c119fa5510"},
		{"battle3", 6, EGameMode{2}, 2, {0x37, 0x59}, {-1, -1}, 500, "c6280367b68a11a4d86e4b2af422c90ad1f45869"},
		{"battlea", 7, EGameMode{2}, 3, {0x59, 0x3d}, {-1, -1}, 500, "1bfc95049e3d756615a13fca79f888085077006c"},
		{"bbswing", 8, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "9a06db5ec1a21a0aca8c5e2606ea32efc1a08b07"},
		{"bbswinga", 9, EGameMode{0}, 1, {0x37, 0x00}, {-1, -1}, 500, "5036bb34e5dd3534c52e22bb6ee4c974dc12bf40"},
		{"beach", 10, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "c020fe516e01aa0b8d5f9155dd29902820f55f66"},
		{"beach2", 11, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "645b669b919f16f04596315ebc4982194590759b"},
		{"bocarrot", 12, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "410aebac5b9bb147ff89583483cb4f46db913730"},
		{"capture1", 13, EGameMode{5}, 1, {0x59, 0x3d}, {-1, -1}, 500, "1aef4cc19af8a67aed97ca710c5fce45ba483f43"},
		{"capture2", 14, EGameMode{5}, 2, {0x3d, 0x37}, {-1, -1}, 500, "6abb4805be2f4d36c4c98944b731eefa62a23e60"},
		{"capture3", 15, EGameMode{5}, 3, {0x37, 0x59}, {-1, -1}, 500, "b8f04a2d577b040b183d44efcf819c2972ca8004"},
		{"capture4", 16, EGameMode{5}, 0, {0x59, 0x3d}, {-1, -1}, 500, "a72432b54c30afb1e9f79d62cba5a2d12c963c57"},
		{"carrot", 17, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "23a6034d321125a8607995fb69883310acdc86b6"},
		{"carrot1", 18, EGameMode{1}, 2, {0x37, 0x59}, {-1, -1}, 500, "0dbc97c933e08d9ded56f079f26817128800bcd0"},
		{"carrot1n", 19, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "45d5116e350e0c4100b766557d4c50131e6ce1ec"},
		{"castle1", 20, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "0c6d45423550f16c7c8528c78d41a5e6d95d11b0"},
		{"castle1n", 21, EGameMode{0}, 1, {0x37, 0x00}, {-1, -1}, 500, "a4a6f2d83565e31479dec5912c906a57a552d462"},
		{"colon1", 22, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "3b28aaa6923a00497a146aaa52a4535dc415e250"},
		{"colon2", 23, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "5070b3bffb33d2d25166414405119c6a65dbcde2"},
		{"creamclone", 24, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "66962d696eb387fc27e958223c9b82d1f20d208a"},
		{"damn", 25, EGameMode{0}, 1, {0x59, 0x00}, {-1, -1}, 500, "aa679c932e6d892ae07cdb460bc5fd6d4653969d"},
		{"damn2", 26, EGameMode{0}, 2, {0x3d, 0x00}, {-1, -1}, 500, "90febd2a3b3539fa809ce8c95f8b3d10f7c4dc96"},
		{"ddash2", 27, EGameMode{0}, 3, {0x37, 0x00}, {-1, -1}, 500, "ab8b25262defc259875a8bcdec9f40d0c2b94534"},
		{"diam001", 28, EGameMode{0}, 0, {0x59, 0x00}, {-1, -1}, 500, "8a35ff6b01dacdfb63a87207b28d964239dd9aa1"},
		{"diam1", 29, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "cdf10715dfaf5038d64ed473f8ba4b5749567960"},
		{"diam3", 30, EGameMode{1}, 2, {0x37, 0x59}, {-1, -1}, 500, "064274f9603c51e71579cbab0ba78b880f0b292d"},
		{"diamsecr", 31, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "8f37e5072ba4a802501822053f52470b2f013389"},
		{"dinolab1", 32, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "ec4cee6f106acb915eb94b14fd64e57d14591966"},
		{"easter1", 33, EGameMode{0}, 1, {0x37, 0x00}, {-1, -1}, 500, "41cef632fc777ac6f1d54f2733881ad47dfe3ac6"},
		{"easter2", 34, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "0e2431e45bfac5d0440b35f75e2005dc914ad07d"},
		{"easter3", 35, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "5881808926fe0f7125c2fae8ed116da611aa97a5"},
		{"elechaos", 36, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "9d29952ac91aaf9866892268ec4064cff7fd3979"},
		{"falkenrace", 37, EGameMode{3}, 1, {0x59, 0x3d}, {-1, -1}, 500, "5f637564185e5c9cce993764e965b0ceace58f65"},
		{"fastrace3", 38, EGameMode{3}, 2, {0x3d, 0x37}, {-1, -1}, 500, "ddd08ffc628b81cc86b6f908fcbbc7e5ba95d40f"},
		{"funky chicken", 39, EGameMode{0}, 3, {0x37, 0x00}, {-1, -1}, 500, "bb8f19bbaee407474e95f5cd2650e105978d87f9"},
		{"garglair", 40, EGameMode{0}, 0, {0x59, 0x00}, {-1, -1}, 500, "0ad19fa8c151c7ec44a10e806184fa8ef84cdeef"},
		{"guess", 41, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "e09f856a4c3d75960b1c5211178f0281fcfaca7f"},
		{"haunted1", 42, EGameMode{1}, 2, {0x37, 0x59}, {-1, -1}, 500, "4267adfbcaf74ea3f86a4ad7ef03b55eb67f2942"},
		{"haunted2", 43, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "fcdcec2d5f4b058a15db6f78b4d79fb7ab388957"},
		{"haunted3", 44, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "825e6a0ee8d12a1c14ed4411e2a9c16333d91b4c"},
		{"hell", 45, EGameMode{0}, 1, {0x37, 0x00}, {-1, -1}, 500, "9fb4dd7a50275d60058ff1b9e666080e1340b3b8"},
		{"hell2", 46, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "ad4db4ed454c75fae81ff5972239b9f01a3262db"},
		{"jung1", 47, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "11f450d65d09cfdd40c3c1d23b793ef9a3448a74"},
		{"jung2", 48, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "c6dd0e4bd6d7fb0153a4b08a187c1f1105beef71"},
		{"labrat1", 49, EGameMode{0}, 1, {0x59, 0x00}, {-1, -1}, 500, "6cbf2081fe21ed6638b98f266311e408df805db8"},
		{"labrat2", 50, EGameMode{0}, 2, {0x3d, 0x00}, {-1, -1}, 500, "d3d0b8e0f8810ceb21858759dd8729a0ea09f9c9"},
		{"labrat3", 51, EGameMode{0}, 3, {0x37, 0x00}, {-1, -1}, 500, "fdb819e0cc8ec058eb24074126899ee51f00400f"},
		{"medivo1", 52, EGameMode{0}, 0, {0x59, 0x00}, {-1, -1}, 500, "9dd9f3e0473c2e9a4c362dd1eb7ca0d7c6b2f9b6"},
		{"medivo2", 53, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "4b0c5cb1122afdb235a067d1c86f9f5ef44f21a7"},
		{"meztrs01", 54, EGameMode{4}, 2, {0x37, 0x59}, {-1, -1}, 500, "890f2fe5e5b9e14d4c532a62e59c8357ef8de462"},
		{"meztrs02", 55, EGameMode{4}, 3, {0x59, 0x3d}, {-1, -1}, 500, "10524939226602e80f23c335232a1c1da03a677d"},
		{"ml_qob", 56, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "c3591648ed510aa63fc1dc1d29b25804b5dca369"},
		{"ml_qobcred", 58, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "03402f7da8c085b47d640c23a66731025fb610a9"},
		{"ml_qobmenu", 59, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "e90f20b5951659f7b665e8b63e07e8f6413aac7e"},
		{"ml_qobonus", 60, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "92a465269815de05976de3d445a9fe5bb960ad1d"},
		{"ml_qobpuke", 61, EGameMode{0}, 1, {0x59, 0x00}, {-1, -1}, 500, "97ef25086f99c6a162001fbad75e8e874cb6c9a2"},
		{"ml_sting", 62, EGameMode{0}, 2, {0x3d, 0x00}, {-1, -1}, 500, "31950d952824499e2473bfd6ae99818f11e8f5f5"},
		{"peachb", 63, EGameMode{0}, 3, {0x37, 0x00}, {-1, -1}, 500, "a06011e4183651dd19970a45a8641f059a8b520d"},
		{"phils1", 64, EGameMode{0}, 0, {0x59, 0x00}, {-1, -1}, 500, "5ace5f924f52e3aa91efdfc81c9f73b7464f148d"},
		{"psych1", 65, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "2d4afb5ee0cbfee76ebc49f0c97cda3c3800d78e"},
		{"psych2", 66, EGameMode{1}, 2, {0x37, 0x59}, {-1, -1}, 500, "4b70a4dd1a91a1679b482e8fcf4a3089183e732a"},
		{"psych3", 67, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "8181826a84723cd0d062174b7df535c5384cce56"},
		{"race1", 68, EGameMode{3}, 0, {0x3d, 0x37}, {-1, -1}, 500, "9ed3c2bad25810e34b7f1a9afa16228bd6008f7d"},
		{"race2", 69, EGameMode{3}, 1, {0x37, 0x59}, {-1, -1}, 500, "f7649f92e5cfc9ca565e447d1c526966ee933b8b"},
		{"race3", 70, EGameMode{3}, 2, {0x59, 0x3d}, {-1, -1}, 500, "15c8d6b31a95e9437c6138d596b195593d4b2cda"},
		{"share1", 71, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "3ee7f492cfc3d33658a660d65cf856e49cc390e0"},
		{"share2", 72, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "ef8014db2d52be79e92b3b5a6cae1dad67146696"},
		{"share3", 73, EGameMode{0}, 1, {0x59, 0x00}, {-1, -1}, 500, "c585fc90932ff4fdd9e4a47db0e64a0ae5a018f8"},
		{"sharect2", 74, EGameMode{5}, 2, {0x3d, 0x37}, {-1, -1}, 500, "d89b123d5af19aedda89b6c8692b6f95b9a85c0d"},
		{"sharectf", 75, EGameMode{5}, 3, {0x37, 0x59}, {-1, -1}, 500, "c7e6530b3ce90331eace509507a5c49eb8132dd1"},
		{"sharetrs", 76, EGameMode{4}, 0, {0x59, 0x3d}, {-1, -1}, 500, "be79ee45f2415fae38267015917aaeca2c26b31e"},
		{"spam001", 77, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "90e41cc893ceb3eecfd33423db218f3fc7437536"},
		{"spam003", 78, EGameMode{1}, 2, {0x37, 0x59}, {-1, -1}, 500, "071b4c641d50afe795611d25eeaec3821190bde5"},
		{"spam201", 79, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "aaa061f29adfc7b6c8dd28dd08b66f938bd067b3"},
		{"town1", 80, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "6edca6d26672113b4b54e226029a322609addb44"},
		{"town2", 81, EGameMode{0}, 1, {0x37, 0x00}, {-1, -1}, 500, "de07a0145fda157899ff6b14e768a9c61c603fa4"},
		{"town3", 82, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "445d260b418a6de6bb34188ca5b3bd8dd85d1194"},
		{"trainer", 83, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "ecb287818cef4de19416d81db790a24f56a79f80"},
		{"treasur1", 84, EGameMode{4}, 0, {0x37, 0x59}, {-1, -1}, 500, "0da0f3d155b1d55ead79248f0379ee6150b9c935"},
		{"treasur2", 85, EGameMode{4}, 1, {0x59, 0x3d}, {-1, -1}, 500, "b31ce196f77294e29d2d7237a189148e7a049bd0"},
		{"treasur3", 86, EGameMode{4}, 2, {0x3d, 0x37}, {-1, -1}, 500, "724705fa70754fd22fc8f89335ee839809b00731"},
		{"tube1", 87, EGameMode{0}, 3, {0x37, 0x00}, {-1, -1}, 500, "b1231c5ec233229899bf83f480e794d964a63964"},
		{"tube2", 88, EGameMode{0}, 0, {0x59, 0x00}, {-1, -1}, 500, "6f5d5503554948c37de82cc1433e1467932010bb"},
		{"tube3", 89, EGameMode{0}, 1, {0x3d, 0x00}, {-1, -1}, 500, "4e2f86b7c38fb17334bc1a030d514690551dff88"},
		{"undrsieg", 90, EGameMode{1}, 2, {0x37, 0x59}, {-1, -1}, 500, "7bc309eb698429558cbb57c0f43e87900057b141"},
		{"whitechristmas", 91, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "cfef0b12004adc28fcc882cd163dc81a31ece73c"},
		{"xmas1", 92, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "a67d2f7c9487c11ecfb2cb98026f2c766a4948c1"},
		{"70's grove", 93, EGameMode{0}, 1, {0x37, 0x00}, {43, 12}, 500, "1488bc637dda7a4c2ebad0008b0f53d12c6c3b00"},
		{"abattle1", 94, EGameMode{2}, 2, {0x59, 0x3d}, {158, 15}, 500, "b4706595f81a741c300b53a87f57992316d0e6c1"},
		{"arace1", 95, EGameMode{3}, 3, {0x3d, 0x37}, {134, 26}, 500, "9d43597deac95f9a73df63294788507fa4f31baa"},
		{"battle1", 96, EGameMode{2}, 0, {0x37, 0x59}, {117, 3}, 500, "35981f897fbfbb0d1fcd8b7e7ad4143626a6a307"},
		{"battle2", 97, EGameMode{2}, 1, {0x59, 0x3d}, {108, 29}, 500, "04315ed17c5eb5104ed4d6b21c593c415e998c33"},
		{"battle3", 98, EGameMode{2}, 2, {0x3d, 0x37}, {49, 64}, 500, "1e435dee3de9294c8d7487ea7edcf3fa3bcbc9ed"},
		{"battlea", 99, EGameMode{2}, 3, {0x37, 0x59}, {118, 3}, 500, "1d713473355bb0d0be1aec2082adb08847e9280e"},
		{"bbswing", 100, EGameMode{0}, 0, {0x59, 0x00}, {10, 31}, 500, "01f0d1f3fb93d6d94b873ebf0a0174b278ae730a"},
		{"bbswinga", 101, EGameMode{0}, 1, {0x3d, 0x00}, {36, 38}, 500, "77f8e23f0df6253b3f3617adce0f6b2060c79ecb"},
		{"beach", 102, EGameMode{0}, 2, {0x37, 0x00}, {75, 16}, 500, "2254953fd2dcbdd49cc05648c7426a1705f3b913"},
		{"beach2", 103, EGameMode{0}, 3, {0x59, 0x00}, {108, 16}, 500, "70c557a531023fd5279b54e3979933524c042e1d"},
		{"bocarrot", 104, EGameMode{1}, 0, {0x3d, 0x37}, {16, 58}, 500, "681153a2787d987f9866679c10794c48fa45dfb3"},
		{"capture1", 105, EGameMode{5}, 1, {0x37, 0x59}, {3, 52}, 500, "d169f2c9491d612279d532d621decaf121589e04"},
		{"capture2", 106, EGameMode{5}, 2, {0x59, 0x3d}, {89, 32}, 500, "c4d3dba84f56b4de10f13460297b94f15cb0ddeb"},
		{"capture3", 107, EGameMode{5}, 3, {0x3d, 0x37}, {32, 64}, 500, "859da34addae8290a0c2c0c40d59f38921d41885"},
		{"capture4", 108, EGameMode{5}, 0, {0x37, 0x59}, {78, 62}, 500, "ee4a2b1912e1e45524183d98ff7819782064961b"},
		{"carrot", 109, EGameMode{0}, 1, {0x59, 0x00}, {35, 67}, 500, "b8903d066fe2fdcad9ca77524dce0771c495b5f5"},
		{"carrot1", 110, EGameMode{1}, 2, {0x3d, 0x37}, {197, 53}, 500, "5e73addf8ed11ec4255c576d3415b4c002c0dee4"},
		{"carrot1n", 111, EGameMode{0}, 3, {0x37, 0x00}, {244, 22}, 500, "ae513a2d7603f2461690e185c9b6a70938519066"},
		{"castle1", 112, EGameMode{0}, 0, {0x59, 0x00}, {63, 25}, 500, "46904f71e622452250c69dbcded51f6cbab49495"},
		{"castle1n", 113, EGameMode{0}, 1, {0x3d, 0x00}, {249, 25}, 500, "61a042f8cbb95a771bdc256caf402225257c91cb"},
		{"colon1", 114, EGameMode{0}, 2, {0x37, 0x00}, {209, 42}, 500, "c3d9c5f6811b9895e425399259c044958e00f43a"},
		{"colon2", 115, EGameMode{0}, 3, {0x59, 0x00}, {61, 33}, 500, "7fd78c17cef8c07d6823ee87e8147268e3624a2b"},
		{"creamclone", 116, EGameMode{1}, 0, {0x3d, 0x37}, {12, 49}, 500, "ea790ec3b596769e69e2e3f55bdf0b3ac81d7838"},
		{"damn", 117, EGameMode{0}, 1, {0x37, 0x00}, {47, 3}, 500, "b25daba392a2ad2134676d82830c3b7734188aa5"},
		{"damn2", 118, EGameMode{0}, 2, {0x59, 0x00}, {250, 57}, 500, "318eb5a2d0bcfb47d73b0045ad6e3989e688479d"},
		{"ddash2", 119, EGameMode{0}, 3, {0x3d, 0x00}, {68, 5}, 500, "1ab78fc0d263df280c6f023189ad3b73ef7a4f82"},
		{"diam001", 120, EGameMode{0}, 0, {0x37, 0x00}, {137, 8}, 500, "b25b280e2898920f722eb340664f90e9bb4e7cfe"},
		{"diam1", 121, EGameMode{0}, 1, {0x59, 0x00}, {133, 38}, 500, "c8c7beee96cee62ee9325b3c616f5ca2857a5f57"},
		{"diam3", 122, EGameMode{1}, 2, {0x3d, 0x37}, {86, 49}, 500, "6ea9b5a5da5d517ec73dc62f09aeef8f60437a61"},
		{"diamsecr", 123, EGameMode{0}, 3, {0x37, 0x00}, {86, 8}, 500, "a0c46d8894aad200d040b038010966491df73ad4"},
		{"dinolab1", 124, EGameMode{0}, 0, {0x59, 0x00}, {1, 37}, 500, "54d05c49b74670812f004e10ad2ea5fd25c3c046"},
		{"easter1", 125, EGameMode{0}, 1, {0x3d, 0x00}, {167, 14}, 500, "f3fc2f04e81f94f19fe81c6c5c6777418de20ab8"},
		{"easter2", 126, EGameMode{0}, 2, {0x37, 0x00}, {125, 34}, 500, "b9b57adeff2c84dc21e5a2462ca73719a51ef081"},
		{"easter3", 127, EGameMode{0}, 3, {0x59, 0x00}, {43, 20}, 500, "8af5713cb3a9afa21f67f51aff663b006419c0cd"},
		{"elechaos", 128, EGameMode{1}, 0, {0x3d, 0x37}, {21, 48}, 500, "a82141822f8260b8ef98c6dba1513674b2514428"},
		{"falkenrace", 129, EGameMode{3}, 1, {0x37, 0x59}, {132, 8}, 500, "6229de0577d796bc18471fe1354751c8f04d9dad"},
		{"fastrace3", 130, EGameMode{3}, 2, {0x59, 0x3d}, {47, 14}, 500, "9af0b551650ab4933fd6af317172acf82cd76849"},
		{"funky chicken", 131, EGameMode{0}, 3, {0x3d, 0x00}, {129, 51}, 500, "802c37aa30ce3fa41cb39aafddb5867952bf9c9d"},
		{"garglair", 132, EGameMode{0}, 0, {0x37, 0x00}, {76, 17}, 500, "a8551cdb1a956d0f780d3ce3bdf2b0ba9a7a50fc"},
		{"guess", 133, EGameMode{0}, 1, {0x59, 0x00}, {28, 20}, 500, "ca3800f7394d55091d8abc3b3299530cc58f9226"},
		{"haunted1", 134, EGameMode{1}, 2, {0x3d, 0x37}, {11, 3}, 500, "bdaf531fbc69cc42cebae205eba856a052ebd07c"},
		{"haunted2", 135, EGameMode{0}, 3, {0x37, 0x00}, {85, 43}, 500, "322e55dbb2af052b19ec7245b8babbaf5109abeb"},
		{"haunted3", 136, EGameMode{0}, 0, {0x59, 0x00}, {11, 37}, 500, "22c33c1d8ee936b467aced18ae63a655195df3b9"},
		{"hell", 137, EGameMode{0}, 1, {0x3d, 0x00}, {116, 61}, 500, "ec7660e900df23234b18e720f9d1f8b99bc63757"},
		{"hell2", 138, EGameMode{0}, 2, {0x37, 0x00}, {129, 36}, 500, "3b9dbc6bced2ac6bc247735d535e9225a4bfb6e4"},
		{"jung1", 139, EGameMode{0}, 3, {0x59, 0x00}, {119, 53}, 500, "179a812f97b437fca882e63d287d29e40b3fa26b"},
		{"jung2", 140, EGameMode{1}, 0, {0x3d, 0x37}, {59, 27}, 500, "6dd916ca400108de77fd149d2700a3fe6e95bf9d"},
		{"labrat1", 141, EGameMode{0}, 1, {0x37, 0x00}, {142, 53}, 500, "c90dafad96433c3da1104bb537d9088231b3afc4"},
		{"labrat2", 142, EGameMode{0}, 2, {0x59, 0x00}, {134, 32}, 500, "ad82c011c3129b0b937cd75343c8eec41edf6e3f"},
		{"labrat3", 143, EGameMode{0}, 3, {0x3d, 0x00}, {6, 52}, 500, "33991d3eb661ee117cfe86513098815c077d0361"},
		{"medivo1", 144, EGameMode{0}, 0, {0x37, 0x00}, {5, 29}, 500, "e073fc3a3b47b31ae324c6ef87e977396a774b83"},
		{"medivo2", 145, EGameMode{0}, 1, {0x59, 0x00}, {88, 27}, 500, "c13f3ecd5b45e840271445459652b9154b386a66"},
		{"meztrs01", 146, EGameMode{4}, 2, {0x3d, 0x37}, {159, 2}, 500, "9d655a586adef225499341709226b7c7005e4812"},
		{"meztrs02", 147, EGameMode{4}, 3, {0x37, 0x59}, {73, 90}, 500, "ed5e683b9796c725e5ce0735d334f10d9bee4faf"},
		{"ml_qob", 148, EGameMode{0}, 0, {0x59, 0x00}, {376, 379}, 500, "299e8d2241425be8e113a7a5a821339547d643ea"},
		{"ml_qobclone", 149, EGameMode{0}, 1, {0x3d, 0x00}, {32, 727}, 500, "01ee67815c4b0324868e16b1e52d255db5a1b5c1"},
		{"ml_qobcred", 150, EGameMode{0}, 2, {0x37, 0x00}, {41, 8}, 500, "3a6fcf41330f430f21fcd0c730fab34969afa580"},
		{"ml_qobonus", 152, EGameMode{1}, 0, {0x3d, 0x37}, {140, 1}, 500, "c4ccf911197480f1bf21356867fceea07e2fba85"},
		{"ml_qobpuke", 153, EGameMode{0}, 1, {0x37, 0x00}, {49, 11}, 500, "7936a93b8e9d7cdfbd1b48e25fbb1775d2919f0c"},
		{"ml_sting", 154, EGameMode{0}, 2, {0x59, 0x00}, {60, 18}, 500, "bbc22370bf7546a1d700315233c68512989cc2c7"},
		{"peachb", 155, EGameMode{0}, 3, {0x3d, 0x00}, {202, 18}, 500, "201b82179a798848768588639e66ffcb215fd0a7"},
		{"phils1", 156, EGameMode{0}, 0, {0x37, 0x00}, {40, 57}, 500, "728fe5be0bc6284128a3b29b04a255ffbf2eacc3"},
		{"psych1", 157, EGameMode{0}, 1, {0x59, 0x00}, {215, 11}, 500, "82eee095e9026c47a954be2cf72a1e821c35cd79"},
		{"psych2", 158, EGameMode{1}, 2, {0x3d, 0x37}, {23, 59}, 500, "02f4fb084c7817ad280e1c7dc5c06be7d203a7a5"},
		{"psych3", 159, EGameMode{0}, 3, {0x37, 0x00}, {43, 34}, 500, "673dfa25e71e1dbce3ba29104d46a3eb2f58fb05"},
		{"race1", 160, EGameMode{3}, 0, {0x59, 0x3d}, {110, 27}, 500, "e8431d746e09ec4dbb737210d2c9dc1331a5062d"},
		{"race2", 161, EGameMode{3}, 1, {0x3d, 0x37}, {26, 120}, 500, "1341c1f09fb3b2e3f831dc9594155b3af4108ccc"},
		{"race3", 162, EGameMode{3}, 2, {0x37, 0x59}, {83, 38}, 500, "fbfbf428ddc78e8b1d092c45154b02ddb8a2e9df"},
		{"share1", 163, EGameMode{0}, 3, {0x59, 0x00}, {165, 18}, 500, "dbe241502f1301a138e54b63ba8c5e563f6088f0"},
		{"share2", 164, EGameMode{1}, 0, {0x3d, 0x37}, {213, 15}, 500, "84f71fef449bfc572f36f256cb51e95ba0788fd4"},
		{"share3", 165, EGameMode{0}, 1, {0x37, 0x00}, {21, 26}, 500, "a61d65ef209bc4374e9fef656f62b177c362c8cf"},
		{"sharect2", 166, EGameMode{5}, 2, {0x59, 0x3d}, {41, 19}, 500, "a96656ecbda9f68e20c281bb4f22f3f45214b7e2"},
		{"sharectf", 167, EGameMode{5}, 3, {0x3d, 0x37}, {26, 40}, 500, "8e29dd7973892d667f6548589e8edd92ee969c50"},
		{"sharetrs", 168, EGameMode{4}, 0, {0x37, 0x59}, {114, 15}, 500, "1d62ac4410f5cdcec363c7ec6c32019b6a85371c"},
		{"spam001", 169, EGameMode{0}, 1, {0x59, 0x00}, {128, 11}, 500, "12c0e8a6a0351353524fa470d2bb63febba94862"},
		{"spam003", 170, EGameMode{1}, 2, {0x3d, 0x37}, {29, 69}, 500, "72eebf13cd058a35c742e6204071ab80ef096a82"},
		{"spam201", 171, EGameMode{0}, 3, {0x37, 0x00}, {3, 11}, 500, "5d07c3d3ca21a1c7dfb136576c2bddf7e7baf867"},
		{"town1", 172, EGameMode{0}, 0, {0x59, 0x00}, {44, 58}, 500, "79ef37d4ae44c5c062583471329069a341974309"},
		{"town2", 173, EGameMode{0}, 1, {0x3d, 0x00}, {168, 124}, 500, "7901df08ca401ff9c3929744b3d8861c6506f7dc"},
		{"town3", 174, EGameMode{0}, 2, {0x37, 0x00}, {149, 120}, 500, "e7eb14614f51bc49a43e668ce1fa567f65cf0fa1"},
		{"trainer", 175, EGameMode{0}, 3, {0x59, 0x00}, {26, 35}, 500, "477c19508675fd55bbfa901280c26c5c4a133f7a"},
		{"treasur1", 176, EGameMode{4}, 0, {0x3d, 0x37}, {254, 1}, 500, "74d9e5288339eb353bdb32ba57ae49a1518b6b93"},
		{"treasur2", 177, EGameMode{4}, 1, {0x37, 0x59}, {3, 54}, 500, "07e5646b3e453387f49b34a962654a4f3ddd1cf0"},
		{"treasur3", 178, EGameMode{4}, 2, {0x59, 0x3d}, {54, 60}, 500, "b9ad8659d62d3d2987f22719bce122a67e2a48c6"},
		{"tube1", 179, EGameMode{0}, 3, {0x3d, 0x00}, {13, 56}, 500, "86585979ffbeafd4f2150f41960a61e2115050dd"},
		{"tube2", 180, EGameMode{0}, 0, {0x37, 0x00}, {15, 6}, 500, "63c39570cbd873117cedb65d5958c36ca6de9aac"},
		{"undrsieg", 182, EGameMode{1}, 2, {0x3d, 0x37}, {24, 40}, 500, "26e4a38b98dc7a4f9e3eab1ce9f95c217f62cb5d"},
		{"whitechristmas", 183, EGameMode{0}, 3, {0x37, 0x00}, {1, 2}, 500, "ca456fcaf85bddf2b4911359fc8010b989d35747"},
		{"xmas1", 184, EGameMode{0}, 0, {0x59, 0x00}, {12, 45}, 500, "7a7311368359dcdbc192747a5f489431748e9620"},
		{"70's grove", 185, EGameMode{0}, 1, {0x3d, 0x00}, {221, 49}, 500, "074619601f23f969d6dad3571e5d08aebeeaa87a"},
		{"abattle1", 186, EGameMode{2}, 2, {0x37, 0x59}, {158, 15}, 500, "02ba967ce7ff5781db00c09fb57b8fc3eaaff4df"},
		{"arace1", 187, EGameMode{3}, 3, {0x59, 0x3d}, {134, 26}, 500, "2f710b56fa15ee6adedd772706c89e45ad9d0279"},
		{"battle1", 188, EGameMode{2}, 0, {0x3d, 0x37}, {110, 1}, 500, "2034e1c1592ffbb73271f1f16c040d19e7860c9c"},
		{"battle2", 189, EGameMode{2}, 1, {0x37, 0x59}, {108, 29}, 500, "ac8312c95a4a9f9b6d5a2240de813bc1807e009f"},
		{"battle3", 190, EGameMode{2}, 2, {0x59, 0x3d}, {49, 64}, 500, "6f7665dc0043a5e6494fe3d5df2ec443f9b4075f"},
		{"battlea", 191, EGameMode{2}, 3, {0x3d, 0x37}, {121, 0}, 500, "c68fa7e2d99181d6e7e721dc1c65a86a3b168852"},
		{"bbswing", 192, EGameMode{0}, 0, {0x37, 0x00}, {36, 38}, 500, "a8cfbbff84f02d1cd6e5bbf20530467750011b8f"},
		{"bbswinga", 193, EGameMode{0}, 1, {0x59, 0x00}, {70, 20}, 500, "aabfbae94293c79e98863cc4b17b89531287ecbd"},
		{"beach", 194, EGameMode{0}, 2, {0x3d, 0x00}, {230, 40}, 500, "b38a4645a89d73d4b774060c8bd5133ff4fd8d00"},
		{"beach2", 195, EGameMode{0}, 3, {0x37, 0x00}, {69, 51}, 500, "e61e4901e8c0e25fd1a4f8ec48cfcabd73871032"},
		{"bocarrot", 196, EGameMode{1}, 0, {0x59, 0x3d}, {58, 29}, 500, "e6bafee97028447551519abfcae7f34d3ad108b0"},
		{"capture1", 197, EGameMode{5}, 1, {0x3d, 0x37}, {3, 52}, 500, "c71f37e843d5b960266420f0ca71b0ccca3e8254"},
		{"capture2", 198, EGameMode{5}, 2, {0x37, 0x59}, {5, 78}, 500, "56160f61a7122d3000d2e09d720b135d4fff6dff"},
		{"capture3", 199, EGameMode{5}, 3, {0x59, 0x3d}, {121, 11}, 500, "22b93c87d2dd0569cd3ebf77a9ca792080636d31"},
		{"capture4", 200, EGameMode{5}, 0, {0x3d, 0x37}, {78, 62}, 500, "bbaf2497756fe07dd9e68b1d529a361d55770546"},
		{"carrot", 201, EGameMode{0}, 1, {0x37, 0x00}, {16, 58}, 500, "f57546d692d4380aa067550eb2276ebebe6ce610"},
		{"carrot1", 202, EGameMode{1}, 2, {0x59, 0x3d}, {50, 33}, 500, "f60aaa1850f1e7d117b3549f687d62b2987cf54a"},
		{"carrot1n", 203, EGameMode{0}, 3, {0x3d, 0x00}, {13, 34}, 500, "8b43a2dacb96cdccc0d5da16cac1a2c1912ffa2f"},
		{"castle1", 204, EGameMode{0}, 0, {0x37, 0x00}, {225, 8}, 500, "4ab2b2a736ad1d96cdf41f4fcb0a501e4a04e656"},
		{"castle1n", 205, EGameMode{0}, 1, {0x59, 0x00}, {127, 20}, 500, "256e39c2466b73c1581e700c003b5804109cb67b"},
		{"colon1", 206, EGameMode{0}, 2, {0x3d, 0x00}, {14, 48}, 500, "47ac345e3e57e041dcde4c9a22705584300ac159"},
		{"colon2", 207, EGameMode{0}, 3, {0x37, 0x00}, {244, 48}, 500, "3afabfacafb33125f2bc61475476a0d38d209f3d"},
		{"creamclone", 208, EGameMode{1}, 0, {0x59, 0x3d}, {8, 53}, 500, "07104f7ac2cac79510e5c192c67fa5d9d8570482"},
		{"damn", 209, EGameMode{0}, 1, {0x3d, 0x00}, {65, 45}, 500, "2d11ebf0feb9300abbbd79d3fd17e187eb05578f"},
		{"damn2", 210, EGameMode{0}, 2, {0x37, 0x00}, {165, 58}, 500, "d414b3221749944e8b4ddfabb3d8cf44bd384c21"},
		{"ddash2", 211, EGameMode{0}, 3, {0x59, 0x00}, {98, 3}, 500, "ae83ca0b13e39fbd8350314f7ecb9dd99afac964"},
		{"diam001", 212, EGameMode{0}, 0, {0x3d, 0x00}, {66, 32}, 500, "4cbe541cfbe3dcd7efb7190742156a6390807a86"},
		{"diam1", 213, EGameMode{0}, 1, {0x37, 0x00}, {163, 31}, 500, "2bbc3075d66ec2153b19eaeb9fdb794a1d5265cc"},
		{"diam3", 214, EGameMode{1}, 2, {0x59, 0x3d}, {46, 52}, 500, "5fce7d2fc9723fd4b7404e0ec8a46819244d680d"},
		{"diamsecr", 215, EGameMode{0}, 3, {0x3d, 0x00}, {93, 19}, 500, "897099aad4da14bd14d439b7d6db67449c5d40de"},
		{"dinolab1", 216, EGameMode{0}, 0, {0x37, 0x00}, {62, 32}, 500, "3ca021ccd6f260937493a841a1f80eb6deb32503"},
		{"easter1", 217, EGameMode{0}, 1, {0x59, 0x00}, {465, 33}, 500, "c6f67f02d85084243a81ddd6f0b093ba75ceb57d"},
		{"easter2", 218, EGameMode{0}, 2, {0x3d, 0x00}, {79, 15}, 500, "dd63e42b710650c18e3cbcd56bd3a135225cbe24"},
		{"easter3", 219, EGameMode{0}, 3, {0x37, 0x00}, {125, 28}, 500, "726eb2d7362247a38476f8c94334d8628f1b9529"},
		{"elechaos", 220, EGameMode{1}, 0, {0x59, 0x3d}, {21, 48}, 500, "a0bb2087562897f2f6bdd8b260fe51fdc5a67e4f"},
		{"falkenrace", 221, EGameMode{3}, 1, {0x3d, 0x37}, {106, 20}, 500, "9c80e68361d8f7e32f97d62e401fdc513f45af3b"},
		{"fastrace3", 222, EGameMode{3}, 2, {0x37, 0x59}, {47, 14}, 500, "8e9657e77e9a06b5efd8948bfb741321f9446733"},
		{"funky chicken", 223, EGameMode{0}, 3, {0x59, 0x00}, {156, 43}, 500, "36d0c83de6199422deaa7896e611a751cf23423d"},
		{"garglair", 224, EGameMode{0}, 0, {0x3d, 0x00}, {73, 32}, 500, "d614ec36728dc9a780f2b87c023d8a252638ebc4"},
		{"guess", 225, EGameMode{0}, 1, {0x37, 0x00}, {28, 20}, 500, "6c2ed85b5f2663ea12928b307a119795778c9e47"},
		{"haunted1", 226, EGameMode{1}, 2, {0x59, 0x3d}, {89, 118}, 500, "f7be577cf941820efc23a7ad91208ca4e6508fa3"},
		{"haunted2", 227, EGameMode{0}, 3, {0x3d, 0x00}, {186, 30}, 500, "bb43fde20d2ca9f3f286f669bee976baf9d887d6"},
		{"haunted3", 228, EGameMode{0}, 0, {0x37, 0x00}, {149, 12}, 500, "ac34c2c869d396dcf9c6ba92a054f4d71664eeba"},
		{"hell", 229, EGameMode{0}, 1, {0x59, 0x00}, {101, 30}, 500, "54c345b5a476d1f47da63b880480e93448582ae3"},
		{"hell2", 230, EGameMode{0}, 2, {0x3d, 0x00}, {3, 57}, 500, "48685a65ac9672f38c199e5cf0ac237800feaa1c"},
		{"jung1", 231, EGameMode{0}, 3, {0x37, 0x00}, {241, 40}, 500, "be56477bbe35caa16329cee5ece833c0d484aa82"},
		{"jung2", 232, EGameMode{1}, 0, {0x59, 0x3d}, {195, 4}, 500, "45878ea5c16bbdbea06119fd5ac24d7c15f23034"},
		{"labrat1", 233, EGameMode{0}, 1, {0x3d, 0x00}, {228, 33}, 500, "cd6e8ce2c4099873f15df996358576caab2a5945"},
		{"labrat2", 234, EGameMode{0}, 2, {0x37, 0x00}, {252, 23}, 500, "1b70d76151d6d90a9ce2b6b2702c6cc854d99a54"},
		{"labrat3", 235, EGameMode{0}, 3, {0x59, 0x00}, {23, 36}, 500, "1e153d19d53afb789728e66fdcd9bafde47b1696"},
		{"medivo1", 236, EGameMode{0}, 0, {0x3d, 0x00}, {234, 39}, 500, "3278c02bbfdd0594bbe81c3b429ea1b061269e69"},
		{"medivo2", 237, EGameMode{0}, 1, {0x37, 0x00}, {27, 59}, 500, "2d94a32560be502ca30a4329c2943497d18a759c"},
		{"meztrs01", 238, EGameMode{4}, 2, {0x59, 0x3d}, {71, 92}, 500, "fb4b58c20f5f1ba0245952b851750ade3791baab"},
		{"meztrs02", 239, EGameMode{4}, 3, {0x3d, 0x37}, {92, 48}, 500, "88b159e53430ecc48d2f4f3e0008a4122476109a"},
		{"ml_qob", 240, EGameMode{0}, 0, {0x37, 0x00}, {362, 370}, 500, "01e61c5c9c5783338dd23ad7848a0ba317260ca7"},
		{"ml_qobclone", 241, EGameMode{0}, 1, {0x59, 0x00}, {3, 688}, 500, "9c36c055dc28e2ac7228e90f7f8ac0ef57454081"},
		{"ml_qobcred", 242, EGameMode{0}, 2, {0x3d, 0x00}, {41, 8}, 500, "a1eb676b0ca6b9c016957966f41b51e127a96c86"},
		{"ml_qobmenu", 243, EGameMode{0}, 3, {0x37, 0x00}, {132, 11}, 500, "aa6ba31dd64cab8acf3d99479141614c47cc13e0"},
		{"ml_qobonus", 244, EGameMode{1}, 0, {0x59, 0x3d}, {41, 40}, 500, "1d025fe26cd79e3b4821db48aeba3ba3c55c8a8b"},
		{"ml_qobpuke", 245, EGameMode{0}, 1, {0x3d, 0x00}, {49, 11}, 500, "b8e40cf010fd9f6959360212a619ec93eaaa0b91"},
		{"ml_sting", 246, EGameMode{0}, 2, {0x37, 0x00}, {473, 49}, 500, "ebf673ab6cc0315303ce890f354d6115ca426de8"},
		{"peachb", 247, EGameMode{0}, 3, {0x59, 0x00}, {76, 33}, 500, "2a5ec33307df5b477e5531a4fc5c94d5e7a2cdb4"},
		{"phils1", 248, EGameMode{0}, 0, {0x3d, 0x00}, {16, 43}, 500, "a32b3bb87dee0aca2183c055bee6b9eb7e63d6a7"},
		{"psych1", 249, EGameMode{0}, 1, {0x37, 0x00}, {35, 49}, 500, "f565dda28a6351eb0548a51b7b40b2d8b0a7da6c"},
		{"psych2", 250, EGameMode{1}, 2, {0x59, 0x3d}, {55, 54}, 500, "b3920a8ff739826604d8321ff2d6d0faa0d1dc7f"},
		{"psych3", 251, EGameMode{0}, 3, {0x3d, 0x00}, {43, 34}, 500, "023af985e1cbf4700c8f667b4cef321faa1d4efa"},
		{"race1", 252, EGameMode{3}, 0, {0x37, 0x59}, {181, 23}, 500, "66483d5dda2d6568e1328cb9925d7b178c068051"},
		{"race2", 253, EGameMode{3}, 1, {0x59, 0x3d}, {32, 501}, 500, "bd6900603e702f6bc5206087741e42a64253d7b5"},
		{"race3", 254, EGameMode{3}, 2, {0x3d, 0x37}, {53, 3}, 500, "5b70be165d38172b96a17eec9b98104187b39596"},
		{"share1", 255, EGameMode{0}, 3, {0x37, 0x00}, {68, 16}, 500, "0b67af132205446a17b3cc8dc954d9ac544601c3"},
		{"share2", 256, EGameMode{1}, 0, {0x59, 0x3d}, {35, 49}, 500, "6cf2e8f7c7746981ae1950b543e267a70ba3f95f"},
		{"share3", 257, EGameMode{0}, 1, {0x3d, 0x00}, {57, 8}, 500, "df0379b13f5794ec492a859b7aa415bca52e66de"},
		{"sharect2", 258, EGameMode{5}, 2, {0x37, 0x59}, {41, 19}, 500, "bf90362548436e002d931273e31bec5249cdc0a3"},
		{"sharectf", 259, EGameMode{5}, 3, {0x59, 0x3d}, {26, 40}, 500, "5021d31fd823bd699d820dcfbb9227139ddcffc7"},
		{"sharetrs", 260, EGameMode{4}, 0, {0x3d, 0x37}, {114, 15}, 500, "7924b9d8b9d31db54be4596a7c18077b7538c9c6"},
		{"spam001", 261, EGameMode{0}, 1, {0x37, 0x00}, {128, 11}, 500, "46a05cd3c3b3254aad418da93beb8140cbfa3dd8"},
		{"spam003", 262, EGameMode{1}, 2, {0x59, 0x3d}, {29, 69}, 500, "9bffaa7ef12f43c19beff2152aaf584462759995"},
		{"spam201", 263, EGameMode{0}, 3, {0x3d, 0x00}, {3, 11}, 500, "9d01d4afd4ba578ca3063fc614ee744bde917f2b"},
		{"town1", 264, EGameMode{0}, 0, {0x37, 0x00}, {127, 44}, 500, "39c1818fbfce291ba3b85abc11a4321b98c4a87b"},
		{"town2", 265, EGameMode{0}, 1, {0x59, 0x00}, {137, 108}, 500, "6c06ea4013ea990ccbed55a554e5cf56ec47563b"},
		{"town3", 266, EGameMode{0}, 2, {0x3d, 0x00}, {65, 92}, 500, "954f61e0fd38e92244aee671b42bad0c5e3f17ba"},
		{"trainer", 267, EGameMode{0}, 3, {0x37, 0x00}, {165, 49}, 500, "9f00d46bbf76ba9381fbf7708032a1bca02669af"},
		{"treasur1", 268, EGameMode{4}, 0, {0x59, 0x3d}, {254, 1}, 500, "942ab9362430978d0769da56b500ab2e6ed9e6fe"},
		{"treasur2", 269, EGameMode{4}, 1, {0x3d, 0x37}, {3, 54}, 500, "dfa9a1e975748164dd67b8845c35e0dabc548b18"},
		{"treasur3", 270, EGameMode{4}, 2, {0x37, 0x59}, {54, 60}, 500, "f7f0a59f00262ff1f0152615803e1331d63fef36"},
		{"tube1", 271, EGameMode{0}, 3, {0x59, 0x00}, {191, 46}, 500, "cde96cfd615e6299edb662541c72ae7cdd8561eb"},
		{"tube2", 272, EGameMode{0}, 0, {0x3d, 0x00}, {106, 8}, 500, "9541cc220f1b1818d8b217afa5915709d5ef3344"},
		{"undrsieg", 274, EGameMode{1}, 2, {0x59, 0x3d}, {24, 40}, 500, "898336ce4e4990ba728defc25c81bd158a61464a"},
		{"whitechristmas", 275, EGameMode{0}, 3, {0x3d, 0x00}, {1, 2}, 500, "6e541c3d89e5ec369bd7d5f26b70392e0fa53ce9"},
		{"xmas1", 276, EGameMode{0}, 0, {0x37, 0x00}, {12, 45}, 500, "588bb3e9902b9da23c8f720fbe2f1c38b4ff58c1"},
		{"hell", 700, EGameMode{0}, 1, {0x37, 0x00}, {116, 61}, 500, "0496eee2d3d6339efac89d503690fe81c12b19f8", 0xc6},
		{"hell", 701, EGameMode{0}, 1, {0x59, 0x00}, {116, 61}, 500, "661381929bd74e532619a46d03b34e126a9d6caa", 0xf1},
		{"hell", 702, EGameMode{0}, 1, {0x3d, 0x00}, {116, 61}, 500, "aeba23f76b05acc66705a5d0a67c28ecca43be50", 0xfb},
		{"diam001", 710, EGameMode{0}, 2, {0x37, 0x00}, {250, 57}, 500, "5512fd9d1b3ac0a9bf211f42c6329a48d5573a65", 0xc6},
		{"diam001", 711, EGameMode{0}, 2, {0x59, 0x00}, {250, 57}, 500, "43f9e3b56b628b14b632d515fb1cbfae854caabb", 0xf1},
		{"diam001", 712, EGameMode{0}, 2, {0x3d, 0x00}, {250, 57}, 500, "057e9563ef2a9116c5de9ccd761ae4a0a24659d5", 0xfb},
	});

	/** The original's values, made by the oracle. */
	constexpr std::array PlayedChristmasLevels = std::to_array<FPlayedLevel>({
		{"battle1", 1, EGameMode{2}, 1, {0x59, 0x3d}, {-1, -1}, 500, "fe3b76926c0d7418abe885ec9855657151a7a762"},
		{"battle2", 2, EGameMode{2}, 2, {0x3d, 0x37}, {-1, -1}, 500, "9a0d19dcdabb4eeaaae531384969fc8b8bf7e65b"},
		{"battle3", 3, EGameMode{2}, 3, {0x37, 0x59}, {-1, -1}, 500, "6157a39330de8f43e22892025e66e66a1fce78c8"},
		{"battlea", 4, EGameMode{2}, 0, {0x59, 0x3d}, {-1, -1}, 500, "7bbc08b2e16ecfcbd85baf868d263d38cfbe59bb"},
		{"capture1", 5, EGameMode{5}, 1, {0x3d, 0x37}, {-1, -1}, 500, "fc2f78484435a6969cd85ef55565559cb0ab3ca6"},
		{"capture2", 6, EGameMode{5}, 2, {0x37, 0x59}, {-1, -1}, 500, "0d8500b5dbb55a978c14e7937220211cfeb0b917"},
		{"capture3", 7, EGameMode{5}, 3, {0x59, 0x3d}, {-1, -1}, 500, "1ff046dfe1cddbf0c79af2e2ee60e8fbd426c059"},
		{"diam1", 8, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "717492c4daeb86701f2251f4f76f850f1395e25e"},
		{"race1", 9, EGameMode{3}, 1, {0x37, 0x59}, {-1, -1}, 500, "20c41601b03e97dbbbdbcc0b45578f9d28afe937"},
		{"sharetrs", 10, EGameMode{4}, 2, {0x59, 0x3d}, {-1, -1}, 500, "fba503a8ae7e678a08b7146ede3bd02b4bb83a2d"},
		{"treasur1", 11, EGameMode{4}, 3, {0x3d, 0x37}, {-1, -1}, 500, "4f14acdea90835cd6d716495119b63e7ed9d5175"},
		{"treasur2", 12, EGameMode{4}, 0, {0x37, 0x59}, {-1, -1}, 500, "46f919b5834f015213377ae55e7d407ea77485c0"},
		{"treasur3", 13, EGameMode{4}, 1, {0x59, 0x3d}, {-1, -1}, 500, "a3fdfe82c0320d1f7483998f5a2b19155b704430"},
		{"xb-beaster", 14, EGameMode{2}, 2, {0x3d, 0x37}, {-1, -1}, 500, "037dee4506fdd6e358f2a9a044391db783319839"},
		{"xb-easter-d", 15, EGameMode{2}, 3, {0x37, 0x59}, {-1, -1}, 500, "e31682d8bbc5df53850d928522e90751bb1055a9"},
		{"xb-kings-ea", 16, EGameMode{2}, 0, {0x59, 0x3d}, {-1, -1}, 500, "bf999f59eb91fdc9a0504693d97a7a5d7f647f17"},
		{"xb-wacky-ea", 17, EGameMode{2}, 1, {0x3d, 0x37}, {-1, -1}, 500, "9b90b8c779c058bede7c2aa4a401739ea1f3564a"},
		{"xc-frightni", 18, EGameMode{5}, 2, {0x37, 0x59}, {-1, -1}, 500, "0aa556a5d66605db88b5baf715259f4caf5a1328"},
		{"xe-carrotiz", 19, EGameMode{0}, 3, {0x59, 0x00}, {-1, -1}, 500, "cffd7cad5e20a82cf20c3fdf006f07c037308585"},
		{"xe-easter", 20, EGameMode{0}, 0, {0x3d, 0x00}, {-1, -1}, 500, "549b659dc3af15052a5b9ffa42cd387e5e64c31f"},
		{"xe-easter-b", 21, EGameMode{0}, 1, {0x37, 0x00}, {-1, -1}, 500, "935aa1f018193e5b3887605fbb008b5702dbc993"},
		{"xe-easter09", 22, EGameMode{0}, 2, {0x59, 0x00}, {-1, -1}, 500, "cd592efac24400f6d2ac6f230d26e94ab2e0b3a0"},
		{"xe-easter2", 23, EGameMode{0}, 3, {0x3d, 0x00}, {-1, -1}, 500, "6ba9d58c78a5eb83bab75f13488b8e149e5c0c38"},
		{"xe-elves", 24, EGameMode{1}, 0, {0x37, 0x59}, {-1, -1}, 500, "7e55a59ba45382ce830d84d2abf7f3e0257fd93a"},
		{"xmas1", 25, EGameMode{0}, 1, {0x59, 0x00}, {-1, -1}, 500, "2079d9f07cc700d6134fd2e7ffeae18f43ada154"},
		{"xmas2", 26, EGameMode{0}, 2, {0x3d, 0x00}, {-1, -1}, 500, "83f8d9a986cd83004f2faa8d058c421f5b0d65cc"},
		{"xmas3", 27, EGameMode{0}, 3, {0x37, 0x00}, {-1, -1}, 500, "ae167b72821ccf91e9c5463f879cce6c4a48d2ac"},
		{"xmbattle1", 28, EGameMode{2}, 0, {0x59, 0x3d}, {-1, -1}, 500, "e8ea9405ef9667833ba6800db17dcf79d0ac44e3"},
		{"xmbattle2", 29, EGameMode{2}, 1, {0x3d, 0x37}, {-1, -1}, 500, "9988dca13f05e25a6c4e11067025922a18941c0b"},
		{"battle1", 30, EGameMode{2}, 2, {0x37, 0x59}, {111, 1}, 500, "a704f2d763e4d8a3bb7cb99a3421ab734dab31ad"},
		{"battle2", 31, EGameMode{2}, 3, {0x59, 0x3d}, {108, 29}, 500, "2b6ec5924565a4d3efd1a3cd24b8b604ce816420"},
		{"battle3", 32, EGameMode{2}, 0, {0x3d, 0x37}, {49, 64}, 500, "b5d49d8b32d785e4ad8f2b9ce722df980eeb3fa4"},
		{"battlea", 33, EGameMode{2}, 1, {0x37, 0x59}, {121, 0}, 500, "ba64771fc9a535825a8e1116f0c6e26f4b289df5"},
		{"capture1", 34, EGameMode{5}, 2, {0x59, 0x3d}, {113, 43}, 500, "0101904c228e3d5c51b7bef7ebf51367d2789564"},
		{"capture2", 35, EGameMode{5}, 3, {0x3d, 0x37}, {106, 41}, 500, "0f5086b7f49c184a4f3fcbb7b5713a3fc040ea28"},
		{"capture3", 36, EGameMode{5}, 0, {0x37, 0x59}, {21, 41}, 500, "9403f208dd56dcadc28bca8c383f2462c32a27e1"},
		{"diam1", 37, EGameMode{0}, 1, {0x59, 0x00}, {86, 8}, 500, "fbce7e676d430ff9e464dd4ceb7839f63486df5a"},
		{"race1", 38, EGameMode{3}, 2, {0x3d, 0x37}, {70, 13}, 500, "92d0e6f797d915f9035f1019c595a4365903f46a"},
		{"sharetrs", 39, EGameMode{4}, 3, {0x37, 0x59}, {107, 5}, 500, "33bfd8e07f925f73aa16c08601ea2324e535ab8a"},
		{"treasur1", 40, EGameMode{4}, 0, {0x59, 0x3d}, {254, 1}, 500, "b37cf2b6959b55c37dc0ea51d3c854221fbf91b3"},
		{"treasur2", 41, EGameMode{4}, 1, {0x3d, 0x37}, {81, 25}, 500, "f9f5628ab12850041983f055d11aceea6b2a683d"},
		{"treasur3", 42, EGameMode{4}, 2, {0x37, 0x59}, {54, 60}, 500, "ee90bf2a60c987260a2526fdac5f759cb98cf90c"},
		{"xb-beaster", 43, EGameMode{2}, 3, {0x59, 0x3d}, {52, 60}, 500, "934789a1664e200437ca9b657b12f29376c8f829"},
		{"xb-easter-d", 44, EGameMode{2}, 0, {0x3d, 0x37}, {116, 56}, 500, "01fff1eefb92e1f4cee0f65d391aa2abb8c66415"},
		{"xb-kings-ea", 45, EGameMode{2}, 1, {0x37, 0x59}, {225, 22}, 500, "2078267970179eb42be519fcf25e51762947b866"},
		{"xb-wacky-ea", 46, EGameMode{2}, 2, {0x59, 0x3d}, {97, 24}, 500, "07c665f49f932eced72099ac79c2e724509f8a03"},
		{"xc-frightni", 47, EGameMode{5}, 3, {0x3d, 0x37}, {37, 59}, 500, "3ad09da6c76ec97f700390c51a1f2bce0ca85e8e"},
		{"xe-carrotiz", 48, EGameMode{0}, 0, {0x37, 0x00}, {89, 11}, 500, "5aab5c2d246132e0b4d873d9f4a581ff204fc2b9"},
		{"xe-easter", 49, EGameMode{0}, 1, {0x59, 0x00}, {185, 111}, 500, "0cdb76c7ab54b58283420feafe2adfc66cc59a2e"},
		{"xe-easter-b", 50, EGameMode{0}, 2, {0x3d, 0x00}, {3, 22}, 500, "a2705e186d9d4056560b04681851c6abc32dfcfc"},
		{"xe-easter09", 51, EGameMode{0}, 3, {0x37, 0x00}, {71, 40}, 500, "9dd7f1d6aeaf99cd098588c026ce5e8ec84b54b9"},
		{"xe-easter2", 52, EGameMode{0}, 0, {0x59, 0x00}, {102, 39}, 500, "ebbbb2eae2bcd7717f001423624b1e0a56cf8445"},
		{"xe-elves", 53, EGameMode{1}, 1, {0x3d, 0x37}, {253, 60}, 500, "26b71dceff584c0e9c339bdbd95fdf178a77ba01"},
		{"xmas1", 54, EGameMode{0}, 2, {0x37, 0x00}, {87, 26}, 500, "bb94c2d073286a769ee939877620fabd66eadf2b"},
		{"xmas2", 55, EGameMode{0}, 3, {0x59, 0x00}, {622, 60}, 500, "6e0ffe5374634db927ae12e6d94edf8ec6071573"},
		{"xmas3", 56, EGameMode{0}, 0, {0x3d, 0x00}, {729, 47}, 500, "4bd59170f87c901ce3a414b42585d25360f064a6"},
		{"xmbattle1", 57, EGameMode{2}, 1, {0x37, 0x59}, {30, 33}, 500, "4b2ecfc0910c94e5df01b459be11627794a585cd"},
		{"xmbattle2", 58, EGameMode{2}, 2, {0x59, 0x3d}, {46, 9}, 500, "280ee4644243c8f263a4e6512cf5e43ae4142fa8"},
		{"battle1", 59, EGameMode{2}, 3, {0x3d, 0x37}, {111, 3}, 500, "e30040058c984e46c9a5ed98a8318c6dd2b5e1e0"},
		{"battle2", 60, EGameMode{2}, 0, {0x37, 0x59}, {90, 40}, 500, "0a7dba00577473ca59e07b1af8d568787acf3571"},
		{"battle3", 61, EGameMode{2}, 1, {0x59, 0x3d}, {63, 70}, 500, "5be7cba6e442dc4e974fb186059db4cffaa3a74e"},
		{"battlea", 62, EGameMode{2}, 2, {0x3d, 0x37}, {110, 3}, 500, "284ae8bb878b1daf12ef2def28db7d04f49ffef1"},
		{"capture1", 63, EGameMode{5}, 3, {0x37, 0x59}, {126, 44}, 500, "a606b68fb57ba0bf86b6c34d51e4a29a284fdd75"},
		{"capture2", 64, EGameMode{5}, 0, {0x59, 0x3d}, {10, 45}, 500, "1fd52415e7df4bc9ba670e7507e616cc0be975a7"},
		{"capture3", 65, EGameMode{5}, 1, {0x3d, 0x37}, {32, 64}, 500, "4335d7b59e0fa83ba0e30ecc5cb8d5c26636e4cf"},
		{"diam1", 66, EGameMode{0}, 2, {0x37, 0x00}, {133, 38}, 500, "8dc9739a249ba0a7c19d7f67b0fba2e3dcf5c335"},
		{"race1", 67, EGameMode{3}, 3, {0x59, 0x3d}, {110, 27}, 500, "0e873135df246f4eff37f32222725f8c2703dae2"},
		{"sharetrs", 68, EGameMode{4}, 0, {0x3d, 0x37}, {110, 27}, 500, "4422cb6c732dadd620a0a57e4c3072abc73726f8"},
		{"treasur1", 69, EGameMode{4}, 1, {0x37, 0x59}, {232, 47}, 500, "dd76e178b271eddac0f60c408e263b087a829e63"},
		{"treasur2", 70, EGameMode{4}, 2, {0x59, 0x3d}, {81, 25}, 500, "aca45d4515535424efd79fa39cba98e78fb6f6d7"},
		{"treasur3", 71, EGameMode{4}, 3, {0x3d, 0x37}, {54, 60}, 500, "3f4acc4f34fc8261edae26dc9192aba3b3da39aa"},
		{"xb-beaster", 72, EGameMode{2}, 0, {0x37, 0x59}, {52, 60}, 500, "f58e01f9aec5dfb552d03b598bd64a00f38a6289"},
		{"xb-easter-d", 73, EGameMode{2}, 1, {0x59, 0x3d}, {240, 35}, 500, "1cb2f81536b6a4f0c164dae086bea8b6f6b04f04"},
		{"xb-kings-ea", 74, EGameMode{2}, 2, {0x3d, 0x37}, {229, 21}, 500, "472388d9a39fcae949a73f2f171112b80900a60e"},
		{"xb-wacky-ea", 75, EGameMode{2}, 3, {0x37, 0x59}, {97, 24}, 500, "e88cb84d222f098d8a9c5df4b38fc7d4771b33e2"},
		{"xc-frightni", 76, EGameMode{5}, 0, {0x59, 0x3d}, {55, 40}, 500, "c1865751d42933a18caeeb3bb88a426cba87a37b"},
		{"xe-easter", 78, EGameMode{0}, 2, {0x37, 0x00}, {170, 58}, 500, "29166bfbe1a8c87e82feacda47ffd44e8c5bc55b"},
		{"xe-easter-b", 79, EGameMode{0}, 3, {0x59, 0x00}, {11, 22}, 500, "885501d8c101033c3705087e96fd907819f261ca"},
		{"xe-easter09", 80, EGameMode{0}, 0, {0x3d, 0x00}, {176, 18}, 500, "442261166354ab6819d13858891486cbe9ac0ba3"},
		{"xe-easter2", 81, EGameMode{0}, 1, {0x37, 0x00}, {86, 32}, 500, "4be448f07b5e6567404b0f5a7d36b57dd83a1daa"},
		{"xe-elves", 82, EGameMode{1}, 2, {0x59, 0x3d}, {144, 35}, 500, "924ba5f0ad5f55e54f2089bf39dbaf66a6859afa"},
		{"xmas1", 83, EGameMode{0}, 3, {0x3d, 0x00}, {464, 2}, 500, "7e28328617517e5ac78b6a8e4a9d18c279cac697"},
		{"xmas2", 84, EGameMode{0}, 0, {0x37, 0x00}, {217, 6}, 500, "559f08a1cadf197b671b33b5684fb489aad42b8b"},
		{"xmas3", 85, EGameMode{0}, 1, {0x59, 0x00}, {302, 47}, 500, "1dc96cbf501e6bdaa68473d621185aaa9f8c512c"},
		{"xmbattle1", 86, EGameMode{2}, 2, {0x3d, 0x37}, {30, 33}, 500, "50477e9d62cb14e2cee7a455c52caa89e6014fdc"},
		{"xmbattle2", 87, EGameMode{2}, 3, {0x37, 0x59}, {46, 9}, 500, "d8ecacdc07a7709d4460a2408b93dc3dd4ac6fb8"},
	});

	void PutBoss(FLevelFile& Level, const FPlayedLevel& Played)
	{
		constexpr uint8 RocketTurtle = 0xc6;
		/** The turtle with the rocket flies from one to the next. */
		constexpr uint32 Mark = 0xf2;
		constexpr std::array<std::array<int32, 2>, 5> Marks{{{3, -2}, {-3, -1}, {-1, 2}, {4, 1}, {2, -1}}};
		const auto EventAt = [&](int32 X, int32 Y) -> uint32& { return Level.Events[static_cast<std::size_t>((Played.Place[1] + Y) * Level.Layers[PlayLayer].Width + Played.Place[0] + X)]; };
		EventAt(0, 0) = Played.Boss;
		for (const auto& [X, Y] : Marks)
		{
			EventAt(X, Y) = Played.Boss == RocketTurtle ? Mark : EventAt(X, Y);
		}
	}

	void PutToPlace(FPlayer& P, const std::array<int32, 2>& Place)
	{
		constexpr int32 WokenAhead = 41;
		constexpr int32 PlentyOfAmmo = 50;
		constexpr int32 Pixel = 0x10000;
		P.X = (Place[0] * TileSize + 15) * Pixel;
		P.Y = (Place[1] * TileSize + 8) * Pixel;
		P.SpeedX = 0;
		P.SpeedY = 0;
		P.WokenTileX = std::max(Place[0] - WokenAhead, 0);
		P.WokenTileY = Place[1];
		P.BossSong = 1;
		std::fill(P.Ammo.begin() + 1, P.Ammo.begin() + 9, PlentyOfAmmo);
	}

	void AddStep(Tests::FOracleDigest& Digest, const FPlayState& State)
	{
		Digest.Add({State.Random.Place, State.ObjectEnd, State.LastVoice, State.LevelEndSteps});
		for (const FPlayer& P : State.Players)
		{
			if (P.bPlays)
			{
				Digest.Add({P.X, P.Y, P.SpeedX, P.SpeedY, P.Frame, P.Health, P.Lives, P.Score, P.Weapon, P.CameraX, P.CameraY, P.LightNow});
			}
		}
		for (const FObject& O : State.Objects)
		{
			if (O.Behaviour != EBehaviour::None)
			{
				const uint32 Looks = O.Number | uint32{O.State} << 8 | uint32{static_cast<uint8>(O.Health)} << 16 | uint32{static_cast<uint8>(O.AnimationStep)} << 24;
				Digest.Add({static_cast<int32>(Looks), O.Animation, O.X, O.Y});
			}
		}
	}

	void CheckPlay(const Tests::FJazz2Game& Game, const FPlayedLevel& Played)
	{
		const std::size_t Count = Played.Characters[1] != 0 ? 2 : 1;
		const FPlayWorld World = Tests::LoadLevel(Game, Played.Level, Played.Mode, Played.Difficulty, static_cast<int32>(Count),
			[&](FLevelFile& Level) { Played.Boss != 0 ? PutBoss(Level, Played) : void(); });
		const auto State = std::make_unique<FPlayState>();
		const std::array<FEntrant, 2> Entrants{{{Played.Characters[0]}, {Played.Characters[1]}}};
		BeginLevel(World, *State, std::span(Entrants).first(Count));
		std::array<std::vector<FPlayerInput>, 2> Keys;
		for (std::size_t Player = 0; Player < Count; ++Player)
		{
			Keys[Player] = Tests::HeldKeys(Played.Seed + 1000 * static_cast<uint32>(Player), AllSteps);
			if (Played.Place[0] >= 0)
			{
				PutToPlace(State->Players[Player], Played.Place);
			}
		}
		Tests::FOracleDigest Digest;
		FPlayOutput Output;
		int32 Steps = 0;
		while (Steps < static_cast<int32>(AllSteps) && State->Exit == ELevelExit::None)
		{
			std::array<FPlayerInput, 2> Inputs{};
			for (std::size_t Player = 0; Player < Count; ++Player)
			{
				Inputs[Player] = Keys[Player][static_cast<std::size_t>(Steps)];
			}
			StepGame(World, *State, Output, std::span(Inputs).first(Count));
			AddStep(Digest, *State);
			++Steps;
		}
		CHECK(Steps == Played.Steps);
		CHECK(Digest.Hex() == Played.Digest);
	}
}

TEST_CASE("Every level of Jazz Jackrabbit 2 plays as the original does, step by step", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	for (const FPlayedLevel& Played : PlayedLevels)
	{
		CAPTURE(Played.Level, Played.Seed, Played.Place[0], Played.Place[1]);
		CheckPlay(Game, Played);
	}
}

TEST_CASE("Every level of The Christmas Chronicles plays as the original does, step by step", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::ChristmasChronicles);
	for (const FPlayedLevel& Played : PlayedChristmasLevels)
	{
		CAPTURE(Played.Level, Played.Seed, Played.Place[0], Played.Place[1]);
		CheckPlay(Game, Played);
	}
}
