main()
{
	maps\highrise_precache::main();
	maps\createart\highrise_art::main();
	maps\highrise_fx::main();
	maps\_explosive_barrels::main();
	
	maps\_compass::setupMiniMap( "compass_map_highrise" );
	
	setdvar( "r_lightGridEnableTweaks", 1 );
	setdvar( "r_lightGridIntensity", 1.11 );
	setdvar( "r_lightGridContrast", .9 );

	VisionSetNaked( "highrise" );
	ambientPlay( "embient_highrise" );

	game[ "attackers" ] = "axis";
	game[ "defenders" ] = "allies";
	
	// raise up planes to avoid them flying through buildings
	level.airstrikeHeightScale = 3;

	setdvar( "compassmaxrange", "2100" );

	precachemenu( "test" );

	precachemodel("viewhands_sniper_us_army");

	precacheitem("pp2000_thermal");
	precacheitem("mp5");
	precacheitem("m14_scoped");

	maps\_iw4r_footfx::main();
	maps\_load::main();
	maps\_zombies::main();

	level.player thread loadout();
}

loadout()
{
	wait 1;
	self setviewmodel("viewhands_sniper_us_army");
	self giveweapon("pp2000_thermal");
	self giveweapon("mp5");
	self givemaxammo("mp5");
	self giveweapon("m14_scoped");
	self givemaxammo("m14_scoped");
	self givemaxammo("pp2000_thermal");
	self switchtoweapon("pp2000_thermal");
}