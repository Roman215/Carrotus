#pragma once

#include "Foundation/Types.h"

namespace Carrotus::Jazz2
{
	/**
	 * What an object is made as: from FirstObject on up the events of a level, below it what play makes itself. An object
	 * keeps the number when its behaviour changes.
	 */
	namespace Thing
	{
		// Shots
		inline constexpr uint8 Blaster = 0x01;
		inline constexpr uint8 Bouncer = 0x02;
		inline constexpr uint8 Ice = 0x03;
		inline constexpr uint8 Seeker = 0x04;
		inline constexpr uint8 Rocket = 0x05;
		inline constexpr uint8 Flame = 0x06;
		inline constexpr uint8 Pepper = 0x07;
		inline constexpr uint8 Electro = 0x08;
		inline constexpr uint8 PoweredBlaster = 0x09;
		inline constexpr uint8 PoweredBouncer = 0x0a;
		inline constexpr uint8 PoweredIce = 0x0b;
		inline constexpr uint8 PoweredSeeker = 0x0c;
		inline constexpr uint8 PoweredRocket = 0x0d;
		inline constexpr uint8 PoweredFlame = 0x0e;
		inline constexpr uint8 PoweredPepper = 0x0f;
		inline constexpr uint8 PoweredElectro = 0x10;
		inline constexpr uint8 FireBall = 0x11;
		inline constexpr uint8 WaterBall = 0x12;
		inline constexpr uint8 PlasmaBall = 0x13;

		// What play makes itself
		inline constexpr uint8 Bare = 0x14;
		inline constexpr uint8 SwayingPiece = 0x15;
		inline constexpr uint8 Splinter = 0x16;
		inline constexpr uint8 Effect = 0x17;
		inline constexpr uint8 LandingPiece = 0x18;
		inline constexpr uint8 ThrownPickup = 0x19;
		inline constexpr uint8 LaserBeam = 0x1a;
		inline constexpr uint8 UterusBall = 0x1b;
		inline constexpr uint8 BirdCompanion = 0x1c;
		inline constexpr uint8 Breath = 0x1d;

		// Ammunition
		inline constexpr uint8 IceAmmo = 0x21;
		inline constexpr uint8 BouncerAmmo = 0x22;
		inline constexpr uint8 SeekerAmmo = 0x23;
		inline constexpr uint8 RocketAmmo = 0x24;
		inline constexpr uint8 FlameAmmo = 0x25;
		inline constexpr uint8 TntAmmo = 0x26;
		inline constexpr uint8 PepperAmmo = 0x27;
		inline constexpr uint8 ElectroAmmo = 0x28;

		inline constexpr uint8 TurtleShell = 0x29;
		inline constexpr uint8 SwingingVine = 0x2a;
		inline constexpr uint8 Bomb = 0x2b;
		inline constexpr uint8 SilverCoin = 0x2c;
		inline constexpr uint8 GoldCoin = 0x2d;

		// Crates and barrels
		inline constexpr uint8 AmmoCrate = 0x2e;
		inline constexpr uint8 CarrotCrate = 0x2f;
		inline constexpr uint8 LifeCrate = 0x30;
		inline constexpr uint8 GemBarrel = 0x31;
		inline constexpr uint8 CarrotBarrel = 0x32;
		inline constexpr uint8 LifeBarrel = 0x33;
		inline constexpr uint8 BombCrate = 0x34;
		inline constexpr uint8 IceBox = 0x35;
		inline constexpr uint8 BouncerBox = 0x36;
		inline constexpr uint8 SeekerBox = 0x37;
		inline constexpr uint8 RocketBox = 0x38;
		inline constexpr uint8 FlameBox = 0x39;
		inline constexpr uint8 Tnt = 0x3a;

		inline constexpr uint8 Airboard = 0x3b;
		inline constexpr uint8 FrozenSpring = 0x3c;
		inline constexpr uint8 FastFire = 0x3d;
		inline constexpr uint8 SpringCrate = 0x3e;
		inline constexpr uint8 RedGem = 0x3f;
		inline constexpr uint8 GreenGem = 0x40;
		inline constexpr uint8 BlueGem = 0x41;
		inline constexpr uint8 PurpleGem = 0x42;
		inline constexpr uint8 SuperRedGem = 0x43;
		inline constexpr uint8 CagedBird = 0x44;
		inline constexpr uint8 AmmoBarrel = 0x45;
		inline constexpr uint8 GemCrate = 0x46;

		// Monitors, signs and springs
		inline constexpr uint8 Morph = 0x47;
		inline constexpr uint8 Carrot = 0x48;
		inline constexpr uint8 FullEnergy = 0x49;
		inline constexpr uint8 FireShield = 0x4a;
		inline constexpr uint8 WaterShield = 0x4b;
		inline constexpr uint8 LightningShield = 0x4c;
		inline constexpr uint8 MostWeapon = 0x4d;
		inline constexpr uint8 AutoFire = 0x4e;
		inline constexpr uint8 FastFeet = 0x4f;
		inline constexpr uint8 ExtraLife = 0x50;
		inline constexpr uint8 EndSign = 0x51;
		inline constexpr uint8 SaveSign = 0x53;
		inline constexpr uint8 BonusSign = 0x54;
		inline constexpr uint8 RedSpring = 0x55;
		inline constexpr uint8 GreenSpring = 0x56;
		inline constexpr uint8 BlueSpring = 0x57;
		inline constexpr uint8 Invincibility = 0x58;
		inline constexpr uint8 ExtraTime = 0x59;
		inline constexpr uint8 FreezeEnemies = 0x5a;
		inline constexpr uint8 RedSideSpring = 0x5b;
		inline constexpr uint8 GreenSideSpring = 0x5c;
		inline constexpr uint8 BlueSideSpring = 0x5d;
		inline constexpr uint8 BirdMorph = 0x5e;
		inline constexpr uint8 TriggerCrate = 0x5f;
		inline constexpr uint8 FlyCarrot = 0x60;
		inline constexpr uint8 RedSquareGem = 0x61;
		inline constexpr uint8 GreenSquareGem = 0x62;
		inline constexpr uint8 BlueSquareGem = 0x63;

		// Enemies
		inline constexpr uint8 TufTurtle = 0x64;
		inline constexpr uint8 TufBoss = 0x65;
		inline constexpr uint8 LabRat = 0x66;
		inline constexpr uint8 Dragon = 0x67;
		inline constexpr uint8 Lizard = 0x68;
		inline constexpr uint8 Bee = 0x69;
		inline constexpr uint8 Rapier = 0x6a;
		inline constexpr uint8 Sparks = 0x6b;
		inline constexpr uint8 Bat = 0x6c;
		inline constexpr uint8 Sucker = 0x6d;
		inline constexpr uint8 Caterpillar = 0x6e;
		inline constexpr uint8 Cheshire1 = 0x6f;
		inline constexpr uint8 Cheshire2 = 0x70;
		inline constexpr uint8 Hatter = 0x71;
		inline constexpr uint8 BilsyBoss = 0x72;
		inline constexpr uint8 Skeleton = 0x73;
		inline constexpr uint8 DoggyDogg = 0x74;
		inline constexpr uint8 Turtle = 0x75;
		inline constexpr uint8 Helmut = 0x76;
		inline constexpr uint8 Demon = 0x78;
		inline constexpr uint8 DragonFly = 0x7b;
		inline constexpr uint8 Monkey = 0x7c;
		inline constexpr uint8 FatChick = 0x7d;
		inline constexpr uint8 Fencer = 0x7e;
		inline constexpr uint8 Fish = 0x7f;

		inline constexpr uint8 Moth = 0x80;
		inline constexpr uint8 Steam = 0x81;
		inline constexpr uint8 RotatingRock = 0x82;

		// What makes weapons stronger
		inline constexpr uint8 BlasterPower = 0x83;
		inline constexpr uint8 BouncerPower = 0x84;
		inline constexpr uint8 IcePower = 0x85;
		inline constexpr uint8 SeekerPower = 0x86;
		inline constexpr uint8 RocketPower = 0x87;
		inline constexpr uint8 FlamePower = 0x88;

		inline constexpr uint8 LeftPaddle = 0x89;
		inline constexpr uint8 RightPaddle = 0x8a;
		inline constexpr uint8 Bump = 0x8b;
		inline constexpr uint8 CarrotBump = 0x8c;

		// Food
		inline constexpr uint8 Apple = 0x8d;
		inline constexpr uint8 Banana = 0x8e;
		inline constexpr uint8 Cherry = 0x8f;
		inline constexpr uint8 Orange = 0x90;
		inline constexpr uint8 Pear = 0x91;
		inline constexpr uint8 Pretzel = 0x92;
		inline constexpr uint8 Strawberry = 0x93;

		inline constexpr uint8 SteadyLight = 0x94;
		inline constexpr uint8 PulsingLight = 0x95;
		inline constexpr uint8 FlickeringLight = 0x96;
		inline constexpr uint8 QueenBoss = 0x97;
		inline constexpr uint8 FloatingSucker = 0x98;
		inline constexpr uint8 Bridge = 0x99;

		// More food
		inline constexpr uint8 Lemon = 0x9a;
		inline constexpr uint8 Lime = 0x9b;
		inline constexpr uint8 Thing = 0x9c;
		inline constexpr uint8 Watermelon = 0x9d;
		inline constexpr uint8 Peach = 0x9e;
		inline constexpr uint8 Grapes = 0x9f;
		inline constexpr uint8 Lettuce = 0xa0;
		inline constexpr uint8 Eggplant = 0xa1;
		inline constexpr uint8 Cucumber = 0xa2;
		inline constexpr uint8 SoftDrink = 0xa3;
		inline constexpr uint8 SodaPop = 0xa4;
		inline constexpr uint8 Milk = 0xa5;
		inline constexpr uint8 Pie = 0xa6;
		inline constexpr uint8 Cake = 0xa7;
		inline constexpr uint8 Donut = 0xa8;
		inline constexpr uint8 Cupcake = 0xa9;
		inline constexpr uint8 Chips = 0xaa;
		inline constexpr uint8 Candy = 0xab;
		inline constexpr uint8 ChocolateBar = 0xac;
		inline constexpr uint8 IceCream = 0xad;
		inline constexpr uint8 Burger = 0xae;
		inline constexpr uint8 Pizza = 0xaf;
		inline constexpr uint8 Fries = 0xb0;
		inline constexpr uint8 ChickenLeg = 0xb1;
		inline constexpr uint8 Sandwich = 0xb2;
		inline constexpr uint8 Taco = 0xb3;
		inline constexpr uint8 Weenie = 0xb4;
		inline constexpr uint8 Ham = 0xb5;
		inline constexpr uint8 Cheese = 0xb6;

		inline constexpr uint8 FloatLizard = 0xb7;
		inline constexpr uint8 StandingMonkey = 0xb8;
		inline constexpr uint8 ShotScenery = 0xb9;
		inline constexpr uint8 BombScenery = 0xba;
		inline constexpr uint8 CollapsingScenery = 0xbb;
		inline constexpr uint8 StompScenery = 0xbc;
		inline constexpr uint8 GemStomp = 0xbd;
		inline constexpr uint8 Raven = 0xbe;
		inline constexpr uint8 TubeTurtle = 0xbf;
		inline constexpr uint8 GemRing = 0xc0;
		inline constexpr uint8 SmallTree = 0xc1;
		inline constexpr uint8 AmbientSound = 0xc2;
		inline constexpr uint8 Uterus = 0xc3;
		inline constexpr uint8 Crab = 0xc4;
		inline constexpr uint8 Witch = 0xc5;
		inline constexpr uint8 RocketTurtle = 0xc6;
		inline constexpr uint8 Bubba = 0xc7;
		inline constexpr uint8 DevilDevan = 0xc8;
		inline constexpr uint8 Devan = 0xc9;
		inline constexpr uint8 Robot = 0xca;
		inline constexpr uint8 CarrotusPole = 0xcb;
		inline constexpr uint8 PsychPole = 0xcc;
		inline constexpr uint8 DiamondusPole = 0xcd;

		// Platforms and other machines
		inline constexpr uint8 FruitPlatform = 0xd1;
		inline constexpr uint8 BollyPlatform = 0xd2;
		inline constexpr uint8 GrassPlatform = 0xd3;
		inline constexpr uint8 PinkPlatform = 0xd4;
		inline constexpr uint8 SonicPlatform = 0xd5;
		inline constexpr uint8 SpikePlatform = 0xd6;
		inline constexpr uint8 SpikeBall = 0xd7;
		inline constexpr uint8 Generator = 0xd8;
		inline constexpr uint8 Eva = 0xd9;
		inline constexpr uint8 Bubbler = 0xda;
		inline constexpr uint8 TntPower = 0xdb;
		inline constexpr uint8 PepperPower = 0xdc;
		inline constexpr uint8 ElectroPower = 0xdd;
		inline constexpr uint8 SpikeBall3D = 0xdf;

		inline constexpr uint8 Bees = 0xe1;
		inline constexpr uint8 Copter = 0xe2;
		inline constexpr uint8 LaserShield = 0xe3;
		inline constexpr uint8 Stopwatch = 0xe4;
		inline constexpr uint8 JunglePole = 0xe5;
		inline constexpr uint8 Warp = 0xe6;
		inline constexpr uint8 BigRock = 0xe7;
		inline constexpr uint8 BigBox = 0xe8;
		inline constexpr uint8 TriggerScenery = 0xea;
		inline constexpr uint8 BollyBoss = 0xeb;
		inline constexpr uint8 Butterfly = 0xec;
		inline constexpr uint8 BeeBoy = 0xed;
		inline constexpr uint8 Snow = 0xee;
		inline constexpr uint8 TweedleBoss = 0xf1;
		inline constexpr uint8 HoveringPickup = 0xf3;
		inline constexpr uint8 FlagBase = 0xf4;
		inline constexpr uint8 XmasTurtle = 0xf8;
		inline constexpr uint8 XmasLizard = 0xf9;
		inline constexpr uint8 XmasFloatLizard = 0xfa;
		inline constexpr uint8 XmasBilsy = 0xfb;
		inline constexpr uint8 XmasDoggy = 0xfc;
		inline constexpr uint8 XmasSparks = 0xfd;
	}
}
