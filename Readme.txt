****************************************************************
* The Spiral for SEGA Genesis / SEGA MegaDrive (final version) *
****************************************************************

A production by Resistance (2019-2022).

Code: GliGli.
Music: AceMan.
Graphics: Grass, GliGli, Optic.
Orga: 4Play.

Built using SGDK toolkit by Stef
	( https://github.com/Stephane-D/SGDK ).
Using FLUIDS v.2 by Rama Hoetzlein
	( http://www.rchoetzlein.com/eng/graphics/fluids.htm ).

Released at Evoke 2019 demo party.

Compatible with all MegaDrive / Megadrive II / Genesis / Genesis II hardware, choose the 50Hz or 60Hz version accordingly (60Hz prefered).

BlastEm emulator prefered
	( https://www.retrodev.com/blastem/ ).

Greetings:
	Titan
	Flush
	Popsy Team
	Mjj Prod
	Flower Corp
	Condense
	The Black Lotus
	Alcatraz
	Darklite
	X-Men

Febuary 2020 update:
	50Hz support (separate binary).

January 2022 update (final):
	Improved sound driver (better rendering of baked PCM reverb, better mastering,...).
	Improved blended particles effects (intro directing, fluid simulation clarity).
	Design fixes (beginning "TMSS like" message, parallax, timing,...).

Compiling:
	Built with SGDK 1.34 (december 2017)
	Copyright Stephane Dallongeville
	( https://stephane-d.github.io/SGDK/ )
	
	Run ./src/build_from_scratch.bat under Windows with SGDK 1.34 installed, uncomment the line: FIFTY= -DFIFTY in ./src/makefile.gen if you want the 60Hz version!