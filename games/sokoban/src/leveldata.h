/* *****************************************************************************
*  games/sokoban/src/leveldata.h                                              *
*  --------------------------------------------------------------------------- *
*  NOT part of the original sokoban_playdate source. All 18 level packs        *
*  bundled with the real upstream game (Source/levelpacks/*.sok, unmodified)   *
*  are embedded here via this dialect's `embedded` global-array directive      *
*  (VIRCON32_C_DIALECT.md section 16.4/3) - a global array whose contents are  *
*  read from a file AT COMPILE TIME and stored in the cartridge ROM instead    *
*  of RAM (zero RAM, zero init cycles for something this size). Each `.bin`    *
*  file (tools/gen_levelpacks.py, run once, output already checked in under   *
*  assets/levelpacks/) holds one little-endian 4-byte word per source         *
*  character plus one trailing zero word (`CLevelPackFile_parseText` is       *
*  NUL-terminated-string style, `while(*pchar)`) - the exact same real,       *
*  already-shipped technique used by C:\github\sokoban_vircon32 (a native     *
*  Vircon32 Sokoban port solving this identical problem), confirmed correct    *
*  by that project's own working ROM.                                        *
*                                                                              *
*  `pimpernel/` (a directory of individually-saved binary .lev files, a       *
*  different format entirely - almost certainly a local level-editor test     *
*  artifact, not a real shipped pack) is deliberately NOT included, per       *
*  direct instruction - see README.md's own scope notes.                     *
***************************************************************************** */

embedded int[69251] Pack_696 = "assets\\levelpacks\\Pack_696.bin";
embedded int[4604] Cosmonotes = "assets\\levelpacks\\Cosmonotes.bin";
embedded int[5118] Cosmopoly = "assets\\levelpacks\\Cosmopoly.bin";
embedded int[33621] Erim_Sever_Collection = "assets\\levelpacks\\Erim_Sever_Collection.bin";
embedded int[17357] GRIGoRusha_2001 = "assets\\levelpacks\\GRIGoRusha_2001.bin";
embedded int[7932] GRIGoRusha_2002 = "assets\\levelpacks\\GRIGoRusha_2002.bin";
embedded int[37305] GRIGoRusha_Remodel_Club = "assets\\levelpacks\\GRIGoRusha_Remodel_Club.bin";
embedded int[7964] GRIGoRusha_Special = "assets\\levelpacks\\GRIGoRusha_Special.bin";
embedded int[6131] GRIGoRusha_Star = "assets\\levelpacks\\GRIGoRusha_Star.bin";
embedded int[2352] GRIGoRusha_Sun = "assets\\levelpacks\\GRIGoRusha_Sun.bin";
embedded int[13984] LOMA = "assets\\levelpacks\\LOMA.bin";
embedded int[8058] Microcosmos = "assets\\levelpacks\\Microcosmos.bin";
embedded int[7845] Minicosmos = "assets\\levelpacks\\Minicosmos.bin";
embedded int[3824] Myriocosmos = "assets\\levelpacks\\Myriocosmos.bin";
embedded int[8085] Nabokosmos = "assets\\levelpacks\\Nabokosmos.bin";
embedded int[4573] Picokosmos = "assets\\levelpacks\\Picokosmos.bin";
embedded int[13400] SokEvo = "assets\\levelpacks\\SokEvo.bin";
embedded int[30320] SokHard = "assets\\levelpacks\\SokHard.bin";
embedded int[13247] SokWhole = "assets\\levelpacks\\SokWhole.bin";

#define NUMLEVELPACKS 19

int*[NUMLEVELPACKS] LevelPackTexts;
int*[NUMLEVELPACKS] LevelPackDisplayNames;

void setupLevelPackTables()
{
    LevelPackTexts[0] = Pack_696;
    LevelPackTexts[1] = Cosmonotes;
    LevelPackTexts[2] = Cosmopoly;
    LevelPackTexts[3] = Erim_Sever_Collection;
    LevelPackTexts[4] = GRIGoRusha_2001;
    LevelPackTexts[5] = GRIGoRusha_2002;
    LevelPackTexts[6] = GRIGoRusha_Remodel_Club;
    LevelPackTexts[7] = GRIGoRusha_Special;
    LevelPackTexts[8] = GRIGoRusha_Star;
    LevelPackTexts[9] = GRIGoRusha_Sun;
    LevelPackTexts[10] = LOMA;
    LevelPackTexts[11] = Microcosmos;
    LevelPackTexts[12] = Minicosmos;
    LevelPackTexts[13] = Myriocosmos;
    LevelPackTexts[14] = Nabokosmos;
    LevelPackTexts[15] = Picokosmos;
    LevelPackTexts[16] = SokEvo;
    LevelPackTexts[17] = SokHard;
    LevelPackTexts[18] = SokWhole;

    LevelPackDisplayNames[0] = "696";
    LevelPackDisplayNames[1] = "Cosmonotes";
    LevelPackDisplayNames[2] = "Cosmopoly";
    LevelPackDisplayNames[3] = "Erim Sever Collection";
    LevelPackDisplayNames[4] = "GRIGoRusha 2001";
    LevelPackDisplayNames[5] = "GRIGoRusha 2002";
    LevelPackDisplayNames[6] = "GRIGoRusha Remodel Club";
    LevelPackDisplayNames[7] = "GRIGoRusha Special";
    LevelPackDisplayNames[8] = "GRIGoRusha Star";
    LevelPackDisplayNames[9] = "GRIGoRusha Sun";
    LevelPackDisplayNames[10] = "LOMA";
    LevelPackDisplayNames[11] = "Microcosmos";
    LevelPackDisplayNames[12] = "Minicosmos";
    LevelPackDisplayNames[13] = "Myriocosmos";
    LevelPackDisplayNames[14] = "Nabokosmos";
    LevelPackDisplayNames[15] = "Picokosmos";
    LevelPackDisplayNames[16] = "SokEvo";
    LevelPackDisplayNames[17] = "SokHard";
    LevelPackDisplayNames[18] = "SokWhole";
}
