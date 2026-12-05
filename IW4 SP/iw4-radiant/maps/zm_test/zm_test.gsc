// zm_test: maps\_zombies sample (zone_source/scripts/maps/_zombies.gsc)
main()
{
	precachemenu( "test" );

	precachemodel("viewhands_player_marines");

	precacheitem("uzi_silencer");
	precacheitem("m1014_silencer");

	maps\_iw4r_footfx::main();
	maps\_load::main();
	maps\_zombies::main();

	level.player thread loadout();
}

loadout()
{
	wait 1;
	self setviewmodel("viewhands_player_marines");
	self giveweapon("uzi_silencer");
	self giveweapon("m1014_silencer");
	self givemaxammo("m1014_silencer");
	self givemaxammo("uzi_silencer");
	self switchtoweapon("uzi_silencer");

	level.player openpopupmenu( "test" );
	level.player waittill( "menuresponse", menu, response );
}
