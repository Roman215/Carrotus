#include "Foundation/FixedSine.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/Jazz2Shell.h"
#include "Support/OracleDigest.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <string_view>
#include <vector>

using namespace Carrotus;

namespace
{
	/** The menus after so many steps. */
	struct FShownMenu
	{
		int32 Step;
		std::string_view Digest;
	};

	struct FMenuCase
	{
		std::string_view Name;
		/** As FShellRun::Play has them. */
		std::string_view Keys;
		std::vector<FShownMenu> Pictures;
	};

	/**
	 * The original's values, made by the oracle: pictures of its pages as they open, move and are left, 16 bits a pixel. Where the port rounds a
	 * colour otherwise under a lamp, or has a page of its own, a picture is left out.
	 */
	const std::vector<FMenuCase> CasesOfJazz2{
		{"title", "10:+Enter 11:-Enter", {
			{0, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{1, "a861287051da651ff345aaaf87ca7cf821209b54"},
			{4, "9961e8a3ac03d4fc60519dbdb7d7573d5e981401"},
			{8, "7949e196ea841d238759a180d5e1f948e1bad493"},
			{16, "29c3b176d87c5c25287801b8e1a6216bb07e4d86"},
			{31, "ec961b77ac7b01b431cc30faee3c4dcf541a3872"},
			{32, "39fddc5cd87ffe607527f175915b72c6c644652e"},
			{36, "832b54da7e788c4d6c6d9201d573fd5bd8b086a9"},
			{40, "ae764a1a7daab49e306b8dbe35379bdee8ab6d59"},
			{48, "939435724082b5a766b848a653d68c0b5b9ea315"},
			{56, "d0dba66bb25b75597fcdb659372eec4836b7c18f"},
			{64, "aa581b09b40a3f8bfeda6167acdc80c8d16fd944"},
			{72, "36a424c3c4ac635ba844451a49339e82e61c6a15"},
			{80, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{88, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{95, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{96, "23ebf7a66c63bf7289fd35cde21973d6b8b48065"},
		}},
		{"main", "10:+Enter 11:-Enter 140:+Down 141:-Down 160:+Down 161:-Down 180:+Down 181:-Down 200:+Down 201:-Down 220:+Down 221:-Down 240:+Up 241:-Up 260:+Up 261:-Up 280:+Escape 281:-Escape 300:+Enter 301:-Enter", {
			{96, "23ebf7a66c63bf7289fd35cde21973d6b8b48065"},
			{98, "175dc6feec2bc978ec5e6597748cd13f20750d4e"},
			{100, "e13b5c923ac2258208a32e869feb85eabd03710e"},
			{104, "2b538d83117c9ed593e230d2976ec5afb29d2ea1"},
			{108, "abd4b78cf7f5fbcf78c39f25ae97ed2b57080890"},
			{112, "806126b852da4ebc6c7afca91a68e154c59a32fa"},
			{120, "f27d2f1447b94a613689457ccfd7e5185920b48b"},
			{130, "3e8f46deb5efbae034c6ee4b89cc3acba8d7798e"},
			{140, "23985103435a1a52abc16ef215dc373e87993a2d"},
			{150, "6f204c3fadc3dfc3ecc8629075e130360e3227f8"},
			{160, "f65fd15e48d4106d62bcc4e2d0a3346e159aa74f"},
			{180, "7b94b8e1f3afc1eb1eea9dac0c3c1ecff4715184"},
			{200, "856085e540391c84d79f40a6432eb2357321528b"},
			{220, "d8878c605b99e80674512230df74d1c9f4828174"},
			{240, "02aeb427aa4410d7aacd0f97d2513cd188ead64c"},
			{260, "4792da774f1a96d3e20ba1f84caaa15afd0cefea"},
			{280, "e5e7954ccc5636cd4fb8eff1f4db91bc7a99e6d5"},
			{299, "3d780476703b8cab409321126c6dd6981ae502bb"},
		}},
		{"new_game", "10:+Enter 11:-Enter 130:+Enter 131:-Enter 180:+Down 181:-Down 200:+Up 201:-Up 220:+Enter 221:-Enter 280:+Right 281:-Right 300:+Enter 301:-Enter 360:+Down 361:-Down 440:+Enter 441:-Enter", {
			{220, "2dd1b2f20720c60a2221beee2c2cb0739fbed4bc"},
			{224, "e6f873b42d51749ddae055c3e9283b0a9f35d2d1"},
			{228, "b0b70deb8a759860c245c46e884ee03c452afb2a"},
			{236, "9eea5b0f36505048d36167620c11393dbe8c2b14"},
			{250, "a733d0cd6adc15ebb6a24cfbf579d56748313b52"},
			{270, "8fbd0934794ffbd5269e7370258f963559f63281"},
			{300, "c42e3bb1fdf24178fed9448adac039879006870b"},
			{304, "3aaf5412f1c9944eeb9aa88088885af131262088"},
			{308, "2078903a53e100bbdbca2f87223672cba4abfea5"},
			{316, "b921476e04ab5b5eb131e8157e88ea333f8562cd"},
			{330, "3563847727923e72a2083d7923243ca4fca79e32"},
			{350, "922d6539450ae2dbbdb9041ad927deae95d7e7e3"},
		}},
		{"episodes", "10:+Enter 11:-Enter 130:+Enter 131:-Enter 160:+Enter 161:-Enter 200:+Down 201:-Down 280:+Down 281:-Down 400:+Down 401:-Down 480:+Down 481:-Down 560:+Down 561:-Down 640:+Up 641:-Up", {
			{200, "612985a8541c2ab6b9d2b322a56e9e7b2cb58932"},
			{202, "e6d05a317727f316010f331297d6bee404587cfa"},
			{206, "7bc693be31f92d7d44d8f2dbe6ea3dd754aadcb3"},
			{210, "993041153dd0a552aad5b0661e5bfccd0a13e2c8"},
			{216, "da35a3200ae9f05ce8cd5cd9709516821931e8a4"},
			{232, "1b36061f6ec959804abfc5a123f3f3e8faed0962"},
			{248, "27cbc4e50e1f1157b778a8af82131f71df342703"},
			{270, "f6b8388259112b8ca0af17b897a89262b7d34184"},
			{281, "d54649337d673afff71d91e5a5f6179a9dcebf18"},
			{296, "1f90b0ba51125dd36baacd76f48204f6112520b4"},
			{320, "e1a9fb9be63d49a7cd4dcd3756fb6f9968e49ed0"},
			{350, "bdbfe1e56c884fc0b6448188d4f7ddda1689c2fc"},
			{390, "bc725818017223f46ddf49eafd7925642d7b3cf4"},
			{420, "9e02161b7195a6386ac871dc481dab12cd900389"},
			{470, "45f9db22c07be8e891685f9b860ea522ee820b41"},
			{500, "8a62f4dc77385e646b3dec0202f77146e28d3146"},
			{550, "c56b03fbc485be0df136489ec03f20391d1dda6d"},
			{580, "ac7e305e7c55ebe2d3fddc0859081965ca8d0e1e"},
			{630, "7cc0105af8968c17e8aa31039e5a2db858642835"},
			{660, "47be35fd03e41599242a797f5b9360147990ec08"},
			{710, "97c20d54144ded69c3dbe0f05ee7979f4b4a2f44"},
		}},
		{"character", "10:+Enter 11:-Enter 130:+Enter 131:-Enter 160:+Enter 161:-Enter 200:+Enter 201:-Enter 250:+Right 251:-Right 310:+Right 311:-Right 370:+Right 371:-Right 430:+Left 431:-Left 490:+Enter 491:-Enter", {
			{200, "0716d29fe78fa985b8b470aac14a388a905e983a"},
			{204, "587c8921ddb89c815cd00d81b4353a9746ac7c9f"},
			{210, "af3f9e5d057f1fee187d48399f8191fa117cb339"},
			{240, "fee09eafe0e2627c5fc0930ba74ad0750ba7b346"},
			{250, "170d580e79aaf2136e0d69b5649c3d50663fb990"},
			{255, "90d808023a472e8bea79fc46b587d4b6f96d4dc2"},
			{260, "1a9ffee74c4758495f71061e3054df8e44d5e8e7"},
			{270, "8809784fa3dc08908eacc7eaffcf3ede80d51c18"},
			{280, "9f90c8c84383336616b87df292c6980474cdd18d"},
			{295, "c427935d77b04ccc585d614ab3af32a1323d791c"},
			{330, "80bb827d27308a6792d47cfca80f47673a319420"},
			{360, "689859c634a857e5a1ee208eef3bd72b0142e8f7"},
			{390, "e55e87a0f70719a71cf5d7b0ddbc76e3e5116029"},
			{420, "6a96ad7b53fb902be7398dfefbe47219ea409c47"},
			{450, "17123073af5a97e48ac8dc94eff96df8cfdff2eb"},
			{480, "d3a70bddb7d95390f356b1718e1b9cc98fdb5ff8"},
		}},
		{"difficulty", "10:+Enter 11:-Enter 130:+Enter 131:-Enter 160:+Enter 161:-Enter 200:+Enter 201:-Enter 230:+Enter 231:-Enter 280:+Up 281:-Up 320:+Down 321:-Down 360:+Down 361:-Down 400:+Down 401:-Down 440:+Escape 441:-Escape 480:+Escape 481:-Escape 520:+Escape 521:-Escape 560:+Escape 561:-Escape", {
			{230, "228666e29c0c1b25f69dda773446c90ef2cb363b"},
			{234, "0746e7959aa95495718ba5ce91426605e5b1cee6"},
			{240, "318fcd9df8800010b937166ac6bdbb3d913c2ab0"},
			{270, "1d8438e3fdd6c6a28b4a6c1662288ec6ed68d210"},
			{280, "255e9cc419e5056e825a36b1dc29375be98e9ad6"},
			{282, "0f9ce85658e79156d7e71cd3b18d2ba93e0c1867"},
			{285, "6aea6f52f5323d5ad107b885bf60844cf177f2cc"},
			{289, "74e36170eb66cf5026fd22e921ce883661c32575"},
			{294, "57afa5c5ff22ab30da389b9b3b00d7120c2b53ab"},
			{298, "b7a84341b9da1c7e6193979b577bd70efed67e04"},
			{305, "e2117d4dce64efebe27b181c2f311bfa5475e489"},
			{330, "4805f3b7363ef17726df1735c3be8f0aaeb08ee0"},
			{350, "86dfdff6badc073d2df439caacbec28d2f3dcab5"},
			{370, "f51ce6862575560e612c63d11b8698efa076743c"},
			{390, "10c2dbf89598a25f1af322864df5330768e1c7a6"},
			{410, "77ab10ba78ff6f7ea438e13bb9f0888fc3dc4d48"},
			{430, "749b2ed5d42dc779b825eb50c728810cba29ebeb"},
			{442, "fa0f2ed248aabeb071e7ae876ecf560f905994d0"},
			{470, "50c0c7ab48d4d4080cc9d4d32a0e8b6dabdb2b08"},
			{482, "a1dc3ee52776165b6e587f0519675c606be5d25f"},
			{510, "108c37918318aa6ec55d64bd8415b3c373829e70"},
			{561, "368584e36cc2213319f4431b409532bffcd3b67e"},
			{590, "5cf89880eaff14a9c6e7ee230b2b78fc893dbd7d"},
		}},
		{"high_scores", "10:+Enter 11:-Enter 130:+Down 131:-Down 140:+Down 141:-Down 160:+Enter 161:-Enter 400:+Down 430:-Down 460:+PageUp 461:-PageUp 520:+End 521:-End 580:+Escape 581:-Escape", {
			{161, "79b3d5fa823dc35c915773f5a2ab83fff7b3f85c"},
			{180, "22e3b0131b307bd78d3701c4ce99a9b1d6d97f88"},
			{220, "fb569818cc449b7b35fb1237ec1457d9fd3a6699"},
			{280, "61afa985ef62cd4880d0f85b2b24598cc8dc3133"},
			{360, "117b241b3b879ef010fba41c7a97e19a33d03788"},
			{415, "eaca9d837f065a8d9dfc077dd987e8a5ec59c67b"},
			{440, "998e9ec2b21a0a30ba780b6128c9d47960b0d8be"},
			{480, "b7e57fe60e6a144b318d1b183d3f564b287e123f"},
			{500, "97f8b0a3de3fed13f869b438e3f6f32348b2eb05"},
		}},
		{"options", "10:+Enter 11:-Enter 130:+Up 131:-Up 140:+Up 141:-Up 160:+Enter 161:-Enter 200:+Down 201:-Down 220:+Down 221:-Down 240:+Down 241:-Down 260:+Down 261:-Down 280:+Down 281:-Down 300:+Escape 301:-Escape 330:+Escape 331:-Escape", {
			{161, "143a9e1099626a63618ca98864bc5d8172a44c71"},
			{320, "944b3ee72087512197358b363e8f00a43ad85edf"},
		}},
		{"language", "10:+Enter 11:-Enter 130:+Up 131:-Up 140:+Up 141:-Up 160:+Enter 161:-Enter 180:+Down 181:-Down 190:+Down 191:-Down 200:+Down 201:-Down 220:+Enter 221:-Enter 260:+Enter 261:-Enter 280:+Down 281:-Down 300:+Down 301:-Down 320:+Enter 321:-Enter 350:+Enter 351:-Enter", {
			{221, "6e7f9af86ad7f733f9bfa902d24e074c87910148"},
			{228, "b4654094d7669588a8c7211d81c507c6d18fe23b"},
			{250, "2a2ac55b8cead586ee10619215cc8b46a9fcabbd"},
			{270, "45542396e45a1b27a222eec7310cb443804e8c60"},
			{290, "0c5d5bc345127bf208c8b9e82f559df884a33baa"},
			{310, "289b576fe158885cad7ab452b4114bc71dc13a7e"},
			{340, "01af8644d33d53b5ea35dfec4b7fcd43921a08e2"},
		}},
		{"left_alone", "2510:+SpaceBar 2511:-SpaceBar", {
			{0, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{31, "ec961b77ac7b01b431cc30faee3c4dcf541a3872"},
			{700, "ec961b77ac7b01b431cc30faee3c4dcf541a3872"},
			{730, "ec961b77ac7b01b431cc30faee3c4dcf541a3872"},
			{731, "ec961b77ac7b01b431cc30faee3c4dcf541a3872"},
			{760, "e4c69d56cc74c017c3bdf168c1bc071092d28c7b"},
			{795, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{800, "e13b5c923ac2258208a32e869feb85eabd03710e"},
			{2180, "f10911eab31c164f621a13eea5567fdb084d79cc"},
			{2195, "78d0179629aaba066ab1f42473f7d5378277c052"},
			{2196, "8eb49648a2b78ee7dc17cccb27368849f02d658d"},
			{2197, "4fb2bda3a2f4a73ca0096dc380e5e3fdeee9cb2f"},
			{2198, "22d6b517bc7f289ed0af1afec7e473f6d8c97a27"},
			{2511, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
		}},
	};
	const std::vector<FMenuCase> CasesOfChristmas{
		{"title", "10:+Enter 11:-Enter", {
			{0, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{1, "0c3d6c0df4426eef9ddd99e6dd412f26ae6b0b2f"},
			{4, "11ac8b320f9007479f7f0f8b63fb2b8a454f851a"},
			{8, "6d5eaf39e525be9d3c2418cd2e4fedaf236b058c"},
			{16, "80e70e3a50732c133f2fb22070a70905fd300e60"},
			{31, "2c6ea1ce865f19fd9fb1b842afb40b649b5f53f7"},
			{32, "1b27e16b486eec71feb948e33cda224af34982a5"},
			{36, "73b8d7ac036743c3fc9fecafb4731ae5f428affc"},
			{40, "dbe1db358f139515ce7de760c3ddcb95867f4c30"},
			{48, "09a7898545fc6055129080707bd24bf1e0343059"},
			{56, "94f14d6c8307df19f876cdc633eeb2dfa578535e"},
			{64, "953bc9d63bbfd9786897421e2158d1c7cbf05b3b"},
			{72, "1394bb9d20d54325ab3ff827a946cead1e880f79"},
			{80, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{88, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{95, "7c0a301f6dbdeef5bb7ec89400676ba8f819dcab"},
			{96, "117c86d680ac0dd129369517ecd3e2240a194307"},
		}},
		{"main", "10:+Enter 11:-Enter 140:+Down 141:-Down 160:+Down 161:-Down 180:+Down 181:-Down 200:+Down 201:-Down 220:+Down 221:-Down 240:+Up 241:-Up 260:+Up 261:-Up", {
			{96, "117c86d680ac0dd129369517ecd3e2240a194307"},
			{97, "09cd43f3aa083f8d1c8bcccea103a4e52e20d4c4"},
			{98, "706beead0d4c4f9f299f8ccc1424fb28433ffefe"},
			{100, "e82a47128e54de2163886330b6d7348eef5d9a4c"},
			{104, "97eb3585ceb6d47f0afa540bffcb5d22cd1e431d"},
			{108, "724e49c65abb7527fb6acfdfd6000ab95bf60151"},
			{112, "607088ecfb76c40d0b6a58fa5bdf2883a5b8aad2"},
			{120, "14f1598b4cd8a5f2b8139c95b869487815cf95fd"},
			{130, "191023e48acd544f8a2f9ab618878fda6f88ff1f"},
			{160, "f3b5f3b3a045d8c09f2a3d4dabe7421d22bbe411"},
			{200, "4cc205fed523b7f44a7750f2ef36ee3db9428be0"},
			{280, "d59bae91bf7ba6ccbfb50b9569293ef70ff57e7d"},
			{300, "403a9294a5fddb08d3256b89da1d3c579a766824"},
			{400, "f664d2e07c0b0bef9e74701987d2dc9265a7c5c0"},
			{500, "b21d1a8e778dd711f99052a98d48948e2a5d2fa7"},
			{600, "bf4fa60ca93d33cb93ded1c3fa9dfc163f85b02d"},
			{700, "058c3c8596a3f66633b6a44db90f9999451fd975"},
			{800, "e1dd061285df2261e6f74fa08ead302dff5b9ab1"},
			{900, "d0753ba1f46f22c07291a6da36e6d242a5c9d1cd"},
			{1000, "812636f191d9723d6ecd9c1c4afecc76827a82eb"},
			{1100, "fb2b7a9f77f797b4bc35b1f40af848ce41cc23ac"},
			{1200, "4f9fb63c99649be9aae2b85edd52bbc505699085"},
			{1300, "31fb8de3973d5e00ecf80f4fdcc916c62635b2c3"},
			{1400, "b4923370dde468a573ea617ccc03d96aa1f50d00"},
			{1500, "44ca1a834cad2ff738513b7212e6dcbedf59c4e9"},
			{1600, "64f9c183b655fe9e1f07d6082ca2d8b6dcd1c1bd"},
		}},
		{"new_game", "10:+Enter 11:-Enter 130:+Enter 131:-Enter 180:+Down 181:-Down 200:+Up 201:-Up 220:+Enter 221:-Enter 280:+Right 281:-Right 300:+Enter 301:-Enter 360:+Down 361:-Down 440:+Enter 441:-Enter", {
			{220, "292637caabbbe6173eff726b578ede99e007925a"},
			{224, "ccf57683b18c51235d51d7bef30573ecf4911030"},
			{228, "2773b1d1a0aa2c1870f41b48df546de2613cbe63"},
			{236, "54ee88bc2eb4dfeda74073857f4f5bdc011d4c46"},
			{250, "fb57004dfc4b8abb3addacf12ee9b5e3d3c2a9da"},
			{270, "33c2502d3156838b4a6b8fbe9e839f11dc67c967"},
			{300, "8de4b8b4c4edb66ae73cf4c5b7af6a538b03f27e"},
			{304, "445dea96bcad2db31d42edf71e16b9129ad48cec"},
			{308, "7512893bac93fbacd6ff82d6b34bfa934a0730e8"},
			{316, "eb8184ab719b556e007e8719a2d0c21d99d6a155"},
			{330, "f1ee13bdcc3c989df73479f2ecdc9612d5c80cce"},
			{350, "6a26a9324d2e8b69a6592678aa00a97127a75ebe"},
		}},
		{"episodes", "10:+Enter 11:-Enter 130:+Enter 131:-Enter 160:+Enter 161:-Enter 280:+Down 281:-Down 400:+Up 401:-Up 480:+Up 481:-Up 560:+Enter 561:-Enter 600:+Down 601:-Down 640:+Enter 641:-Enter", {
			{161, "fa8f8331714acad13fb78903fcee6770e4d5324f"},
			{168, "55ee799225726b54e9f4f9942d681a03b07bcfc5"},
			{190, "74ec2f8e331f336adb70443706767f2cc33ed3df"},
			{220, "83cb937d077486fea5443c9086fd519b807965cf"},
			{280, "3f142b3146b5f982b952029b0d40a31cb66e03a7"},
			{281, "6cad47ecdc6e235fbe208ff363e32f592477a57b"},
			{282, "33a350dffed7c593686a09d2d2a827f2ed3efc17"},
			{286, "75af623b50bf7c082853a945fffab3074463da84"},
			{290, "18c6425b0823da82ab8495644678da3f17f34e0c"},
			{296, "4d40de47b56c608c538470651d2a3fc92f78d518"},
			{312, "9ce53595ba16ba34a79257ab383abcb84bc99357"},
			{328, "1132045793579e3298fee3860458bafc266d0b36"},
			{343, "f9cb15a7207e7b42cd7c43d26c4232faddbf45cc"},
			{344, "165ee914e7a88ad7f4797747763d15ebc2852659"},
			{350, "76f18e016bef01f1149e793989524ea0257bb048"},
			{420, "023a1a2689bd677ef7aae1c77e2d1c584bc149c6"},
			{470, "2d9dd61e71230c76defa4c7f8a1463345d2ed5f0"},
			{500, "ea78e9199075d144566efcda81d8dd3ebe669b31"},
			{550, "77dd510b84515945ebac307e8d835f4398b4a28e"},
			{644, "15602dd4279dac1f19f406d0e096d1c9a54e5421"},
			{670, "a36b30c998d7218f1dc193cd7892f597267ee562"},
		}},
		{"high_scores", "10:+Enter 11:-Enter 130:+Down 131:-Down 140:+Down 141:-Down 160:+Enter 161:-Enter 400:+Down 430:-Down 460:+PageUp 461:-PageUp 520:+End 521:-End 580:+Escape 581:-Escape", {
			{161, "b12d26d351fe6bbc72cbeaea0e621b93b9952eb7"},
			{180, "fea0d79157807af061d013c0b5e1ae43bf6979b6"},
			{220, "2cd06d1f3aac6f7de98374bbe59d2e8eb3d93022"},
			{280, "27cef5ed40f2f719b3daa45f154c37529bcc3fe1"},
			{360, "d69d694c75b256f8bbf6d86c613f2a0574a65b98"},
			{415, "158902499d3a47c5c7af67d8b5deda586dce3bf4"},
			{440, "bfa19df118360ca6c4a0c2ccf4f58dceecd67949"},
			{480, "f6489d7f7b73d5aafc4ef3e1eff23fc9f2aadd6a"},
			{500, "2ba8055be599816eda5e54311ef266f35aad78bb"},
		}},
		{"options", "10:+Enter 11:-Enter 130:+Up 131:-Up 140:+Up 141:-Up 160:+Enter 161:-Enter 200:+Down 201:-Down 220:+Down 221:-Down 240:+Down 241:-Down 260:+Down 261:-Down 280:+Down 281:-Down 300:+Escape 301:-Escape 330:+Escape 331:-Escape", {
			{161, "c66fda93a7f6f4a9d4596b1b56491cacf3469332"},
			{320, "48ecbc57454091e2046def795cbadedfe35830e9"},
		}},
	};

	/** The original turns the background in whole steps, one every other picture. The port puts the half ones between, which are taken out of its picture here. */
	void TurnInWholeSteps(FFrameBackdrop& Backdrop)
	{
		constexpr int32 PerPicture = 16;
		constexpr int32 Circle = 1024 * 32;
		const auto Turned = [](int32 Part, int32 Time) { return Part * 0x4000 / (Sine(Time / 16) / 32 + 0x3000); };
		for (int32 Time = PerPicture; Time <= Circle; Time += 2 * PerPicture)
		{
			const auto Between = [Time](int32 Quarter) { return (Sine(Time / 32 + Quarter) + Sine(Time / 32 + 1 + Quarter)) / 2; };
			if (Turned(Between(0), Time) == Backdrop.StepU && Turned(Between(0x100), Time) == Backdrop.StepV)
			{
				Backdrop.StepU = Turned(Sine(Time / 32), Time);
				Backdrop.StepV = Turned(Cosine(Time / 32), Time);
				return;
			}
		}
	}

	std::string DigestOf(const Tests::FShellRun& Run)
	{
		FFrame Frame = Run.Game->Latest();
		for (FFrameView& View : Frame.Views)
		{
			TurnInWholeSteps(View.Backdrop);
		}
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1, Run.Game->Sheet(), {1, 1});
		FHighColourRaster Raster;
		DrawFrame(Layout, Frame, Run.Game->Sheet(), {1, 1}, Raster);
		Tests::FOracleDigest Digest;
		Digest.AddBytes({reinterpret_cast<const uint8*>(Raster.Pixels.data()), Raster.Pixels.size() * sizeof(uint16)});
		return Digest.Hex();
	}

	void CheckMenus(EEdition Edition, const std::vector<FMenuCase>& Cases)
	{
		for (const FMenuCase& Case : Cases)
		{
			CAPTURE(Case.Name);
			// Whoever plays the original has no controller, and the dice its program begins with are cast before the clock tells the time.
			Tests::FMadeUpHost Host;
			Host.Dice = 0;
			Host.Controllers = 0;
			Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{}, {640, 480}, Edition);
			Host.Dice = 1;
			std::size_t Next = 0;
			Run.Play(Case.Keys, Case.Pictures.back().Step + 1, 1, [&](int32 StepsDone)
			{
				if (Next < Case.Pictures.size() && Case.Pictures[Next].Step == StepsDone - 1)
				{
					CAPTURE(Case.Pictures[Next].Step);
					CHECK(DigestOf(Run) == Case.Pictures[Next].Digest);
					++Next;
				}
			});
			CHECK(Next == Case.Pictures.size());
		}
	}
}

TEST_CASE("The second game's menus look as the original's do, pixel by pixel", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	CheckMenus(EEdition::Jazz2, CasesOfJazz2);
}

TEST_CASE("The Christmas edition's menus look as the original's do, pixel by pixel", "[Jazz2][Oracle]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	CheckMenus(EEdition::ChristmasChronicles, CasesOfChristmas);
}
