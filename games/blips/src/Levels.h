/* *****************************************************************************
*  games/blips/src/Levels.h                                                   *
*  --------------------------------------------------------------------------- *
*  NOT part of the original blips_playdate source. All 4 real level packs      *
*  bundled with the real upstream game (69 levels total: 26 in "Bips", 9 in    *
*  "Bips Gold", 9 in "Bips Gold (2 Players)", 25 in "Bips Platinum") are        *
*  embedded here via this dialect's `embedded` global-array directive          *
*  (VIRCON32_C_DIALECT.md section 16.4/3) - a global array whose contents are  *
*  read from a file AT COMPILE TIME and stored in the cartridge ROM instead    *
*  of RAM (zero RAM, zero init cycles).                                       *
*                                                                              *
*  The `.lev` files themselves (one file per level, each EXACTLY 50*50*6       *
*  words = 60000 bytes) are copied VERBATIM from                              *
*  C:\github\blips_vircon32 - a real, already-shipped NATIVE (non-Playdate)    *
*  Vircon32 port of this exact game, by the same author (joyrider3774). That   *
*  project already solved this identical "bake Blips level packs into a       *
*  Vircon32 ROM" problem, confirmed by its own README ("26/18/25 levels")      *
*  and a real working ROM - reusing its output directly (rather than           *
*  re-deriving the format or re-parsing the real Playdate `.bip` text packs    *
*  at build time) is strictly lower-risk. This is only possible because       *
*  `blips_playdate/src/Defines.h` and `blips_vircon32/src/Defines.h` use the    *
*  IDENTICAL tile-type-ID mapping (IDEmpty=1 .. IDExplosion=14, confirmed by    *
*  direct diff of both files' `#define`s) - the `.lev` binary format IS this   *
*  ID mapping (see below), so the same bytes mean the same tiles on both       *
*  Playdate-shim and native builds.                                           *
*                                                                              *
*  Format (reverse-engineered from blips_vircon32's own `CWorldParts_Load`     *
*  and `CWorldParts_Save_vircon` - the ORIGINAL Playdate source's own function *
*  for writing this exact layout, still present but unused upstream): a flat   *
*  array of `NrOfRows*NrOfCols` (=2500) (type,x,y) triples - one per possible  *
*  level part, in `CWorldParts.Items[]` order at bake time - padded with       *
*  (0,0,0) sentinel triples out to the full 2500-triple capacity. Loading      *
*  stops at the first (0,0,0) triple it sees (real level content never        *
*  legitimately contains a zero-type entry).                                  *
***************************************************************************** */

#ifndef LEVELS_H
#define LEVELS_H

#define NUMLEVELPACKS 4
#define MAXLEVELSPERPACK 26

embedded int[50*50*6] Bips_1 = "assets\\levelpacks\\bips\\u32_level1.lev";
embedded int[50*50*6] Bips_2 = "assets\\levelpacks\\bips\\u32_level2.lev";
embedded int[50*50*6] Bips_3 = "assets\\levelpacks\\bips\\u32_level3.lev";
embedded int[50*50*6] Bips_4 = "assets\\levelpacks\\bips\\u32_level4.lev";
embedded int[50*50*6] Bips_5 = "assets\\levelpacks\\bips\\u32_level5.lev";
embedded int[50*50*6] Bips_6 = "assets\\levelpacks\\bips\\u32_level6.lev";
embedded int[50*50*6] Bips_7 = "assets\\levelpacks\\bips\\u32_level7.lev";
embedded int[50*50*6] Bips_8 = "assets\\levelpacks\\bips\\u32_level8.lev";
embedded int[50*50*6] Bips_9 = "assets\\levelpacks\\bips\\u32_level9.lev";
embedded int[50*50*6] Bips_10 = "assets\\levelpacks\\bips\\u32_level10.lev";
embedded int[50*50*6] Bips_11 = "assets\\levelpacks\\bips\\u32_level11.lev";
embedded int[50*50*6] Bips_12 = "assets\\levelpacks\\bips\\u32_level12.lev";
embedded int[50*50*6] Bips_13 = "assets\\levelpacks\\bips\\u32_level13.lev";
embedded int[50*50*6] Bips_14 = "assets\\levelpacks\\bips\\u32_level14.lev";
embedded int[50*50*6] Bips_15 = "assets\\levelpacks\\bips\\u32_level15.lev";
embedded int[50*50*6] Bips_16 = "assets\\levelpacks\\bips\\u32_level16.lev";
embedded int[50*50*6] Bips_17 = "assets\\levelpacks\\bips\\u32_level17.lev";
embedded int[50*50*6] Bips_18 = "assets\\levelpacks\\bips\\u32_level18.lev";
embedded int[50*50*6] Bips_19 = "assets\\levelpacks\\bips\\u32_level19.lev";
embedded int[50*50*6] Bips_20 = "assets\\levelpacks\\bips\\u32_level20.lev";
embedded int[50*50*6] Bips_21 = "assets\\levelpacks\\bips\\u32_level21.lev";
embedded int[50*50*6] Bips_22 = "assets\\levelpacks\\bips\\u32_level22.lev";
embedded int[50*50*6] Bips_23 = "assets\\levelpacks\\bips\\u32_level23.lev";
embedded int[50*50*6] Bips_24 = "assets\\levelpacks\\bips\\u32_level24.lev";
embedded int[50*50*6] Bips_25 = "assets\\levelpacks\\bips\\u32_level25.lev";
embedded int[50*50*6] Bips_26 = "assets\\levelpacks\\bips\\u32_level26.lev";

embedded int[50*50*6] BipsGold_1 = "assets\\levelpacks\\bips_gold\\u32_level1.lev";
embedded int[50*50*6] BipsGold_2 = "assets\\levelpacks\\bips_gold\\u32_level2.lev";
embedded int[50*50*6] BipsGold_3 = "assets\\levelpacks\\bips_gold\\u32_level3.lev";
embedded int[50*50*6] BipsGold_4 = "assets\\levelpacks\\bips_gold\\u32_level4.lev";
embedded int[50*50*6] BipsGold_5 = "assets\\levelpacks\\bips_gold\\u32_level5.lev";
embedded int[50*50*6] BipsGold_6 = "assets\\levelpacks\\bips_gold\\u32_level6.lev";
embedded int[50*50*6] BipsGold_7 = "assets\\levelpacks\\bips_gold\\u32_level7.lev";
embedded int[50*50*6] BipsGold_8 = "assets\\levelpacks\\bips_gold\\u32_level8.lev";
embedded int[50*50*6] BipsGold_9 = "assets\\levelpacks\\bips_gold\\u32_level9.lev";

embedded int[50*50*6] BipsGold2P_1 = "assets\\levelpacks\\bips_gold_2_players\\u32_level1.lev";
embedded int[50*50*6] BipsGold2P_2 = "assets\\levelpacks\\bips_gold_2_players\\u32_level2.lev";
embedded int[50*50*6] BipsGold2P_3 = "assets\\levelpacks\\bips_gold_2_players\\u32_level3.lev";
embedded int[50*50*6] BipsGold2P_4 = "assets\\levelpacks\\bips_gold_2_players\\u32_level4.lev";
embedded int[50*50*6] BipsGold2P_5 = "assets\\levelpacks\\bips_gold_2_players\\u32_level5.lev";
embedded int[50*50*6] BipsGold2P_6 = "assets\\levelpacks\\bips_gold_2_players\\u32_level6.lev";
embedded int[50*50*6] BipsGold2P_7 = "assets\\levelpacks\\bips_gold_2_players\\u32_level7.lev";
embedded int[50*50*6] BipsGold2P_8 = "assets\\levelpacks\\bips_gold_2_players\\u32_level8.lev";
embedded int[50*50*6] BipsGold2P_9 = "assets\\levelpacks\\bips_gold_2_players\\u32_level9.lev";

embedded int[50*50*6] BipsPlatinum_1 = "assets\\levelpacks\\bips_platinum\\u32_level1.lev";
embedded int[50*50*6] BipsPlatinum_2 = "assets\\levelpacks\\bips_platinum\\u32_level2.lev";
embedded int[50*50*6] BipsPlatinum_3 = "assets\\levelpacks\\bips_platinum\\u32_level3.lev";
embedded int[50*50*6] BipsPlatinum_4 = "assets\\levelpacks\\bips_platinum\\u32_level4.lev";
embedded int[50*50*6] BipsPlatinum_5 = "assets\\levelpacks\\bips_platinum\\u32_level5.lev";
embedded int[50*50*6] BipsPlatinum_6 = "assets\\levelpacks\\bips_platinum\\u32_level6.lev";
embedded int[50*50*6] BipsPlatinum_7 = "assets\\levelpacks\\bips_platinum\\u32_level7.lev";
embedded int[50*50*6] BipsPlatinum_8 = "assets\\levelpacks\\bips_platinum\\u32_level8.lev";
embedded int[50*50*6] BipsPlatinum_9 = "assets\\levelpacks\\bips_platinum\\u32_level9.lev";
embedded int[50*50*6] BipsPlatinum_10 = "assets\\levelpacks\\bips_platinum\\u32_level10.lev";
embedded int[50*50*6] BipsPlatinum_11 = "assets\\levelpacks\\bips_platinum\\u32_level11.lev";
embedded int[50*50*6] BipsPlatinum_12 = "assets\\levelpacks\\bips_platinum\\u32_level12.lev";
embedded int[50*50*6] BipsPlatinum_13 = "assets\\levelpacks\\bips_platinum\\u32_level13.lev";
embedded int[50*50*6] BipsPlatinum_14 = "assets\\levelpacks\\bips_platinum\\u32_level14.lev";
embedded int[50*50*6] BipsPlatinum_15 = "assets\\levelpacks\\bips_platinum\\u32_level15.lev";
embedded int[50*50*6] BipsPlatinum_16 = "assets\\levelpacks\\bips_platinum\\u32_level16.lev";
embedded int[50*50*6] BipsPlatinum_17 = "assets\\levelpacks\\bips_platinum\\u32_level17.lev";
embedded int[50*50*6] BipsPlatinum_18 = "assets\\levelpacks\\bips_platinum\\u32_level18.lev";
embedded int[50*50*6] BipsPlatinum_19 = "assets\\levelpacks\\bips_platinum\\u32_level19.lev";
embedded int[50*50*6] BipsPlatinum_20 = "assets\\levelpacks\\bips_platinum\\u32_level20.lev";
embedded int[50*50*6] BipsPlatinum_21 = "assets\\levelpacks\\bips_platinum\\u32_level21.lev";
embedded int[50*50*6] BipsPlatinum_22 = "assets\\levelpacks\\bips_platinum\\u32_level22.lev";
embedded int[50*50*6] BipsPlatinum_23 = "assets\\levelpacks\\bips_platinum\\u32_level23.lev";
embedded int[50*50*6] BipsPlatinum_24 = "assets\\levelpacks\\bips_platinum\\u32_level24.lev";
embedded int[50*50*6] BipsPlatinum_25 = "assets\\levelpacks\\bips_platinum\\u32_level25.lev";

int*[NUMLEVELPACKS][MAXLEVELSPERPACK] Levels;
int[NUMLEVELPACKS] PackLevelCounts;
int[NUMLEVELPACKS][20] PackDisplayNames;

void setupLevels( void )
{
    Levels[0][0] = Bips_1;
    Levels[0][1] = Bips_2;
    Levels[0][2] = Bips_3;
    Levels[0][3] = Bips_4;
    Levels[0][4] = Bips_5;
    Levels[0][5] = Bips_6;
    Levels[0][6] = Bips_7;
    Levels[0][7] = Bips_8;
    Levels[0][8] = Bips_9;
    Levels[0][9] = Bips_10;
    Levels[0][10] = Bips_11;
    Levels[0][11] = Bips_12;
    Levels[0][12] = Bips_13;
    Levels[0][13] = Bips_14;
    Levels[0][14] = Bips_15;
    Levels[0][15] = Bips_16;
    Levels[0][16] = Bips_17;
    Levels[0][17] = Bips_18;
    Levels[0][18] = Bips_19;
    Levels[0][19] = Bips_20;
    Levels[0][20] = Bips_21;
    Levels[0][21] = Bips_22;
    Levels[0][22] = Bips_23;
    Levels[0][23] = Bips_24;
    Levels[0][24] = Bips_25;
    Levels[0][25] = Bips_26;
    PackLevelCounts[0] = 26;
    strcpy( PackDisplayNames[0], "Bips" );

    Levels[1][0] = BipsGold_1;
    Levels[1][1] = BipsGold_2;
    Levels[1][2] = BipsGold_3;
    Levels[1][3] = BipsGold_4;
    Levels[1][4] = BipsGold_5;
    Levels[1][5] = BipsGold_6;
    Levels[1][6] = BipsGold_7;
    Levels[1][7] = BipsGold_8;
    Levels[1][8] = BipsGold_9;
    PackLevelCounts[1] = 9;
    strcpy( PackDisplayNames[1], "Bips Gold" );

    Levels[2][0] = BipsGold2P_1;
    Levels[2][1] = BipsGold2P_2;
    Levels[2][2] = BipsGold2P_3;
    Levels[2][3] = BipsGold2P_4;
    Levels[2][4] = BipsGold2P_5;
    Levels[2][5] = BipsGold2P_6;
    Levels[2][6] = BipsGold2P_7;
    Levels[2][7] = BipsGold2P_8;
    Levels[2][8] = BipsGold2P_9;
    PackLevelCounts[2] = 9;
    strcpy( PackDisplayNames[2], "Bips Gold (2P)" );

    Levels[3][0] = BipsPlatinum_1;
    Levels[3][1] = BipsPlatinum_2;
    Levels[3][2] = BipsPlatinum_3;
    Levels[3][3] = BipsPlatinum_4;
    Levels[3][4] = BipsPlatinum_5;
    Levels[3][5] = BipsPlatinum_6;
    Levels[3][6] = BipsPlatinum_7;
    Levels[3][7] = BipsPlatinum_8;
    Levels[3][8] = BipsPlatinum_9;
    Levels[3][9] = BipsPlatinum_10;
    Levels[3][10] = BipsPlatinum_11;
    Levels[3][11] = BipsPlatinum_12;
    Levels[3][12] = BipsPlatinum_13;
    Levels[3][13] = BipsPlatinum_14;
    Levels[3][14] = BipsPlatinum_15;
    Levels[3][15] = BipsPlatinum_16;
    Levels[3][16] = BipsPlatinum_17;
    Levels[3][17] = BipsPlatinum_18;
    Levels[3][18] = BipsPlatinum_19;
    Levels[3][19] = BipsPlatinum_20;
    Levels[3][20] = BipsPlatinum_21;
    Levels[3][21] = BipsPlatinum_22;
    Levels[3][22] = BipsPlatinum_23;
    Levels[3][23] = BipsPlatinum_24;
    Levels[3][24] = BipsPlatinum_25;
    PackLevelCounts[3] = 25;
    strcpy( PackDisplayNames[3], "Bips Platinum" );
}

#endif
