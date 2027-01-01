#include "Jazz2/Picture/PlayPicture.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/Jazz2Game.h"
#include "Support/OracleDigest.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	/** A picture after the step of this number, the first being 0. Several of a level's follow one another. */
	struct FShownStep
	{
		std::string_view Level;
		uint32 Seed;
		EGameMode Mode;
		int32 Difficulty;
		/** Who plays; 0 for nobody. */
		std::array<int32, 2> Characters;
		int32 Step;
		std::string_view Digest;
	};

	/** The original's values, made by the oracle, in 16 bits a pixel. */
	constexpr std::array ShownSteps = std::to_array<FShownStep>({
		{"70's grove", 1, EGameMode{0}, 1, {0x59, 0x00}, 19, "1a8ddd6c835f1fc370393f80f7545bc6571ebd62"},
		{"70's grove", 1, EGameMode{0}, 1, {0x59, 0x00}, 59, "e9166fa1d06694738bee84e09707b43034c45f08"},
		{"70's grove", 1, EGameMode{0}, 1, {0x59, 0x00}, 139, "8e229d41147a92a32d97e01046be50024221781d"},
		{"70's grove", 1, EGameMode{0}, 1, {0x59, 0x00}, 179, "e2c6af31493f9f14ff2c78f4274a29a329743950"},
		{"abattle1", 2, EGameMode{2}, 2, {0x3d, 0x37}, 19, "489f299c7ce7cf5e7b3e514f3eca68bc2117dc90"},
		{"abattle1", 2, EGameMode{2}, 2, {0x3d, 0x37}, 59, "c051ab18e22b86a960c86b0ea426dd3dd414482f"},
		{"abattle1", 2, EGameMode{2}, 2, {0x3d, 0x37}, 99, "ca65fa5d415808a95e94f58352f9e07f6bccf1ee"},
		{"abattle1", 2, EGameMode{2}, 2, {0x3d, 0x37}, 139, "f396137178e27695aad979ebfe28fa903e1e82aa"},
		{"abattle1", 2, EGameMode{2}, 2, {0x3d, 0x37}, 179, "92aa0adc3cdca7f9d5cb90ef444b52ca2f44af94"},
		{"arace1", 3, EGameMode{3}, 3, {0x37, 0x59}, 19, "8f85e2aaa82b3c5b2010e343063cc9936e66d232"},
		{"arace1", 3, EGameMode{3}, 3, {0x37, 0x59}, 59, "b3bae84d0ca5944bb7d3ac599827662214a5efad"},
		{"arace1", 3, EGameMode{3}, 3, {0x37, 0x59}, 99, "16f871ae3705dcb6acec0ecdc13ead1ee6098c74"},
		{"arace1", 3, EGameMode{3}, 3, {0x37, 0x59}, 139, "3f4ed6d95f50a99a7c629e8060852a162630f098"},
		{"arace1", 3, EGameMode{3}, 3, {0x37, 0x59}, 179, "3fa5ca1b18d3667090b88f5e0ddf2cdb4c6723e8"},
		{"battle1", 4, EGameMode{2}, 0, {0x59, 0x3d}, 19, "11ab3a492d307172d26ea726871ebb45cabcff5b"},
		{"battle1", 4, EGameMode{2}, 0, {0x59, 0x3d}, 59, "eeb997dd41c2f94c06515f0dba6d9a0858aab2e6"},
		{"battle1", 4, EGameMode{2}, 0, {0x59, 0x3d}, 99, "61adbe0a66638f9d3f31d5669874726e8c5b1c69"},
		{"battle1", 4, EGameMode{2}, 0, {0x59, 0x3d}, 139, "98cde07deecd6a0aa0a814d45c8019567fc24945"},
		{"battle2", 5, EGameMode{2}, 1, {0x3d, 0x37}, 19, "7bf461d0f056be30e354e7583d9705851b4d7747"},
		{"battle2", 5, EGameMode{2}, 1, {0x3d, 0x37}, 59, "01326a074383e350242648c6a79be5b4f77c592b"},
		{"battle2", 5, EGameMode{2}, 1, {0x3d, 0x37}, 99, "a804dbf23343160b0b2f27bd9f79e52b4147d6cc"},
		{"battle2", 5, EGameMode{2}, 1, {0x3d, 0x37}, 139, "bea3d8f77c8738ce1b80c5f2980f86cabed411a3"},
		{"battle2", 5, EGameMode{2}, 1, {0x3d, 0x37}, 179, "c605fbe3110b94aba13909be8af62ca84633e34f"},
		{"battle3", 6, EGameMode{2}, 2, {0x37, 0x59}, 19, "a515315e2c7d7f29b4a3085f123af4cf5f7fcccb"},
		{"battle3", 6, EGameMode{2}, 2, {0x37, 0x59}, 59, "d45af3577ff924ba58f0c58d8d9bae3881ba042f"},
		{"battle3", 6, EGameMode{2}, 2, {0x37, 0x59}, 99, "4f661a56ca0453a549c7ac747d1d7fce7be481b6"},
		{"battle3", 6, EGameMode{2}, 2, {0x37, 0x59}, 139, "cb01ffddc7f43d73c4bd2a84c68e119f17a41f63"},
		{"battle3", 6, EGameMode{2}, 2, {0x37, 0x59}, 179, "b987f0ab6f799a668036a86099e55261ce26929a"},
		{"battlea", 7, EGameMode{2}, 3, {0x59, 0x3d}, 19, "1953fe620a0f94e714c46431a06483a37c55e489"},
		{"battlea", 7, EGameMode{2}, 3, {0x59, 0x3d}, 59, "18e6eff3c049dfeeefc35d095a76c1e5af09b7ad"},
		{"battlea", 7, EGameMode{2}, 3, {0x59, 0x3d}, 99, "92dca5542feec5070337001267de10abbe261997"},
		{"battlea", 7, EGameMode{2}, 3, {0x59, 0x3d}, 179, "8ea9d2aea8af0889cceeb202264e160b5920f270"},
		{"bbswing", 8, EGameMode{0}, 0, {0x3d, 0x00}, 19, "a23df5469a5fe56fe03d609a9c84830f39a56ee5"},
		{"bbswing", 8, EGameMode{0}, 0, {0x3d, 0x00}, 59, "b90547379770140e93a015fc68bbf73b64980471"},
		{"bbswing", 8, EGameMode{0}, 0, {0x3d, 0x00}, 99, "2cd4bae7cb24fcf69369b7e50e99c281afea1e80"},
		{"bbswing", 8, EGameMode{0}, 0, {0x3d, 0x00}, 139, "526b77f0d9addb1307a1c49a1cc53b9f853450be"},
		{"bbswing", 8, EGameMode{0}, 0, {0x3d, 0x00}, 179, "66d83e6bf61bc45c3946bc3f330089670845894c"},
		{"bbswinga", 9, EGameMode{0}, 1, {0x37, 0x00}, 19, "6f345319bc25557bd96369e02bc28c85145fd95e"},
		{"bbswinga", 9, EGameMode{0}, 1, {0x37, 0x00}, 59, "d47fb2efc336e42c7deef7424ec1876cc187471a"},
		{"bbswinga", 9, EGameMode{0}, 1, {0x37, 0x00}, 99, "001f015ac1d2d1a027444f9c798573e8806f4e8b"},
		{"bbswinga", 9, EGameMode{0}, 1, {0x37, 0x00}, 139, "6636e452a003d9e4fb13035e88b8deaf08129029"},
		{"bbswinga", 9, EGameMode{0}, 1, {0x37, 0x00}, 179, "bfe8e765266d3b1f84e7b84e96360de2d8bdf152"},
		{"beach", 10, EGameMode{0}, 2, {0x59, 0x00}, 19, "abf3c5cbe3aef6ec808ca78c5884f9995c164242"},
		{"beach", 10, EGameMode{0}, 2, {0x59, 0x00}, 59, "09b8745d753344f07369f2609b9988fd77e7379b"},
		{"beach", 10, EGameMode{0}, 2, {0x59, 0x00}, 99, "9efb6977b53787e93843b63dc2a3e57b6871da13"},
		{"beach", 10, EGameMode{0}, 2, {0x59, 0x00}, 139, "1c4bdf4e1c7410013087d4cb1870bbc8f98b719e"},
		{"beach", 10, EGameMode{0}, 2, {0x59, 0x00}, 179, "74090af10abb2634a635391c504c042cf4a17623"},
		{"beach2", 11, EGameMode{0}, 3, {0x3d, 0x00}, 19, "04546e34d27794a7c7255ddf36b920b45b8b03ea"},
		{"bocarrot", 12, EGameMode{1}, 0, {0x37, 0x59}, 19, "b6a861febed04d74a48b7c8edd5ffaaa247e8e39"},
		{"bocarrot", 12, EGameMode{1}, 0, {0x37, 0x59}, 59, "561e08cceb959a6d5437ae550fb1ca7a00852047"},
		{"bocarrot", 12, EGameMode{1}, 0, {0x37, 0x59}, 99, "6ee23a9cb1cb6b25d100365b999dc99bbb133100"},
		{"bocarrot", 12, EGameMode{1}, 0, {0x37, 0x59}, 139, "76c295e33d88b3029ef3ad2e806dc9c489d6a672"},
		{"bocarrot", 12, EGameMode{1}, 0, {0x37, 0x59}, 179, "83f92c254295206c0e55ed39f7e212622c92e44e"},
		{"capture1", 13, EGameMode{5}, 1, {0x59, 0x3d}, 19, "d93aba634f892fa74685a4fd42f082025007fd38"},
		{"capture1", 13, EGameMode{5}, 1, {0x59, 0x3d}, 59, "4eae6491cc4760c6e2dffa92a5d752f1f87564c6"},
		{"capture1", 13, EGameMode{5}, 1, {0x59, 0x3d}, 99, "8bda1a8a42d4264c269c0f7a4ae039f7cd4aea60"},
		{"capture1", 13, EGameMode{5}, 1, {0x59, 0x3d}, 139, "c9dda1f6d53eb3fd8c6b033484ca3bd4bf6acd35"},
		{"capture1", 13, EGameMode{5}, 1, {0x59, 0x3d}, 179, "8a86e4db3bbd0f28995f33a5dc305d669ed8df04"},
		{"capture2", 14, EGameMode{5}, 2, {0x3d, 0x37}, 19, "4aa84526e9cd9ec35930c7bb4b8d4dcd861d1b1f"},
		{"capture2", 14, EGameMode{5}, 2, {0x3d, 0x37}, 59, "5891207851e077d7e16260a9bd843ea626ac0a97"},
		{"capture2", 14, EGameMode{5}, 2, {0x3d, 0x37}, 99, "e3958e17e5eaa204d78dffdd344a24578b8e531c"},
		{"capture2", 14, EGameMode{5}, 2, {0x3d, 0x37}, 139, "048b5cd9bf71198dde8816d5b54648dd020b83e2"},
		{"capture2", 14, EGameMode{5}, 2, {0x3d, 0x37}, 179, "aa9511ffe6e29dd893c7ec37d84ecbc8a70f3926"},
		{"capture3", 15, EGameMode{5}, 3, {0x37, 0x59}, 19, "088b181e9b84a69c08add3920d2091b9c4ef8817"},
		{"capture3", 15, EGameMode{5}, 3, {0x37, 0x59}, 59, "fb623bd584eade8ad757f0eceb6d731b270c4b62"},
		{"capture3", 15, EGameMode{5}, 3, {0x37, 0x59}, 99, "c08fc345915d8cf978643d61ef435886901ae621"},
		{"capture3", 15, EGameMode{5}, 3, {0x37, 0x59}, 139, "c3fbfbd77fe85d99fcf299363620e92f33126cbf"},
		{"capture3", 15, EGameMode{5}, 3, {0x37, 0x59}, 179, "f89be85de626cad519611865097a4d4c4035a7c9"},
		{"capture4", 16, EGameMode{5}, 0, {0x59, 0x3d}, 19, "9786690703703626db9b2a112e98db63e8ee055b"},
		{"capture4", 16, EGameMode{5}, 0, {0x59, 0x3d}, 59, "da1557f879cf091c407d23d0597765849b4be427"},
		{"capture4", 16, EGameMode{5}, 0, {0x59, 0x3d}, 139, "557d3e1084c53b552f37dd657621d77cdfed3d51"},
		{"capture4", 16, EGameMode{5}, 0, {0x59, 0x3d}, 179, "d05739892a0a9feca326353f8ce3890ad677162e"},
		{"carrot", 17, EGameMode{0}, 1, {0x3d, 0x00}, 19, "7a7f12096b947ccc00ecf020a123021d82f15c24"},
		{"carrot", 17, EGameMode{0}, 1, {0x3d, 0x00}, 59, "aead0e6ab80ca9b4441043adfdfb5091b6cea6c9"},
		{"carrot", 17, EGameMode{0}, 1, {0x3d, 0x00}, 99, "d7641edaab65dc7a3dffb15e0c0dbb722d2774f4"},
		{"carrot", 17, EGameMode{0}, 1, {0x3d, 0x00}, 139, "32978a7013ab36f043e15c79d294fb0cb1772c92"},
		{"carrot", 17, EGameMode{0}, 1, {0x3d, 0x00}, 179, "29c0ccbb31d6ede2dd3a71b759bdd6c9d8a5199f"},
		{"carrot1", 18, EGameMode{1}, 2, {0x37, 0x59}, 59, "c019400f8922c178512db68338df8d14f63708e9"},
		{"carrot1", 18, EGameMode{1}, 2, {0x37, 0x59}, 99, "4bce69d87c4e706cce9c2d820b8c81e0b5cbe2a7"},
		{"carrot1", 18, EGameMode{1}, 2, {0x37, 0x59}, 179, "0fba41e53989b0e8beea951f0f8d546c687b8565"},
		{"carrot1n", 19, EGameMode{0}, 3, {0x59, 0x00}, 19, "11952b811f2e1cb11022abea2aa3b3c1a720b826"},
		{"carrot1n", 19, EGameMode{0}, 3, {0x59, 0x00}, 59, "4ac2b02cdf0328c6af533442785c3fd32e31555a"},
		{"carrot1n", 19, EGameMode{0}, 3, {0x59, 0x00}, 99, "ce6d061110e0507c2028031b95d1561eed47378c"},
		{"carrot1n", 19, EGameMode{0}, 3, {0x59, 0x00}, 139, "98fe3bbc59688e163aed2a259bb323ffcba232fa"},
		{"carrot1n", 19, EGameMode{0}, 3, {0x59, 0x00}, 179, "2b2e1413215981869019620e30426a64909b73f8"},
		{"castle1", 20, EGameMode{0}, 0, {0x3d, 0x00}, 19, "6785f59060b9eb996a57515c3f902370ee66cd82"},
		{"castle1", 20, EGameMode{0}, 0, {0x3d, 0x00}, 59, "b5963f741792c67be277e58a0bd85eb8e0e18303"},
		{"castle1", 20, EGameMode{0}, 0, {0x3d, 0x00}, 179, "f515d6c527e7943477bab100ebf41e661ec0c7e3"},
		{"castle1n", 21, EGameMode{0}, 1, {0x37, 0x00}, 19, "adb1acc303d215f3da4bcdc42b6c4e8bb435b7b0"},
		{"castle1n", 21, EGameMode{0}, 1, {0x37, 0x00}, 59, "07bd34f91192a5c76096152585d0fbef57b64526"},
		{"castle1n", 21, EGameMode{0}, 1, {0x37, 0x00}, 139, "82dcadde4188fdfedf8fb8c62b3283209724c3d7"},
		{"castle1n", 21, EGameMode{0}, 1, {0x37, 0x00}, 179, "d722a92d4fb55caf2a6d08d33a81caf2dc53affe"},
		{"colon1", 22, EGameMode{0}, 2, {0x59, 0x00}, 19, "066e26bba0ae43ee51c876e74e384d18da865211"},
		{"colon1", 22, EGameMode{0}, 2, {0x59, 0x00}, 59, "41a951746d9c77dc03c352feddf817ac296e687f"},
		{"colon1", 22, EGameMode{0}, 2, {0x59, 0x00}, 99, "da34e6a178c6fc728e4f5c7f50fb0e29301e7c3a"},
		{"colon1", 22, EGameMode{0}, 2, {0x59, 0x00}, 139, "eb5ed9199a09891b44d9834261aedf86612929ad"},
		{"colon1", 22, EGameMode{0}, 2, {0x59, 0x00}, 179, "cf103bbd6f97f9d5442691bce18390a1df4eee58"},
		{"colon2", 23, EGameMode{0}, 3, {0x3d, 0x00}, 19, "af2b58a55cb458836a2f0428d87ca4a5c49fb764"},
		{"colon2", 23, EGameMode{0}, 3, {0x3d, 0x00}, 59, "4d1ff7881992bf309371a3b0b46747e16303e6e6"},
		{"colon2", 23, EGameMode{0}, 3, {0x3d, 0x00}, 99, "92f8b0702077ab3acba16f28d2018bc48dc60f2b"},
		{"colon2", 23, EGameMode{0}, 3, {0x3d, 0x00}, 139, "285e7291a7fabdd3d67ad559f450def7399d1691"},
		{"colon2", 23, EGameMode{0}, 3, {0x3d, 0x00}, 179, "0825c57464bff5f83474a248d0b7558454a2f8c7"},
		{"creamclone", 24, EGameMode{1}, 0, {0x37, 0x59}, 19, "ca7f356395298218c2f5a9f85768f5aa12798430"},
		{"creamclone", 24, EGameMode{1}, 0, {0x37, 0x59}, 59, "9b8833d5cd17387d34ff432089287676d03b1ef4"},
		{"creamclone", 24, EGameMode{1}, 0, {0x37, 0x59}, 99, "2d4e1e80dea0f66800b38d85ba10696d98a0e6a9"},
		{"creamclone", 24, EGameMode{1}, 0, {0x37, 0x59}, 179, "555e8eb0bab225136035f9efe0d88fab47427b3e"},
		{"damn", 25, EGameMode{0}, 1, {0x59, 0x00}, 19, "5d1daebe621e9d5b6bab403a404836447583f136"},
		{"damn", 25, EGameMode{0}, 1, {0x59, 0x00}, 59, "b72acd38722693c7260caf1ab0d23bc6fac4c635"},
		{"damn", 25, EGameMode{0}, 1, {0x59, 0x00}, 99, "6e344a01496e20af81004e89ca4cb6aeff0bb44b"},
		{"damn", 25, EGameMode{0}, 1, {0x59, 0x00}, 179, "127d567ae0557b34d8b493e46c33e1046da9b99f"},
		{"damn2", 26, EGameMode{0}, 2, {0x3d, 0x00}, 19, "f634dd67ac36593f1468d4459f5bb810198db3a0"},
		{"damn2", 26, EGameMode{0}, 2, {0x3d, 0x00}, 59, "ec7150c63bf4fd5c291acd284af2baf3433e2be6"},
		{"damn2", 26, EGameMode{0}, 2, {0x3d, 0x00}, 99, "6a29f2327d9c17ca26cdd9ea3314d7551e2b5ade"},
		{"damn2", 26, EGameMode{0}, 2, {0x3d, 0x00}, 139, "31df33fa3aeb405bfd410dbcd80ff571840104d7"},
		{"damn2", 26, EGameMode{0}, 2, {0x3d, 0x00}, 179, "57ae1de4b8f7ca008bf8cf726569c4480c5870f9"},
		{"ddash2", 27, EGameMode{0}, 3, {0x37, 0x00}, 19, "94d38f1374744cf0f92dbda703a9ae7614d673bb"},
		{"ddash2", 27, EGameMode{0}, 3, {0x37, 0x00}, 59, "2ce1aa1d3349b758b70ef06824f01c994f1f718c"},
		{"ddash2", 27, EGameMode{0}, 3, {0x37, 0x00}, 99, "682e8dae2617a4d2fda113b73512b37152243bc8"},
		{"ddash2", 27, EGameMode{0}, 3, {0x37, 0x00}, 139, "1e8002b372b3a81fb4501938318a36745721f250"},
		{"ddash2", 27, EGameMode{0}, 3, {0x37, 0x00}, 179, "54a285f76f2ec2281a23e3294e7101ce789bfa1a"},
		{"diam001", 28, EGameMode{0}, 0, {0x59, 0x00}, 19, "ff594d2dc91c4704614924729d5b6536b9b59a9a"},
		{"diam001", 28, EGameMode{0}, 0, {0x59, 0x00}, 99, "41a24a74f246bae416ba830e04a45876ada59df6"},
		{"diam001", 28, EGameMode{0}, 0, {0x59, 0x00}, 139, "c2ababc758e0858d28091730cb7904ebf035d110"},
		{"diam001", 28, EGameMode{0}, 0, {0x59, 0x00}, 179, "3872b736a26440933a1a49cd1a320949d6bb7bfc"},
		{"diam1", 29, EGameMode{0}, 1, {0x3d, 0x00}, 19, "80f311ad36df1c32e9e7e434b63cf0699d8e35a1"},
		{"diam1", 29, EGameMode{0}, 1, {0x3d, 0x00}, 59, "614a23ab1c62e9326ff1bb547ddef9358bf94436"},
		{"diam1", 29, EGameMode{0}, 1, {0x3d, 0x00}, 99, "089a93b246a188c5d300997e4a40500cdf6841a7"},
		{"diam1", 29, EGameMode{0}, 1, {0x3d, 0x00}, 139, "101479d85601023365c39aa3da46567af4fc4350"},
		{"diam1", 29, EGameMode{0}, 1, {0x3d, 0x00}, 179, "452eec493b1afce2f5dded5240ca849c22c741b4"},
		{"diam3", 30, EGameMode{1}, 2, {0x37, 0x59}, 19, "12f1597062f1dfa6af5964a7458761786d5f5543"},
		{"diam3", 30, EGameMode{1}, 2, {0x37, 0x59}, 59, "f941cf9df2713041e70ed94561723cee010b80ed"},
		{"diam3", 30, EGameMode{1}, 2, {0x37, 0x59}, 139, "a9a60eb1fbaf96365eef826258ff70f221160330"},
		{"diam3", 30, EGameMode{1}, 2, {0x37, 0x59}, 179, "321cb9859751225feb10013311f8d38aefb065cf"},
		{"diamsecr", 31, EGameMode{0}, 3, {0x59, 0x00}, 19, "dc151481dbcdddef36fcd24e1f5bb16f2a6065e2"},
		{"diamsecr", 31, EGameMode{0}, 3, {0x59, 0x00}, 59, "d4cca887384eabf12affe10caff220aa2d68835f"},
		{"diamsecr", 31, EGameMode{0}, 3, {0x59, 0x00}, 99, "26a35cb751cfa5df8d729179f4e8069769bccba7"},
		{"diamsecr", 31, EGameMode{0}, 3, {0x59, 0x00}, 139, "a1c51ad0cbce99bf2a8d3524dae175e53d336115"},
		{"diamsecr", 31, EGameMode{0}, 3, {0x59, 0x00}, 179, "4b2d23d97450d398641ede4734de941a3990da3d"},
		{"dinolab1", 32, EGameMode{0}, 0, {0x3d, 0x00}, 19, "8ef6448bd07e239e0e1a57b19cb0669cef3ad3cf"},
		{"dinolab1", 32, EGameMode{0}, 0, {0x3d, 0x00}, 59, "43d24650971a805f8ec09298473cece1983f4039"},
		{"dinolab1", 32, EGameMode{0}, 0, {0x3d, 0x00}, 99, "29918986f89d63b615cb2bf8466be3283f43c2a1"},
		{"dinolab1", 32, EGameMode{0}, 0, {0x3d, 0x00}, 179, "d5ced08bced1e01853075be69e1da4d7ef76154d"},
		{"easter1", 33, EGameMode{0}, 1, {0x37, 0x00}, 19, "1f1cb957ac690f5861b74ba517fd28d3f63defa8"},
		{"easter1", 33, EGameMode{0}, 1, {0x37, 0x00}, 59, "d6639a6d97203baabe645c76b3708675eb6c9e92"},
		{"easter1", 33, EGameMode{0}, 1, {0x37, 0x00}, 99, "1e50a5e0e0855d015be8c358da4f20a145f4ecab"},
		{"easter1", 33, EGameMode{0}, 1, {0x37, 0x00}, 139, "dfbef64dfce4ddea9673e17e7baed966d6417de8"},
		{"easter1", 33, EGameMode{0}, 1, {0x37, 0x00}, 179, "63ed85f3219152bb5d463d62eb4b29d30b60d15a"},
		{"easter2", 34, EGameMode{0}, 2, {0x59, 0x00}, 19, "05a08bb4cc9fece782de355335013141bffe2e49"},
		{"easter2", 34, EGameMode{0}, 2, {0x59, 0x00}, 59, "6a61270151c6db5a8a2cf8bcdceb46a99502c833"},
		{"easter2", 34, EGameMode{0}, 2, {0x59, 0x00}, 99, "dbf51538348baff8afbb9fbd829c134e44648a6f"},
		{"easter2", 34, EGameMode{0}, 2, {0x59, 0x00}, 139, "6d87ef9a4207b510a1d23a9a7c6d301f4bbb8821"},
		{"easter2", 34, EGameMode{0}, 2, {0x59, 0x00}, 179, "aab6e8a143e95152d61d3ba95b295db95e8ebf73"},
		{"easter3", 35, EGameMode{0}, 3, {0x3d, 0x00}, 19, "07821ac567991d7be3d59b3e01a58b1604ddf652"},
		{"easter3", 35, EGameMode{0}, 3, {0x3d, 0x00}, 59, "c30ca6cefc8aa19760b7fe8f6a882515508fe835"},
		{"easter3", 35, EGameMode{0}, 3, {0x3d, 0x00}, 99, "d06472b4ad2efa382c07640a4cd349f796ccacb4"},
		{"easter3", 35, EGameMode{0}, 3, {0x3d, 0x00}, 139, "f35f1ec29f945f51c776cb2a585dfe00edc5bd87"},
		{"easter3", 35, EGameMode{0}, 3, {0x3d, 0x00}, 179, "184d5f057792ef4ecc1c3cf16e350e1930358c54"},
		{"elechaos", 36, EGameMode{1}, 0, {0x37, 0x59}, 19, "c257adfbdba1842478a4f2b7a3abe79320150b25"},
		{"elechaos", 36, EGameMode{1}, 0, {0x37, 0x59}, 59, "3e9701d509f1a8846b67be58250572fcf4427ef7"},
		{"elechaos", 36, EGameMode{1}, 0, {0x37, 0x59}, 99, "96cefd14f4073b85f45c22c82dd5f6eb262b7b29"},
		{"elechaos", 36, EGameMode{1}, 0, {0x37, 0x59}, 139, "1b3901738e4e227ce8c8cd261305b57f30e1f047"},
		{"elechaos", 36, EGameMode{1}, 0, {0x37, 0x59}, 179, "9cbb5731cc74dbcd4056c8c5e28d49da74645184"},
		{"falkenrace", 37, EGameMode{3}, 1, {0x59, 0x3d}, 19, "884c3b98b3735598845252b759bea61cdb4960f2"},
		{"falkenrace", 37, EGameMode{3}, 1, {0x59, 0x3d}, 59, "11f987b6613219cd0ca9e27cac7decffb9f3d143"},
		{"falkenrace", 37, EGameMode{3}, 1, {0x59, 0x3d}, 99, "2ceb803cfe01699d5e63a563e57ef95ee5b1ab24"},
		{"falkenrace", 37, EGameMode{3}, 1, {0x59, 0x3d}, 139, "37f9632cfc4aab2abf47aaa6fedf2e9783ed5aaf"},
		{"falkenrace", 37, EGameMode{3}, 1, {0x59, 0x3d}, 179, "8bee4109b38d72b0d38ed52d2e5cf635d0a18b79"},
		{"fastrace3", 38, EGameMode{3}, 2, {0x3d, 0x37}, 19, "db6ca0d20a0bf586e489b56cd8487cfdb25e3a67"},
		{"fastrace3", 38, EGameMode{3}, 2, {0x3d, 0x37}, 59, "d324ad6c2c70d96733c5c885d1380d680a08910f"},
		{"fastrace3", 38, EGameMode{3}, 2, {0x3d, 0x37}, 99, "4991f3f1aae966ee874e4941775f57393d5911fe"},
		{"fastrace3", 38, EGameMode{3}, 2, {0x3d, 0x37}, 139, "95b5316d45a58e31fd817331c6ba9f12005fa60a"},
		{"fastrace3", 38, EGameMode{3}, 2, {0x3d, 0x37}, 179, "89de25e9eb09ad401cfe43c9c015d5523f1663ac"},
		{"funky chicken", 39, EGameMode{0}, 3, {0x37, 0x00}, 19, "35e1a6a7821f5481ace2fcccaf4b4760e3a1f214"},
		{"funky chicken", 39, EGameMode{0}, 3, {0x37, 0x00}, 59, "b0c17a1cc41d1052b4f35db8f6e6b41c5a29d594"},
		{"funky chicken", 39, EGameMode{0}, 3, {0x37, 0x00}, 99, "713c3e051714deaa1c610040aff1fff1923cbefe"},
		{"funky chicken", 39, EGameMode{0}, 3, {0x37, 0x00}, 139, "aab0761e2ce9bd1be4789fd6fa1f60a6c3834e75"},
		{"funky chicken", 39, EGameMode{0}, 3, {0x37, 0x00}, 179, "f850497086c8533c001c0d3a9800ea17b34f319f"},
		{"garglair", 40, EGameMode{0}, 0, {0x59, 0x00}, 19, "ced6ab934300613ccced9f66f8ccd93ba140dacc"},
		{"garglair", 40, EGameMode{0}, 0, {0x59, 0x00}, 59, "acb8425f5fe9ad7bbbb772c2911c692f39a14e92"},
		{"garglair", 40, EGameMode{0}, 0, {0x59, 0x00}, 99, "81e707d0c78f8f400dab33b431126a8fe3e271fc"},
		{"garglair", 40, EGameMode{0}, 0, {0x59, 0x00}, 139, "ed358e11e804d45a094e7752239a0f8f2316b438"},
		{"garglair", 40, EGameMode{0}, 0, {0x59, 0x00}, 179, "c908f3c3068ecdc2d21490623867a0b3b7b58708"},
		{"guess", 41, EGameMode{0}, 1, {0x3d, 0x00}, 19, "f98406db5e2be2cec888481c7ccad58b59c782a1"},
		{"guess", 41, EGameMode{0}, 1, {0x3d, 0x00}, 59, "f49149a59d44b89f695fe0c1ad5de41949330b92"},
		{"guess", 41, EGameMode{0}, 1, {0x3d, 0x00}, 99, "5d6d5ae133203e9bb1a24103b64b85ea2f19715a"},
		{"guess", 41, EGameMode{0}, 1, {0x3d, 0x00}, 139, "bde6d1fc94f22dc8c099c98ff3969dbcb5365577"},
		{"guess", 41, EGameMode{0}, 1, {0x3d, 0x00}, 179, "3410ba047a0fbfeeb8a39d492c283d6871e0ef41"},
		{"haunted1", 42, EGameMode{1}, 2, {0x37, 0x59}, 19, "f3f668d767ed26ee46b9a0d4c397ce06f1e2f150"},
		{"haunted1", 42, EGameMode{1}, 2, {0x37, 0x59}, 59, "a8f5102b4850646c9c1cacdf9f3edb6296dba19c"},
		{"haunted1", 42, EGameMode{1}, 2, {0x37, 0x59}, 99, "ca83bd989d5108b3e43addcaabe95970fe092143"},
		{"haunted1", 42, EGameMode{1}, 2, {0x37, 0x59}, 139, "ff0b1798d78c3e212d3a06d05dbd7627fd73c660"},
		{"haunted1", 42, EGameMode{1}, 2, {0x37, 0x59}, 179, "223248a0081fb670a3648bdeb8c1e9a8d672013a"},
		{"haunted2", 43, EGameMode{0}, 3, {0x59, 0x00}, 19, "593b797de58e9399b05f237d5c5cecf381238d59"},
		{"haunted2", 43, EGameMode{0}, 3, {0x59, 0x00}, 59, "cbb827da87fccc6a295f9971bf53c32df662f209"},
		{"haunted2", 43, EGameMode{0}, 3, {0x59, 0x00}, 139, "d7a1b0f714812cfa19ff5a046d6ae1964fbd1e4e"},
		{"haunted2", 43, EGameMode{0}, 3, {0x59, 0x00}, 179, "699654d6d3a2c1d41c651262d7f131fcb9735994"},
		{"haunted3", 44, EGameMode{0}, 0, {0x3d, 0x00}, 19, "54bcfdddcdabf9a7ab9e2e71b052197589a0c292"},
		{"haunted3", 44, EGameMode{0}, 0, {0x3d, 0x00}, 59, "06ad822fc232ccad2c8ecd702cf68cff40aec82e"},
		{"haunted3", 44, EGameMode{0}, 0, {0x3d, 0x00}, 99, "cf64ee2e42e1dd34f0d8efaef07977b761ae5392"},
		{"haunted3", 44, EGameMode{0}, 0, {0x3d, 0x00}, 139, "d8735491ce707703189be3a6a0c83c9ac68fcc19"},
		{"haunted3", 44, EGameMode{0}, 0, {0x3d, 0x00}, 179, "daf5077fec1b6228a3a4746202fcb80bc8fcca43"},
		{"hell", 45, EGameMode{0}, 1, {0x37, 0x00}, 19, "e32528cd23457fedf07777fc1203d6ac9c57475a"},
		{"hell", 45, EGameMode{0}, 1, {0x37, 0x00}, 59, "32d206faf049504bc7bdbf425937586dee345d6f"},
		{"hell", 45, EGameMode{0}, 1, {0x37, 0x00}, 99, "93a00ab3efeac6b59e322a110e12bdec32b06e67"},
		{"hell2", 46, EGameMode{0}, 2, {0x59, 0x00}, 19, "6699830b336e00c4702785ef320457b113179fed"},
		{"hell2", 46, EGameMode{0}, 2, {0x59, 0x00}, 59, "e934d7b7d77b6efc6327bc0e8e00490360139b33"},
		{"hell2", 46, EGameMode{0}, 2, {0x59, 0x00}, 99, "0808bb34daa96007c6e3adb4c824f7f1c0bf2fed"},
		{"hell2", 46, EGameMode{0}, 2, {0x59, 0x00}, 139, "95b2493cea7651cad5b5dd157d73994704facf9e"},
		{"hell2", 46, EGameMode{0}, 2, {0x59, 0x00}, 179, "dcd8d4604114dcaf6a9dd0d491bf14024f5794d6"},
		{"jung1", 47, EGameMode{0}, 3, {0x3d, 0x00}, 19, "d96f80115f57cf2901bf4904244db7c99f6c140c"},
		{"jung1", 47, EGameMode{0}, 3, {0x3d, 0x00}, 59, "a182bc1d64e363b6dd027f5919e65114c8311c58"},
		{"jung1", 47, EGameMode{0}, 3, {0x3d, 0x00}, 99, "3a2dcd7ab806c72e763a73fd9deb13d9193d4daf"},
		{"jung1", 47, EGameMode{0}, 3, {0x3d, 0x00}, 139, "6962d7fec27abed1c1a2f196b0757e8fd83a8ffa"},
		{"jung1", 47, EGameMode{0}, 3, {0x3d, 0x00}, 179, "bdf0b87ec5c6668b31ede5e3f95b963a82b31355"},
		{"jung2", 48, EGameMode{1}, 0, {0x37, 0x59}, 19, "b8d2dc88a50d784b356362672e4bd1efa6030720"},
		{"jung2", 48, EGameMode{1}, 0, {0x37, 0x59}, 59, "aeeebfbed5e02e13e219cf9b5c4f9c3a8a7499ff"},
		{"jung2", 48, EGameMode{1}, 0, {0x37, 0x59}, 99, "b0cb0f611350c062a38cdf3e0d8b1382cc1a8f7b"},
		{"jung2", 48, EGameMode{1}, 0, {0x37, 0x59}, 139, "b22cf0686ea45e9da1cafc49ff86d39d1f322ad1"},
		{"jung2", 48, EGameMode{1}, 0, {0x37, 0x59}, 179, "e777b9d8dcc6f366a32054af2d40342a6468567d"},
		{"labrat1", 49, EGameMode{0}, 1, {0x59, 0x00}, 19, "f6ff48030da4fc5dace2a53863c5496465d3692e"},
		{"labrat1", 49, EGameMode{0}, 1, {0x59, 0x00}, 59, "20c9e1096edfac62ce2d664eb4aef98b28707bb0"},
		{"labrat1", 49, EGameMode{0}, 1, {0x59, 0x00}, 139, "0a461fbf5ef0f52cf0691febf48095c54a6b8213"},
		{"labrat2", 50, EGameMode{0}, 2, {0x3d, 0x00}, 19, "c34fff4c0bdd1e06d27531f086989674b5787537"},
		{"labrat2", 50, EGameMode{0}, 2, {0x3d, 0x00}, 99, "0069dfd8c6efd00aca2fd1acf87ee82d06ec3f77"},
		{"labrat3", 51, EGameMode{0}, 3, {0x37, 0x00}, 19, "179363f8c1b9e7e7cdbfe5cad31dbf641ee6eb9b"},
		{"labrat3", 51, EGameMode{0}, 3, {0x37, 0x00}, 59, "627c350d826f51d84560a7c7b97b25f45ade015d"},
		{"labrat3", 51, EGameMode{0}, 3, {0x37, 0x00}, 99, "a64b1c1503060abf80d44d7700145c8a7f8a6e2f"},
		{"labrat3", 51, EGameMode{0}, 3, {0x37, 0x00}, 139, "359c3d2506bf684ac88bb283a1b98adf31e92e20"},
		{"labrat3", 51, EGameMode{0}, 3, {0x37, 0x00}, 179, "a7e49be3ff54672941e5210497e4e9731f1a4912"},
		{"medivo1", 52, EGameMode{0}, 0, {0x59, 0x00}, 19, "58176be47e3e4ead55af4bdbbfd47fb0c7dd6d5d"},
		{"medivo1", 52, EGameMode{0}, 0, {0x59, 0x00}, 59, "db3c6a07f95215170b27971963d5180fcc102fb8"},
		{"medivo1", 52, EGameMode{0}, 0, {0x59, 0x00}, 99, "5cb95c63cafae606731ae8a096754e0cb15830de"},
		{"medivo1", 52, EGameMode{0}, 0, {0x59, 0x00}, 139, "2840868d48ee683cb883d5d5aa28b8426a151bbf"},
		{"medivo1", 52, EGameMode{0}, 0, {0x59, 0x00}, 179, "03f4f930a59fc8816d8bfc845bfb5622c534bea2"},
		{"medivo2", 53, EGameMode{0}, 1, {0x3d, 0x00}, 19, "44f6b83e2dda0599eee78ded6cb5dda106be7137"},
		{"medivo2", 53, EGameMode{0}, 1, {0x3d, 0x00}, 59, "245fa27015e6fbbcee0c38b20adcb47df3dc57be"},
		{"medivo2", 53, EGameMode{0}, 1, {0x3d, 0x00}, 99, "ae133276a217e40594d8ce5417450d9ba1143c34"},
		{"medivo2", 53, EGameMode{0}, 1, {0x3d, 0x00}, 179, "99185c6eaa7118444d341f607cf5e59603f7914f"},
		{"meztrs01", 54, EGameMode{4}, 2, {0x37, 0x59}, 59, "cfdc47467d66c96b7cd775e2bcbeb6c7dcbe2efc"},
		{"meztrs01", 54, EGameMode{4}, 2, {0x37, 0x59}, 99, "9519eb6906945c60abf5b03060eeb1646eceaa23"},
		{"meztrs01", 54, EGameMode{4}, 2, {0x37, 0x59}, 139, "7126000da4a9bbe03ecf81f647ba0b23637d80bd"},
		{"meztrs01", 54, EGameMode{4}, 2, {0x37, 0x59}, 179, "d33ed9b6fd3a9f75118a7b0cf44bbcb56efbad53"},
		{"meztrs02", 55, EGameMode{4}, 3, {0x59, 0x3d}, 19, "f5105db9bb096003cc82af5af645f7bd7d30a82c"},
		{"meztrs02", 55, EGameMode{4}, 3, {0x59, 0x3d}, 59, "ec38519dd01ac85336cf8cad6bec7bb503119c14"},
		{"meztrs02", 55, EGameMode{4}, 3, {0x59, 0x3d}, 99, "b66763ba30d3aa8571803eabf5d056803ea77b4e"},
		{"meztrs02", 55, EGameMode{4}, 3, {0x59, 0x3d}, 139, "2abd31c11af4235e81ab521266ccbd6ca1579586"},
		{"meztrs02", 55, EGameMode{4}, 3, {0x59, 0x3d}, 179, "18de39216fe4f9b87a8d5e0d41fcab55180d912f"},
		{"ml_qob", 56, EGameMode{0}, 0, {0x3d, 0x00}, 19, "f041ae75047dd349c66bf0959b75b0f021ee26a1"},
		{"ml_qob", 56, EGameMode{0}, 0, {0x3d, 0x00}, 59, "4a748a733dcb7bf7bcbec8ef49077d3f56e58928"},
		{"ml_qob", 56, EGameMode{0}, 0, {0x3d, 0x00}, 99, "76c67fe64d589a90d065370eb66dcb350081e61e"},
		{"ml_qob", 56, EGameMode{0}, 0, {0x3d, 0x00}, 139, "f137a11beae5ae3fb27f4ecbac27ad4ef3533ee6"},
		{"ml_qob", 56, EGameMode{0}, 0, {0x3d, 0x00}, 179, "33edb597da8d92796ce11ac55ef67d463e4c9ea5"},
		{"ml_qobclone", 57, EGameMode{0}, 1, {0x37, 0x00}, 19, "c0eda69cd5e6b198545c8a2c09b0df0f3fd82b1c"},
		{"ml_qobclone", 57, EGameMode{0}, 1, {0x37, 0x00}, 59, "f9ebd6fd884a565eee8484476acaad82070906de"},
		{"ml_qobclone", 57, EGameMode{0}, 1, {0x37, 0x00}, 99, "6f34beffc7e76bbc5a7785ff8711776b0ad9aaf4"},
		{"ml_qobclone", 57, EGameMode{0}, 1, {0x37, 0x00}, 139, "bae6d97b475d7aabfe23e1ee493a46278d895184"},
		{"ml_qobclone", 57, EGameMode{0}, 1, {0x37, 0x00}, 179, "b925779f77096797bb2b6200e6bce51ee18ba84f"},
		{"ml_qobcred", 58, EGameMode{0}, 2, {0x59, 0x00}, 19, "cb6fbffc4082412dd1e1adf8d8a0cb448642d669"},
		{"ml_qobcred", 58, EGameMode{0}, 2, {0x59, 0x00}, 59, "989d8522c892ed396e3bdc42fa3b8659001b8097"},
		{"ml_qobcred", 58, EGameMode{0}, 2, {0x59, 0x00}, 99, "4dc7f71c6f2376a64f430f7c9c57d1d2ef7f4706"},
		{"ml_qobcred", 58, EGameMode{0}, 2, {0x59, 0x00}, 139, "01d7c48abd5e8e3813395b242de0efe37e2f404f"},
		{"ml_qobmenu", 59, EGameMode{0}, 3, {0x3d, 0x00}, 99, "6cf323c3c9bac68ecf6a3d1edc90c93d3ffb6dca"},
		{"ml_qobmenu", 59, EGameMode{0}, 3, {0x3d, 0x00}, 139, "039d91a04a414cb6b42bf2426592b301088efe65"},
		{"ml_qobmenu", 59, EGameMode{0}, 3, {0x3d, 0x00}, 179, "94d1e833866f138cc335dd333ac55398c71f5472"},
		{"ml_qobonus", 60, EGameMode{1}, 0, {0x37, 0x59}, 19, "9a00f1fba13f3bdc88a3a6dbafd86991335a1b52"},
		{"ml_qobonus", 60, EGameMode{1}, 0, {0x37, 0x59}, 99, "bc5822f27b910edc9b3656c9e1509544afee0548"},
		{"ml_sting", 62, EGameMode{0}, 2, {0x3d, 0x00}, 19, "30c2778e46bc3588f9ade7eba40a0a129632a841"},
		{"ml_sting", 62, EGameMode{0}, 2, {0x3d, 0x00}, 59, "c3d3788ee899025ea741f281a2c216c5815af7e3"},
		{"ml_sting", 62, EGameMode{0}, 2, {0x3d, 0x00}, 99, "cbf675dbff35da86925b038ed871352f14bf15a8"},
		{"ml_sting", 62, EGameMode{0}, 2, {0x3d, 0x00}, 139, "eaaada2689ad092589341de454f4ecf0fcef0d80"},
		{"ml_sting", 62, EGameMode{0}, 2, {0x3d, 0x00}, 179, "036e57010d2a82af63fab8eb8c40b652e3289e91"},
		{"peachb", 63, EGameMode{0}, 3, {0x37, 0x00}, 19, "259d0540f4e687d64d2822c687fb29a61e417a32"},
		{"peachb", 63, EGameMode{0}, 3, {0x37, 0x00}, 59, "edc780fbe52f123ac8f498fb5d59961709e5dded"},
		{"peachb", 63, EGameMode{0}, 3, {0x37, 0x00}, 99, "7e11368826dfaddd2c7d331fd2429a315acca1cf"},
		{"peachb", 63, EGameMode{0}, 3, {0x37, 0x00}, 139, "07e957d8d64772b45873cdb7c252414b8b5c72c7"},
		{"peachb", 63, EGameMode{0}, 3, {0x37, 0x00}, 179, "2ebfa4dc40cf15556afc373a7493736d98043090"},
		{"phils1", 64, EGameMode{0}, 0, {0x59, 0x00}, 19, "acb1a946fa6e4a93c48df1e87ee529357634ae6f"},
		{"phils1", 64, EGameMode{0}, 0, {0x59, 0x00}, 59, "132c2862a319fa6d2ffdc7f524ac703d8670f405"},
		{"phils1", 64, EGameMode{0}, 0, {0x59, 0x00}, 99, "c0357eb1529cd940989c0265cc278f8b48791d3d"},
		{"phils1", 64, EGameMode{0}, 0, {0x59, 0x00}, 139, "73811d78f22083e19aef8c317bb9c83f163c3ecb"},
		{"phils1", 64, EGameMode{0}, 0, {0x59, 0x00}, 179, "1ed019dd4eb70d793a5b808025dcff1e97f21fee"},
		{"psych1", 65, EGameMode{0}, 1, {0x3d, 0x00}, 19, "269b560d87111a622b6fc468e527cc4d42eb5196"},
		{"psych1", 65, EGameMode{0}, 1, {0x3d, 0x00}, 59, "30ef57ca5ed44de9c4d962347cdcc73be6884553"},
		{"psych1", 65, EGameMode{0}, 1, {0x3d, 0x00}, 99, "5ad330dc2d1858353b7c5a20c10751f4bf4b58d0"},
		{"psych1", 65, EGameMode{0}, 1, {0x3d, 0x00}, 139, "e208d7f2c413085976da60e3de992fb3aa06f912"},
		{"psych1", 65, EGameMode{0}, 1, {0x3d, 0x00}, 179, "186d0801443ff681ae41c681185fe3255aac12b8"},
		{"psych2", 66, EGameMode{1}, 2, {0x37, 0x59}, 19, "18e9a0d238c0da8b5766df22626d4cd261d90663"},
		{"psych2", 66, EGameMode{1}, 2, {0x37, 0x59}, 59, "f8822556c5608c45218dda413e45f68e9664a65f"},
		{"psych2", 66, EGameMode{1}, 2, {0x37, 0x59}, 99, "dbaca0c9fbec71252f806da8f4b69b782630c5ea"},
		{"psych2", 66, EGameMode{1}, 2, {0x37, 0x59}, 139, "567655acb874b39c37fe974381b537781f2a95f0"},
		{"psych2", 66, EGameMode{1}, 2, {0x37, 0x59}, 179, "3aa8ffab5b6d3b3d6ea22500274e68ceef919d38"},
		{"psych3", 67, EGameMode{0}, 3, {0x59, 0x00}, 19, "a23af6139165e4af858372bec1560ec7aa562524"},
		{"psych3", 67, EGameMode{0}, 3, {0x59, 0x00}, 59, "719904b1a811cebe3fec886166fc124786f39a2b"},
		{"psych3", 67, EGameMode{0}, 3, {0x59, 0x00}, 99, "aa23974f8d2f567187868660813e53a5130c5bcd"},
		{"psych3", 67, EGameMode{0}, 3, {0x59, 0x00}, 139, "3b1f63c1a9da5328e188acc77e0407be3d3fd035"},
		{"psych3", 67, EGameMode{0}, 3, {0x59, 0x00}, 179, "7d26e3c6568c7b39f28b737ed8c437546607e090"},
		{"race1", 68, EGameMode{3}, 0, {0x3d, 0x37}, 19, "93ffabd1daf3e541166c4d4239a10d4f1285cd9d"},
		{"race1", 68, EGameMode{3}, 0, {0x3d, 0x37}, 59, "506872358446096e66631bb4961a8619c8e8f25a"},
		{"race1", 68, EGameMode{3}, 0, {0x3d, 0x37}, 99, "263d6e9fcedf9384f78a1b31eddf4658c83f703c"},
		{"race1", 68, EGameMode{3}, 0, {0x3d, 0x37}, 139, "2d88679eb5cc7e2dbe06c3e723373e47d46f46ca"},
		{"race1", 68, EGameMode{3}, 0, {0x3d, 0x37}, 179, "7cd9d1f56881bb3b24162b8a38c20cfce0c7bf69"},
		{"race2", 69, EGameMode{3}, 1, {0x37, 0x59}, 19, "0fb8712e8547458359181a0652b7a4f537635be1"},
		{"race2", 69, EGameMode{3}, 1, {0x37, 0x59}, 59, "4796fe381a7be714ee454a0a6b25aa6d33787326"},
		{"race2", 69, EGameMode{3}, 1, {0x37, 0x59}, 99, "f5fee7d9854b339eaccdc8af0086457979f0b1a4"},
		{"race2", 69, EGameMode{3}, 1, {0x37, 0x59}, 139, "aca7773f4c26973143fe1b5090fedb4fb5eb43a2"},
		{"race2", 69, EGameMode{3}, 1, {0x37, 0x59}, 179, "96c8af6724f90b13ceb543dbd24af24fcadd5e11"},
		{"race3", 70, EGameMode{3}, 2, {0x59, 0x3d}, 19, "f9d3fe47957027b61bd085e09f11ca933002f566"},
		{"race3", 70, EGameMode{3}, 2, {0x59, 0x3d}, 59, "974826508f414b0ff1a9e52e309656342f349394"},
		{"race3", 70, EGameMode{3}, 2, {0x59, 0x3d}, 99, "a24a1d37b0fd7c9397b8d8a974fa45e83a86720f"},
		{"race3", 70, EGameMode{3}, 2, {0x59, 0x3d}, 139, "efe4c190b6e197e88b1a8add596efeed54950014"},
		{"race3", 70, EGameMode{3}, 2, {0x59, 0x3d}, 179, "c1f091dff82e89ccf08a19737224b48812a21c2d"},
		{"share1", 71, EGameMode{0}, 3, {0x3d, 0x00}, 19, "3b0ce9a56bb9a8cd78f0ad60542d67a84b4edd1e"},
		{"share1", 71, EGameMode{0}, 3, {0x3d, 0x00}, 99, "758f81622f527a9035cd90f113084428ff8b6e86"},
		{"share1", 71, EGameMode{0}, 3, {0x3d, 0x00}, 139, "b7e7be3dd4a6f33530cbfb27b890cc5998bf43f9"},
		{"share1", 71, EGameMode{0}, 3, {0x3d, 0x00}, 179, "42475da6db5e96a5ac0314a1470779386b5b8344"},
		{"share2", 72, EGameMode{1}, 0, {0x37, 0x59}, 19, "7946f8faa2b61761db8f8f33b1dd20327ff65925"},
		{"share2", 72, EGameMode{1}, 0, {0x37, 0x59}, 59, "05032468e24d28e3a6745140e37a83bd4e3de74d"},
		{"share2", 72, EGameMode{1}, 0, {0x37, 0x59}, 99, "3c93c53fb5a4374fa18d1924431c83448e0d4067"},
		{"share2", 72, EGameMode{1}, 0, {0x37, 0x59}, 139, "8108b58d5194c75435954e0bd6da6701faaec8f8"},
		{"share2", 72, EGameMode{1}, 0, {0x37, 0x59}, 179, "213184d2d210f8bfb80ea78956d533982317bf03"},
		{"share3", 73, EGameMode{0}, 1, {0x59, 0x00}, 19, "f9328b55c23cef0e11d17caaf8fc736a1a709609"},
		{"share3", 73, EGameMode{0}, 1, {0x59, 0x00}, 59, "fc091ff762b3970b180bf3f21177d2c37b43e97a"},
		{"share3", 73, EGameMode{0}, 1, {0x59, 0x00}, 99, "8e5b903d395dfb92d82a477ec2144dcab512ceef"},
		{"share3", 73, EGameMode{0}, 1, {0x59, 0x00}, 139, "59343b551c971b68852b8367e5fcc15ea59227f6"},
		{"share3", 73, EGameMode{0}, 1, {0x59, 0x00}, 179, "a555d3d1be9eaf72521596917d95785510f861d4"},
		{"sharect2", 74, EGameMode{5}, 2, {0x3d, 0x37}, 19, "5f67f40df6f3089458d20355926b53317f3caa6c"},
		{"sharect2", 74, EGameMode{5}, 2, {0x3d, 0x37}, 59, "ae2372282a7f9f976ecb9acaf5730e8f425c2c90"},
		{"sharect2", 74, EGameMode{5}, 2, {0x3d, 0x37}, 99, "47e2f5ecc3b6c8efc617937dc30bf7c5d2c65a4d"},
		{"sharect2", 74, EGameMode{5}, 2, {0x3d, 0x37}, 139, "3704cb811327494fbdb2396aed8126f9f3207800"},
		{"sharect2", 74, EGameMode{5}, 2, {0x3d, 0x37}, 179, "e62353c1a99ca00e462c27c4c111e14411f2a480"},
		{"sharectf", 75, EGameMode{5}, 3, {0x37, 0x59}, 19, "5bcbaf0f33404fb76d005145b3f4af14e80f47bc"},
		{"sharectf", 75, EGameMode{5}, 3, {0x37, 0x59}, 59, "01b457905b82ab489180e454fd13976f577ff721"},
		{"sharectf", 75, EGameMode{5}, 3, {0x37, 0x59}, 99, "1548a7e5bfec39086d756a2455fd2ebc3b7a82bd"},
		{"sharectf", 75, EGameMode{5}, 3, {0x37, 0x59}, 139, "c602ebcb494325d4c8a842ad8f3b090af667857a"},
		{"sharectf", 75, EGameMode{5}, 3, {0x37, 0x59}, 179, "23dd35e0298a780b1528a9800a3de20a25dbd67b"},
		{"sharetrs", 76, EGameMode{4}, 0, {0x59, 0x3d}, 19, "734a6f6f1949f86b46f79a594fa76c051216b9bd"},
		{"sharetrs", 76, EGameMode{4}, 0, {0x59, 0x3d}, 59, "f55f1d2014cd02ac61d67138af6214a35cc1062e"},
		{"sharetrs", 76, EGameMode{4}, 0, {0x59, 0x3d}, 99, "386de56b702cf29cd163d2e8246fb2e365a91d27"},
		{"sharetrs", 76, EGameMode{4}, 0, {0x59, 0x3d}, 139, "95d0f36e8d20b9366c0fe8503368b033d3d72d0d"},
		{"sharetrs", 76, EGameMode{4}, 0, {0x59, 0x3d}, 179, "3dbbdf8e8da47710cf59f7da1a56886cd3576299"},
		{"spam001", 77, EGameMode{0}, 1, {0x3d, 0x00}, 19, "a88fdf3ccb48a2b0f8a1bcb1c440888a0a9ea5bb"},
		{"spam001", 77, EGameMode{0}, 1, {0x3d, 0x00}, 59, "9d583776200daeef31023e0dd0575b54d023c5fd"},
		{"spam001", 77, EGameMode{0}, 1, {0x3d, 0x00}, 99, "49f8db522861323996c0c76100b2cc2e863b83a9"},
		{"spam001", 77, EGameMode{0}, 1, {0x3d, 0x00}, 139, "2f065b2e893993d8543d68f90e3573a6854cd959"},
		{"spam001", 77, EGameMode{0}, 1, {0x3d, 0x00}, 179, "5f889ae6d0bc5607884eac7ee38b5053f8f55de8"},
		{"spam003", 78, EGameMode{1}, 2, {0x37, 0x59}, 59, "2ffd70db209a99e0510d0e62295c694f2b008a7a"},
		{"spam003", 78, EGameMode{1}, 2, {0x37, 0x59}, 99, "d1b2d148f0145db6b3a26123048f06e4ee55c67c"},
		{"spam003", 78, EGameMode{1}, 2, {0x37, 0x59}, 139, "dd5aa52b6ae07af1bf6e34aa72708714b28a08e1"},
		{"spam003", 78, EGameMode{1}, 2, {0x37, 0x59}, 179, "a73b4ed26cb9024ad4f563307b93e920524b7744"},
		{"spam201", 79, EGameMode{0}, 3, {0x59, 0x00}, 19, "5dd72af2b90d144614d03c8ed2cd0d18cbaa3f78"},
		{"spam201", 79, EGameMode{0}, 3, {0x59, 0x00}, 59, "b9c340c081df5912c0b76049a462db02757d4372"},
		{"spam201", 79, EGameMode{0}, 3, {0x59, 0x00}, 99, "e16b2fa74e70825527a108122f9f464b106ccfed"},
		{"spam201", 79, EGameMode{0}, 3, {0x59, 0x00}, 139, "e45898d89d5f10040a64ccd254f7be830b8a491f"},
		{"spam201", 79, EGameMode{0}, 3, {0x59, 0x00}, 179, "df4a9a1c7f62d2a9f7e2567876813b970319bd65"},
		{"town1", 80, EGameMode{0}, 0, {0x3d, 0x00}, 19, "dc5ee97699d26a9ba4a35779cd79c6d172fa6168"},
		{"town1", 80, EGameMode{0}, 0, {0x3d, 0x00}, 59, "3aa2ccf101c8151be108bad9f06c9f98fbc3f22a"},
		{"town1", 80, EGameMode{0}, 0, {0x3d, 0x00}, 139, "25c367ddd01c6663c5ba5aefc7e88cc3e5807074"},
		{"town1", 80, EGameMode{0}, 0, {0x3d, 0x00}, 179, "a0273957322e5ec44023712beee94d51905ae761"},
		{"town2", 81, EGameMode{0}, 1, {0x37, 0x00}, 19, "6d307d56b5ff88da1f0a5638823b848b148f700c"},
		{"town2", 81, EGameMode{0}, 1, {0x37, 0x00}, 59, "8eca9549c3eea2dc0bd05a07919468d9ebbf9ef9"},
		{"town2", 81, EGameMode{0}, 1, {0x37, 0x00}, 99, "9c8052ff85eefb058e8c97b550425d61f0ca91bd"},
		{"town2", 81, EGameMode{0}, 1, {0x37, 0x00}, 139, "59a59d7721fe2621d09126077a9d0c6abca0925c"},
		{"town2", 81, EGameMode{0}, 1, {0x37, 0x00}, 179, "6d533e036e9577eb947e9f39bb2c0a018b1df711"},
		{"town3", 82, EGameMode{0}, 2, {0x59, 0x00}, 19, "1cc34e63b433bdd45d9cd6d67daa04833bf19aa9"},
		{"town3", 82, EGameMode{0}, 2, {0x59, 0x00}, 59, "6be8dfab1a5f4ce49b9d051e8a8b610fa6090564"},
		{"town3", 82, EGameMode{0}, 2, {0x59, 0x00}, 99, "6d997eaab0b9be8df339735e963ec87104073baf"},
		{"town3", 82, EGameMode{0}, 2, {0x59, 0x00}, 139, "e0d06f74d5f2c00ee5e8c2d11fae3a186bcf738e"},
		{"town3", 82, EGameMode{0}, 2, {0x59, 0x00}, 179, "6bfa653dd146923c89913c5798c268a9d0662ee0"},
		{"trainer", 83, EGameMode{0}, 3, {0x3d, 0x00}, 19, "af1941345b73376949b24000c95f1a289749891d"},
		{"trainer", 83, EGameMode{0}, 3, {0x3d, 0x00}, 59, "7a48650733812388971d3810d5603dcb8e97ded7"},
		{"trainer", 83, EGameMode{0}, 3, {0x3d, 0x00}, 99, "20e1adb6b045fd3346993a56f8af69daa0d566e0"},
		{"trainer", 83, EGameMode{0}, 3, {0x3d, 0x00}, 139, "d9e54badc3d90bb447eca2d38786a1da7abaff5f"},
		{"trainer", 83, EGameMode{0}, 3, {0x3d, 0x00}, 179, "0e47099a872669604ee63b1731c8d60d275082bd"},
		{"treasur1", 84, EGameMode{4}, 0, {0x37, 0x59}, 19, "b503e1e5d990d2bcb60faf6ad69a43177f1fb67a"},
		{"treasur1", 84, EGameMode{4}, 0, {0x37, 0x59}, 59, "a5973406342c482205201bf2938bf9d98bdc9855"},
		{"treasur1", 84, EGameMode{4}, 0, {0x37, 0x59}, 99, "410060c0f17fe25e2bc86b0f4f0d725d9e0671aa"},
		{"treasur1", 84, EGameMode{4}, 0, {0x37, 0x59}, 139, "715af4f1fa40e4795cc5bdab15c72ec524062bee"},
		{"treasur1", 84, EGameMode{4}, 0, {0x37, 0x59}, 179, "f80b1e94d35b94b390d8e7a77562022f7c1e4205"},
		{"treasur2", 85, EGameMode{4}, 1, {0x59, 0x3d}, 19, "0adb75201ca2800becf7a1e899c614468d90fcae"},
		{"treasur2", 85, EGameMode{4}, 1, {0x59, 0x3d}, 59, "cb701daed8e406269fd6e4d61bcb5021449d714a"},
		{"treasur2", 85, EGameMode{4}, 1, {0x59, 0x3d}, 99, "d2a3a094b73faf4fb278ef41aa88fb41364f9633"},
		{"treasur2", 85, EGameMode{4}, 1, {0x59, 0x3d}, 139, "ac0c0138db5ea56b8e1df3ae441fd7dd8accf47b"},
		{"treasur2", 85, EGameMode{4}, 1, {0x59, 0x3d}, 179, "b01e29d49af487bc448cd63352f1df683fd4d81f"},
		{"treasur3", 86, EGameMode{4}, 2, {0x3d, 0x37}, 19, "cb8925917406c2c62d2482c53ea30ed6165ae597"},
		{"treasur3", 86, EGameMode{4}, 2, {0x3d, 0x37}, 59, "6453fd33d59b992fe362dc411d6937e16bcaaacf"},
		{"treasur3", 86, EGameMode{4}, 2, {0x3d, 0x37}, 99, "eb603a223e71e9f805ec79a33a4d4640d335e481"},
		{"treasur3", 86, EGameMode{4}, 2, {0x3d, 0x37}, 139, "f892a47a86c6eeebfd6228cdb3446e1c835037e9"},
		{"treasur3", 86, EGameMode{4}, 2, {0x3d, 0x37}, 179, "934fb42630b03c29ebfe1fee85f6e12714643e42"},
		{"tube1", 87, EGameMode{0}, 3, {0x37, 0x00}, 19, "a9eee7f8dfeca7cf5dab312496d22c032845ac72"},
		{"tube1", 87, EGameMode{0}, 3, {0x37, 0x00}, 59, "27c03eda3e90134a672229c72a08d0091544b44c"},
		{"tube1", 87, EGameMode{0}, 3, {0x37, 0x00}, 99, "d62bb2750ebe4fd0f781802775ff84096872d778"},
		{"tube1", 87, EGameMode{0}, 3, {0x37, 0x00}, 139, "a1e31f869594cfa911d31498b6f0c4fbf6553efb"},
		{"tube1", 87, EGameMode{0}, 3, {0x37, 0x00}, 179, "7fc3fd45cda04cffb33e2f04f2f1b069a3592cfe"},
		{"tube2", 88, EGameMode{0}, 0, {0x59, 0x00}, 19, "251891f1e65e96cf88b8c92f56256f3350bcfc6b"},
		{"tube2", 88, EGameMode{0}, 0, {0x59, 0x00}, 59, "4bcf616023ad3489a2e5a7815655ea8b850bd1be"},
		{"tube2", 88, EGameMode{0}, 0, {0x59, 0x00}, 99, "edfe1323a5314918fbc0553db29d0723689179d5"},
		{"tube2", 88, EGameMode{0}, 0, {0x59, 0x00}, 139, "db91bbb232ff0b7e6d7ac3e056bbd3950799fac4"},
		{"tube2", 88, EGameMode{0}, 0, {0x59, 0x00}, 179, "614bccb69052f2ac8e70c6f2588162e772139d55"},
		{"tube3", 89, EGameMode{0}, 1, {0x3d, 0x00}, 19, "5b2696b1984156564e419eccf029f6e3b4b2a90e"},
		{"tube3", 89, EGameMode{0}, 1, {0x3d, 0x00}, 59, "db7d4715ee5ea203b24b02c20a665291c0822bb0"},
		{"tube3", 89, EGameMode{0}, 1, {0x3d, 0x00}, 99, "092028866b7c3b7cc444e72e66eea593de7a7100"},
		{"tube3", 89, EGameMode{0}, 1, {0x3d, 0x00}, 139, "e58d36bed06e979b4e41df122a40b7d7592dc8f9"},
		{"tube3", 89, EGameMode{0}, 1, {0x3d, 0x00}, 179, "2ba1f380f1511543fc93ea8d09be22dc7f36fc92"},
		{"undrsieg", 90, EGameMode{1}, 2, {0x37, 0x59}, 59, "097b8a297fadf9fcd72ae35c7c3f0f74975c40fd"},
		{"undrsieg", 90, EGameMode{1}, 2, {0x37, 0x59}, 139, "0626db47e0765581594c18c16506ed9f94dada59"},
		{"undrsieg", 90, EGameMode{1}, 2, {0x37, 0x59}, 179, "ad06aff73e2b87f60e9a88be2db8f73973d10215"},
		{"whitechristmas", 91, EGameMode{0}, 3, {0x59, 0x00}, 19, "05b408ef0eb97a656a84a86db44bfbecb0b5e709"},
		{"whitechristmas", 91, EGameMode{0}, 3, {0x59, 0x00}, 99, "4810734207b33fc59dbf2690e0076b943856ac96"},
		{"whitechristmas", 91, EGameMode{0}, 3, {0x59, 0x00}, 179, "753cad3df49e38b3444f7b45042148ab69b54b0f"},
		{"xmas1", 92, EGameMode{0}, 0, {0x3d, 0x00}, 19, "b518bbe5bd762c14e6f9a0941f2d8e32b87c2e3e"},
		{"xmas1", 92, EGameMode{0}, 0, {0x3d, 0x00}, 59, "22819092c842ac18900e20beeec3200f175cd17e"},
		{"xmas1", 92, EGameMode{0}, 0, {0x3d, 0x00}, 99, "a6c53b8c0938d2adf985d22933daa87c01f4d686"},
		{"xmas1", 92, EGameMode{0}, 0, {0x3d, 0x00}, 179, "90f69c7d18528025caab4eeee7347b2980746e1e"},
	});

	/** In the original's 16 bits a tile's black is the darkest blue, as 0 says there that nothing is drawn. */
	void DarkenTiles(FFrame& Frame, const FImageSheet& Sheet)
	{
		constexpr FColour DarkestBlue{0, 0, 8};
		FColourSet OfTiles = Frame.Colours.front();
		std::ranges::replace_if(OfTiles, [](const FColour& Colour) { return Colour[0] < 8 && Colour[1] < 4 && Colour[2] < 8; }, DarkestBlue);
		Frame.Colours.push_back(OfTiles);
		for (FFrameItem& Item : Frame.Items)
		{
			const bool bIsTile = Item.Kind == EFrameItem::Image && Item.Key == 0 && Item.Ink.Colours == 0 && Item.X == 0 && Item.Y == 0 && Item.OffsetX % TileSize == 0 &&
				Item.OffsetY % TileSize == 0 && Sheet.Place(Item.Image).Width == TileSize && Sheet.Place(Item.Image).Height == TileSize;
			Item.Ink.Colours = bIsTile ? static_cast<uint8>(Frame.Colours.size() - 1) : Item.Ink.Colours;
		}
	}

	/** A level that is played with its keys, step by step. */
	class FShownPlay
	{
	public:
		FShownPlay(const Tests::FJazz2Game& Game, const FPlayArt& Art, const FShownStep& Shown)
			: Count(Shown.Characters[1] != 0 ? 2 : 1)
			, World(Tests::LoadLevel(Game, Shown.Level, Shown.Mode, Shown.Difficulty, static_cast<int32>(Count)))
			, State(std::make_unique<FPlayState>())
		{
			constexpr std::size_t MostSteps = 200;
			World.GemsToWin = 100;
			const std::array<FEntrant, 2> Entrants{{{Shown.Characters[0]}, {Shown.Characters[1]}}};
			BeginLevel(World, *State, std::span(Entrants).first(Count));
			for (std::size_t Player = 0; Player < Count; ++Player)
			{
				Keys[Player] = Tests::HeldKeys(Shown.Seed + 1000 * static_cast<uint32>(Player), MostSteps);
			}
			Picture = std::make_unique<FPlayPicture>(World, Art);
		}

		void PlayTo(int32 Step)
		{
			for (; Steps <= Step; ++Steps)
			{
				std::array<FPlayerInput, 2> Inputs{};
				for (std::size_t Player = 0; Player < Count; ++Player)
				{
					Inputs[Player] = Keys[Player][static_cast<std::size_t>(Steps)];
				}
				StepGame(World, *State, Output, std::span(Inputs).first(Count));
				Picture->Step(*State, Output);
			}
		}

		std::string Digest()
		{
			FFrameLayout Layout;
			FFrame Frame = Picture->Latest();
			DarkenTiles(Frame, Picture->Sheet());
			Layout.LayOut(Frame, nullptr, 1.0, Picture->Sheet(), {});
			FHighColourRaster Raster;
			DrawFrame(Layout, Frame, Picture->Sheet(), {}, Raster);
			// Which blacks are the darkest blue is left out, and only what comes of them counts.
			std::ranges::replace(Raster.Pixels, uint16{1}, uint16{0});
			Tests::FOracleDigest Made;
			Made.AddBytes({reinterpret_cast<const uint8*>(Raster.Pixels.data()), Raster.Pixels.size() * sizeof(uint16)});
			return Made.Hex();
		}

	private:
		std::size_t Count;
		FPlayWorld World;
		std::unique_ptr<FPlayState> State;
		std::unique_ptr<FPlayPicture> Picture;
		FPlayOutput Output;
		std::array<std::vector<FPlayerInput>, 2> Keys;
		int32 Steps = 0;
	};
}

TEST_CASE("Every level of Jazz Jackrabbit 2 looks as the original does, pixel by pixel", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const FPlayArt Art = Tests::ReadArt(Game);
	std::unique_ptr<FShownPlay> Play;
	std::string_view Level;
	for (const FShownStep& Shown : ShownSteps)
	{
		CAPTURE(Shown.Level, Shown.Step);
		if (Play == nullptr || Shown.Level != Level)
		{
			Play = std::make_unique<FShownPlay>(Game, Art, Shown);
			Level = Shown.Level;
		}
		Play->PlayTo(Shown.Step);
		CHECK(Play->Digest() == Shown.Digest);
	}
}
