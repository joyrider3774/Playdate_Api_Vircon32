/* *****************************************************************************
*  games/playpong/src/game/pong.c                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original pong.c - the actual gameplay (paddles, ball,          *
*  collisions, simple AI, scoring). By far the largest file in this port; the *
*  dialect changes below are all instances of classes already established    *
*  elsewhere in this project (see games/playpong/README.md for the full      *
*  rundown), applied at volume here rather than introducing anything new:     *
*   - `static` dropped everywhere; every module-level identifier got a       *
*     `png_`/`Png_` prefix (functions, images, sprites, sfx, the paddle/ball/ *
*     AI/game-data state, the OUTER state machine) since `welcome.c`/`menu.c` *
*     declare several of the exact same names                                *
*     (`Start`/`Update`/`Init`/`Load`/`Create`/`Logic`/`Render`/`CleanUp`/     *
*     `StFadeIn`/`StFadeOut`, `background_img`/`background_spr`). The INNER   *
*     gameplay state machine (`GAME_STATE_*`) was already unique project-wide *
*     and kept its enum names, but its state VARS were still renamed to       *
*     `png_game_state`/`png_game_next_state` for symmetry with everything     *
*     else in this file. The module-level float constants                    *
*     (`VERTICAL_OFFSET`, `PLAYER_SPEED`, `BALL_MIN_SPEED`, etc.) are already  *
*     unique project-wide and were left unprefixed.                          *
*   - `enum { STATE_IDLE, ... };` (the OUTER state machine) -> `#define       *
*     PNG_SCR_IDLE 0` etc - collides with `menu.c`'s own OUTER `STATE_*` set  *
*     at several DIFFERENT enum values (a real value mismatch, not just a    *
*     naming clash - see menu.c's own header comment).                       *
*   - `typedef struct PlayerStruct {...} PlayerStruct;` / `BallStruct` /       *
*     `AiStruct` / `GameDataStruct` (named struct + typedef of the SAME       *
*     name) -> bare, non-typedef'd struct definitions (matches                *
*     ngn_defines.h's Vector2/Size2 convention). The nested INLINE struct     *
*     bodies (`struct StageBoundaries {...} stage_bounds;` inside             *
*     `PlayerStruct`, `struct BallCollisions {...} collisions;` inside        *
*     `BallStruct`) were hoisted to their own top-level, non-nested struct    *
*     definitions - the same caution applied throughout this port to any     *
*     "struct tag declared and used as a field in the same statement, nested  *
*     inside another struct's body" shape (see ngn_input.h's own header       *
*     comment for the same treatment and why).                              *
*   - **A real by-value-struct-crossing-a-function-boundary bug, not just a   *
*     style choice**: `GetNewAngle(PlayerStruct paddle)` and                 *
*     `GetServiceAngle(PlayerStruct paddle)` both take `PlayerStruct` BY      *
*     VALUE - a struct holding two pointers, three `Vector2`s (2 floats       *
*     each), two `int`s, a nested 2-float struct, and an `int` = 12 words,    *
*     nowhere close to fitting this platform's one-word function-boundary     *
*     limit (VIRCON32_C_DIALECT.md SS4/SS15.1 - a hard compile error, not a    *
*     warning). Converted to `PlayerStruct*` (out-pointer idiom, SS15.2) -      *
*     every call site now passes `&png_paddle_left`/`&png_paddle_right`, and  *
*     the functions' own bodies use `paddle->field` instead of               *
*     `paddle.field`.                                                       *
*   - **Two real ternary operators, not just the well-known `pong.c`-wide     *
*     class of change**: `PaddleRightUpdate`'s crank-angle unwrap             *
*     (`(angle > 180.0) ? (360.0 - angle) : angle`) and `AiService`'s coin-   *
*     flip (`(... >= 127) ? true : false`) both needed rewriting to if/else - *
*     this dialect has no ternary operator at all.                          *
*   - `int8_t`/`uint8_t`/`int32_t`/`uint32_t` -> `int` throughout (no          *
*     sub-word/unsigned integer types here at all).                          *
*   - `fabsf`/`cosf`/`sinf` -> `fabs`/`cos`/`sin` (no `f`-suffixed math        *
*     functions on this platform - everything is already single-precision).  *
*   - Every float literal's `f` suffix dropped (`12.0f` -> `12.0`, etc.) -    *
*     rejected by this dialect's lexer.                                     *
*   - `playdate->graphics->getBitmapData(...)` needed no signature change -   *
*     already matches this shim's real `Gfx_GetBitmapDataFunc` exactly.      *
*   - **`playdate->system->formatString(&path, "data/sprites/numbers/         *
*     n%d_39x55.png", i)`** (variadic, doesn't exist here) -> Vircon32's real  *
*     `itoa()` plus manual `strcpy`/`strcat` into a small fixed stack buffer  *
*     building this port's own asset-registry name (`"graphics/n" + i`,      *
*     see src/vircon_assets.c) - the upstream heap-allocated `char* path`     *
*     (fresh every loop iteration via `formatString`, freed once after the   *
*     loop via `realloc(path, 0)`) is gone entirely, needing no alloc/free   *
*     at all any more.                                                      *
*   - The three commented-out debug `logToConsole`/`formatString` lines      *
*     inside `AiControl`/`AiGetDifficultyLevel`/`StGamePoint` were dropped -  *
*     dead code even upstream (never compiled in, `//`-commented from the    *
*     start) - porting them faithfully as comments would have added nothing. *
*   - Asset path strings rewritten to this port's own build-time asset-       *
*     registry names (`src/vircon_assets.c`) throughout.                    *
***************************************************************************** */

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"
// Project
#include "pong.h"
#include "defines.h"
#include "vfx.h"

// Program definitions
#define SCORE_NUMBERS 10

// Program configuration constants
float VERTICAL_OFFSET = 12.0;
float HORIZONTAL_OFFSET = 24.0;
float PLAYER_SPEED = 10.0;
float PLAYER_SNAP = 0.25;
float PLAYER_SMOOTH = 4.0;
float CRANK_SMOOTH = 4.0;
float BALL_MIN_SPEED = 5.0;
float BALL_MAX_SPEED = 15.0;
float BALL_ACCELERATION = 1.20;
float BALL_MIN_ANGLE = (5.0 * DEG2RAD);
float BALL_MAX_ANGLE = (60.0 * DEG2RAD);
float BALL_SERVICE_OFFSET = 24.0;

// Internal functions
bool Png_Start(int player, int points);
void Png_Update(void);
void Png_Init(void);
bool Png_Load(void);
void Png_Create(void);
void Png_Logic(void);
void Png_Render(void);
void Png_Reset(void);
void Png_CleanUp(void);

// Outer screen state machine
#define PNG_SCR_IDLE     0
#define PNG_SCR_START    1
#define PNG_SCR_UPDATE   2
#define PNG_SCR_FADE_IN  3
#define PNG_SCR_FADE_OUT 4
#define PNG_SCR_EXIT     5
int png_state = PNG_SCR_START;
int png_next_state = PNG_SCR_START;

// Graphics
LCDBitmap* png_background_img;
LCDBitmap* png_paddle_img;
LCDBitmap*[SCORE_NUMBERS] png_numbers_img;
LCDBitmap* png_left_wins_img;
LCDBitmap* png_right_wins_img;
LCDSprite* png_background_spr;
LCDSprite* png_score_left_t_spr;
LCDSprite* png_score_left_u_spr;
LCDSprite* png_score_right_t_spr;
LCDSprite* png_score_right_u_spr;
LCDSprite* png_left_wins_spr;
LCDSprite* png_right_wins_spr;

// Sound effects
AudioSample* png_paddle_hit_wav;
AudioSample* png_ball_hit_wav;
AudioSample* png_game_point_wav;
AudioSample* png_player_left_wav;
AudioSample* png_player_right_wav;
SamplePlayer* png_paddle_hit_sfx;
SamplePlayer* png_ball_hit_sfx;
SamplePlayer* png_game_point_sfx;
SamplePlayer* png_winner_sfx;

// Paddles
void Png_PaddleLeftUpdate(void);
void Png_PaddleRightUpdate(void);

// Boundaries of a paddle's allowed vertical travel (hoisted out of
// PlayerStruct - see this file's own header comment)
struct StageBoundaries {
    float top;
    float bottom;
};

// Paddle data
struct PlayerStruct {
    LCDBitmap* img;
    LCDSprite* sprite;
    Vector2 position;
    Vector2 last_position;
    Vector2 target_position;
    int width;
    int height;
    Vector2 speed;
    StageBoundaries stage_bounds;
    int player_id;
};
PlayerStruct png_paddle_left, png_paddle_right;
float png_crank_angle;

// Ball
void Png_BallUpdate(void);

// Ball collision boundaries (hoisted out of BallStruct - see this file's own
// header comment)
struct BallCollisions {
    float top;
    float bottom;
    float left;
    float right;
};

// Ball data
struct BallStruct {
    LCDBitmap* img;
    LCDSprite* sprite;
    Vector2 position;
    Vector2 last_position;
    int width;
    int height;
    Vector2 speed;
    float velocity;
    BallCollisions collisions;
};
BallStruct png_ball;

// Collisions
void Png_CollisionsPlayerLeft(void);
void Png_CollisionsPlayerRight(void);
bool Png_PaddleHit(float hit_line, float top, float bottom);
void Png_CollisionWallTop(void);
void Png_CollisionWallBottom(void);
void Png_WallHit(float hit_line);
float Png_GetNewAngle(PlayerStruct* paddle);
float Png_GetServiceAngle(PlayerStruct* paddle);
void Png_PaddleEdgeCollisions(PlayerStruct* paddle);

// AI
#define AI_DIFFICULTY_VERY_EASY 0
#define AI_DIFFICULTY_EASY      1
#define AI_DIFFICULTY_NORMAL    2
#define AI_DIFFICULTY_HARD      3
#define AI_DIFFICULTY_VERY_HARD 4
struct AiStruct {
    int player_id;          // Player controlled by the AI (NEUTRAL = none)
    int difficulty;         // Current difficulty level
    int activity_time;      // Active time
    int colddown_time;      // Idle time
    bool mode_activity;     // Active mode?
    int timer;              // Timer variable
    float min_distance;     // Minimum reaction distance
    bool enabled;            // AI enabled
    int state;               // AI function state
    int next_state;          // Next state
    bool direction;           // Direction
};
AiStruct png_ai;
void Png_AiControl(PlayerStruct* paddle);
void Png_AiGetDifficultyLevel(void);
bool Png_AiService(PlayerStruct* paddle, bool serving);

// Gameplay state machine
#define GAME_STATE_SERVICE   0
#define GAME_STATE_PLAY      1
#define GAME_STATE_POINT     2
#define GAME_STATE_NEXT_SET  3
#define GAME_STATE_GAME_OVER 4
int png_game_state, png_game_next_state;
void Png_StGameService(void);
void Png_StGamePlay(void);
void Png_StGamePoint(void);
void Png_StGameNextSet(void);
void Png_StGameOver(void);
void Png_StFadeIn(void);
void Png_StFadeOut(void);

// Match data
struct GameDataStruct {
    int max_score;           // Selected max score
    int score_left;          // Left player (1)
    int score_right;         // Right player (2)
    int who_serves;          // Who serves (0 == neutral serve) ?
    int who_scored;          // Who scored ?
    bool input_enabled;       // Player input commands enabled?
};
GameDataStruct png_game_data;

// Module core
int Pong(int player, int points)
{
    NGN_System_DisableCallback();

    int r = -1;

    switch (png_state) {

        case PNG_SCR_IDLE:
            break;

        case PNG_SCR_START:
            Png_Start(player, points);
            break;

        case PNG_SCR_UPDATE:
            Png_Update();
            break;

        case PNG_SCR_FADE_IN:
            Png_StFadeIn();
            break;

        case PNG_SCR_FADE_OUT:
            Png_StFadeOut();
            break;

        case PNG_SCR_EXIT:
            Png_CleanUp();
            r = 0;
            break;

    }
    png_state = png_next_state;

    NGN_System_FrameSync();
    NGN_System_EnableCallback();

    return r;
}

// Initial game processes
bool Png_Start(int player, int points)
{
    Png_Init();

    if (!Png_Load()) {
        playdate->system->logToConsole("Loading failed!");
        png_next_state = PNG_SCR_IDLE;
        return false;
    }

    Png_Create();

    Png_Reset();

    switch (player) {
        case PLAYER_ID_LEFT:
            png_ai.player_id = PLAYER_ID_RIGHT;
            break;
        case PLAYER_ID_RIGHT:
            png_ai.player_id = PLAYER_ID_LEFT;
            break;
        default:
            png_ai.player_id = PLAYER_ID_NEUTRAL;
            break;
    }

    png_game_data.max_score = points;

    Vfx_Cls();
    Vfx_FadeInSetup();

    png_next_state = PNG_SCR_FADE_IN;

    return true;
}

// Update loop
void Png_Update(void)
{
    Png_Logic();

    Png_Render();
}

// Pre-start setup
void Png_Init(void)
{
    png_background_img = NULL;
    png_paddle_img = NULL;
    for (int i = 0; i < SCORE_NUMBERS; i ++) png_numbers_img[i] = NULL;
    png_left_wins_img = NULL;
    png_right_wins_img = NULL;

    png_background_spr = NULL;
    png_score_left_t_spr = NULL;
    png_score_left_u_spr = NULL;
    png_score_right_t_spr = NULL;
    png_score_right_u_spr = NULL;

    png_paddle_hit_wav = NULL;
    png_ball_hit_wav = NULL;
    png_game_point_wav = NULL;
    png_player_left_wav = NULL;
    png_player_right_wav = NULL;
    png_paddle_hit_sfx = NULL;
    png_ball_hit_sfx = NULL;
    png_game_point_sfx = NULL;
    png_winner_sfx = NULL;
}

// File loading
bool Png_Load(void)
{
    bool successful = true;

    png_background_img = NGN_Load_Bitmap("graphics/background");
    if (!png_background_img) successful = false;

    png_paddle_img = NGN_Load_Bitmap("graphics/paddle");
    if (!png_paddle_img) successful = false;

    png_ball.img = NGN_Load_Bitmap("graphics/ball");
    if (!png_ball.img) successful = false;

    // Scoreboard digits
    for (int i = 0; i < SCORE_NUMBERS; i ++) {
        int[8] num;
        int[32] path;
        itoa(i, num, 10);
        strcpy(path, "graphics/n");
        strcat(path, num);
        png_numbers_img[i] = NGN_Load_Bitmap(path);
        if (!png_numbers_img[i]) successful = false;
    }

    png_left_wins_img = NGN_Load_Bitmap("graphics/msg_left_wins");
    if (!png_left_wins_img) successful = false;
    png_right_wins_img = NGN_Load_Bitmap("graphics/msg_right_wins");
    if (!png_right_wins_img) successful = false;

    png_paddle_hit_wav = playdate->sound->sample->load("sounds/paddle_hit");
    if (!png_paddle_hit_wav) successful = false;
    png_ball_hit_wav = playdate->sound->sample->load("sounds/ball_hit");
    if (!png_ball_hit_wav) successful = false;
    png_game_point_wav = playdate->sound->sample->load("sounds/game_point");
    if (!png_game_point_wav) successful = false;
    png_player_left_wav = playdate->sound->sample->load("sounds/player_left_wins");
    if (!png_player_left_wav) successful = false;
    png_player_right_wav = playdate->sound->sample->load("sounds/player_right_wins");
    if (!png_player_right_wav) successful = false;

    if (!NGN_Sound_BgmOpen("music/game")) successful = false;

    return successful;
}

// Scene creation
void Png_Create(void)
{
    png_background_spr = NGN_Sprite_Create(png_background_img, (SCR_WIDTH / 2), (SCR_HEIGHT / 2));

    png_score_left_t_spr = NGN_Sprite_Create(png_numbers_img[0], 115.0, 52.0);
    png_score_left_u_spr = NGN_Sprite_Create(png_numbers_img[0], (115.0 + 44.0), 52.0);

    png_score_right_t_spr = NGN_Sprite_Create(png_numbers_img[0], 240.0, 52.0);
    png_score_right_u_spr = NGN_Sprite_Create(png_numbers_img[0], (240.0 + 44.0), 52.0);

    png_paddle_left.position.x = HORIZONTAL_OFFSET;
    png_paddle_left.position.y = (SCR_HEIGHT / 2);
    png_paddle_left.last_position = png_paddle_left.target_position = png_paddle_left.position;
    png_paddle_left.sprite = NGN_Sprite_Create(png_paddle_img, png_paddle_left.position.x, png_paddle_left.position.y);
    playdate->graphics->getBitmapData(png_paddle_img, &png_paddle_left.width, &png_paddle_left.height, NULL, NULL, NULL);
    png_paddle_left.img = png_paddle_img;
    png_paddle_left.stage_bounds.top = (VERTICAL_OFFSET + (png_paddle_left.height / 2));
    png_paddle_left.stage_bounds.bottom = (SCR_HEIGHT - (VERTICAL_OFFSET + (png_paddle_left.height / 2)));
    png_paddle_left.player_id = PLAYER_ID_LEFT;

    png_paddle_right.position.x = (SCR_WIDTH - HORIZONTAL_OFFSET);
    png_paddle_right.position.y = (SCR_HEIGHT / 2);
    png_paddle_right.last_position = png_paddle_right.target_position = png_paddle_right.position;
    png_paddle_right.sprite = NGN_Sprite_Create(png_paddle_img, png_paddle_right.position.x, png_paddle_right.position.y);
    playdate->graphics->getBitmapData(png_paddle_img, &png_paddle_right.width, &png_paddle_right.height, NULL, NULL, NULL);
    png_paddle_right.img = png_paddle_img;
    png_paddle_right.stage_bounds.top = (VERTICAL_OFFSET + (png_paddle_right.height / 2));
    png_paddle_right.stage_bounds.bottom = (SCR_HEIGHT - (VERTICAL_OFFSET + (png_paddle_right.height / 2)));
    png_paddle_right.player_id = PLAYER_ID_RIGHT;

    png_ball.position.x = (SCR_WIDTH / 2);
    png_ball.position.y = (SCR_HEIGHT / 2);
    png_ball.last_position = png_ball.position;
    png_ball.sprite = NGN_Sprite_Create(png_ball.img, png_ball.position.x, png_ball.position.y);
    playdate->graphics->getBitmapData(png_ball.img, &png_ball.width, &png_ball.height, NULL, NULL, NULL);
    png_ball.speed.x = BALL_MIN_SPEED;
    png_ball.speed.y = BALL_MIN_SPEED;
    png_ball.collisions.top = (VERTICAL_OFFSET + (png_ball.height / 2));
    png_ball.collisions.bottom = (SCR_HEIGHT - (VERTICAL_OFFSET + (png_ball.height / 2)));
    png_ball.collisions.left = 0.0;
    png_ball.collisions.right = SCR_WIDTH;
    png_ball.velocity = BALL_MIN_SPEED;

    png_left_wins_spr = NGN_Sprite_Create(png_left_wins_img, (SCR_WIDTH / 2), 154);
    playdate->sprite->setVisible(png_left_wins_spr, false);
    png_right_wins_spr = NGN_Sprite_Create(png_right_wins_img, (SCR_WIDTH / 2), 154);
    playdate->sprite->setVisible(png_right_wins_spr, false);

    png_paddle_hit_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(png_paddle_hit_sfx, png_paddle_hit_wav);
    png_ball_hit_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(png_ball_hit_sfx, png_ball_hit_wav);
    png_game_point_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(png_game_point_sfx, png_game_point_wav);
    png_winner_sfx = playdate->sound->sampleplayer->newPlayer();

    NGN_Sound_BgmPlay(0);
    NGN_Sound_BgmSetVolume(0.0);
}

// Gameplay logic
void Png_Logic(void)
{
    switch (png_game_state) {
        case GAME_STATE_SERVICE:
            Png_StGameService();
            break;
        case GAME_STATE_PLAY:
            Png_StGamePlay();
            break;
        case GAME_STATE_POINT:
            Png_StGamePoint();
            break;
        case GAME_STATE_NEXT_SET:
            Png_StGameNextSet();
            break;
        case GAME_STATE_GAME_OVER:
            Png_StGameOver();
            break;
        default:
            break;
    }
    png_game_state = png_game_next_state;
}

// Graphics render
void Png_Render(void)
{
    playdate->sprite->drawSprites();
}

// Initial match data
void Png_Reset(void)
{
    playdate->sprite->setVisible(png_left_wins_spr, false);
    playdate->sprite->setVisible(png_right_wins_spr, false);

    png_game_data.who_serves = PLAYER_ID_NEUTRAL;
    png_game_data.who_scored = PLAYER_ID_NEUTRAL;
    png_game_data.score_left = 0;
    png_game_data.score_right = 0;
    png_game_data.input_enabled = true;
    png_crank_angle = 0.0;

    png_game_state = png_game_next_state = GAME_STATE_SERVICE;

    png_ai.timer = 0;
    png_ai.state = png_ai.next_state = 0;
}

// Data cleanup before exiting
void Png_CleanUp(void)
{
    NGN_Sound_BgmClose();

    NGN_Sound_FreeSfx(png_paddle_hit_sfx);
    NGN_Sound_FreeSfx(png_ball_hit_sfx);
    NGN_Sound_FreeSfx(png_game_point_sfx);
    NGN_Sound_FreeSfx(png_winner_sfx);

    NGN_Sound_FreeSample(png_paddle_hit_wav);
    NGN_Sound_FreeSample(png_ball_hit_wav);
    NGN_Sound_FreeSample(png_game_point_wav);
    NGN_Sound_FreeSample(png_player_left_wav);
    NGN_Sound_FreeSample(png_player_right_wav);

    NGN_Sprite_Delete(png_background_spr);
    NGN_Sprite_Delete(png_score_left_t_spr);
    NGN_Sprite_Delete(png_score_left_u_spr);
    NGN_Sprite_Delete(png_score_right_t_spr);
    NGN_Sprite_Delete(png_score_right_u_spr);
    NGN_Sprite_Delete(png_left_wins_spr);
    NGN_Sprite_Delete(png_right_wins_spr);

    playdate->sprite->removeAllSprites();

    NGN_Unload_Bitmap(png_background_img);
    NGN_Unload_Bitmap(png_paddle_img);
    for (int i = 0; i < SCORE_NUMBERS; i ++) NGN_Unload_Bitmap(png_numbers_img[i]);
    NGN_Unload_Bitmap(png_left_wins_img);
    NGN_Unload_Bitmap(png_right_wins_img);

    png_state = png_next_state = PNG_SCR_START;
}

// Left paddle
void Png_PaddleLeftUpdate(void)
{
    if (!png_game_data.input_enabled) return;

    float speed = 0.0;
    if (ngn_input.dpad.up.held) speed -= PLAYER_SPEED;
    if (ngn_input.dpad.down.held) speed += PLAYER_SPEED;

    png_paddle_left.target_position.y += speed;

    if (png_paddle_left.target_position.y < png_paddle_left.stage_bounds.top) png_paddle_left.target_position.y = png_paddle_left.stage_bounds.top;
    if (png_paddle_left.target_position.y > png_paddle_left.stage_bounds.bottom) png_paddle_left.target_position.y = png_paddle_left.stage_bounds.bottom;

    float v = ((png_paddle_left.target_position.y - png_paddle_left.position.y) / PLAYER_SMOOTH);
    if (fabs(v) < PLAYER_SNAP) {
        png_paddle_left.position.y = png_paddle_left.target_position.y;
    } else {
        png_paddle_left.position.y += v;
    }

    playdate->sprite->moveTo(png_paddle_left.sprite, png_paddle_left.position.x, png_paddle_left.position.y);
    png_paddle_left.last_position = png_paddle_left.position;
}

// Right paddle
void Png_PaddleRightUpdate(void)
{
    if (!png_game_data.input_enabled) return;

    // Crank control
    float angle;
    if (ngn_input.crank.angle > 180.0) {
        angle = (360.0 - ngn_input.crank.angle);
    } else {
        angle = ngn_input.crank.angle;
    }
    float delta = ((angle - png_crank_angle) / CRANK_SMOOTH);
    png_crank_angle += delta;
    float gap = (png_paddle_right.stage_bounds.bottom - png_paddle_right.stage_bounds.top);
    float offset = ((png_crank_angle * gap) / 180.0);
    png_paddle_right.position.y = (png_paddle_right.stage_bounds.top + offset);

    if (png_paddle_right.position.y < png_paddle_right.stage_bounds.top) png_paddle_right.position.y = png_paddle_right.stage_bounds.top;
    if (png_paddle_right.position.y > png_paddle_right.stage_bounds.bottom) png_paddle_right.position.y = png_paddle_right.stage_bounds.bottom;

    playdate->sprite->moveTo(png_paddle_right.sprite, png_paddle_right.position.x, png_paddle_right.position.y);
    png_paddle_right.last_position = png_paddle_right.position;
}

// Ball
void Png_BallUpdate(void)
{
    png_ball.position.x += png_ball.speed.x;
    png_ball.position.y += png_ball.speed.y;

    Png_CollisionWallTop();
    Png_CollisionWallBottom();

    Png_CollisionsPlayerLeft();
    Png_CollisionsPlayerRight();

    // Right player's point (2)
    if (png_ball.position.x < png_ball.collisions.left) {
        png_ball.position.x = png_ball.collisions.left;
        png_game_data.who_scored = PLAYER_ID_RIGHT;
        png_game_data.who_serves = PLAYER_ID_LEFT;
        png_game_next_state = GAME_STATE_POINT;
    }
    // Left player's point (1)
    if (png_ball.position.x > png_ball.collisions.right) {
        png_ball.position.x = png_ball.collisions.right;
        png_game_data.who_scored = PLAYER_ID_LEFT;
        png_game_data.who_serves = PLAYER_ID_RIGHT;
        png_game_next_state = GAME_STATE_POINT;
    }

    playdate->sprite->moveTo(png_ball.sprite, png_ball.position.x, png_ball.position.y);
    png_ball.last_position = png_ball.position;
}

// Collisions with the left player
void Png_CollisionsPlayerLeft(void)
{
    if (png_ball.speed.x > 0.0) return;

    float hit_line = (png_paddle_left.position.x + (png_paddle_left.width / 2) + (png_ball.width / 2));
    float top = (png_paddle_left.position.y - (png_paddle_left.height / 2) - (png_ball.height / 2));
    float bottom = (png_paddle_left.position.y + (png_paddle_left.height / 2) + (png_ball.height / 2));

    if (png_ball.position.x > hit_line) return;

    if (png_ball.last_position.x < hit_line) {
        Png_PaddleEdgeCollisions(&png_paddle_left);
    } else {
        if (Png_PaddleHit(hit_line, top, bottom)) {
            png_ball.velocity *= BALL_ACCELERATION;
            if (png_ball.velocity > BALL_MAX_SPEED) png_ball.velocity = BALL_MAX_SPEED;
            float angle = Png_GetNewAngle(&png_paddle_left);
            png_ball.speed.x = (cos(angle) * png_ball.velocity);
            png_ball.speed.y = (sin(angle) * png_ball.velocity);
        }
    }
}

// Collisions with the right player
void Png_CollisionsPlayerRight(void)
{
    if (png_ball.speed.x < 0.0) return;

    float hit_line = (png_paddle_right.position.x - (png_paddle_right.width / 2) - (png_ball.width / 2));
    float top = (png_paddle_right.position.y - (png_paddle_right.height / 2) - (png_ball.height / 2));
    float bottom = (png_paddle_right.position.y + (png_paddle_right.height / 2) + (png_ball.height / 2));

    if (png_ball.position.x < hit_line) return;

    if (png_ball.last_position.x > hit_line) {
        Png_PaddleEdgeCollisions(&png_paddle_right);
    } else {
        if (Png_PaddleHit(hit_line, top, bottom)) {
            png_ball.velocity *= BALL_ACCELERATION;
            if (png_ball.velocity > BALL_MAX_SPEED) png_ball.velocity = BALL_MAX_SPEED;
            float angle = (PI - Png_GetNewAngle(&png_paddle_right));
            png_ball.speed.x = (cos(angle) * png_ball.velocity);
            png_ball.speed.y = (sin(angle) * png_ball.velocity);
        }
    }
}

// Collision with the paddles (calculated by interpolation)
bool Png_PaddleHit(float hit_line, float top, float bottom)
{
    bool collision = false;

    Vector2 distance;
    distance.x = fabs(png_ball.position.x - png_ball.last_position.x);
    distance.y = (png_ball.position.y - png_ball.last_position.y);
    Vector2 delta;
    delta.x = fabs(png_ball.last_position.x - hit_line);
    delta.y = ((distance.y * delta.x) / distance.x);
    Vector2 hit_point;
    hit_point.x = hit_line;
    hit_point.y = (png_ball.last_position.y + delta.y);

    if ((hit_point.y >= top) && (hit_point.y <= bottom)) {
        png_ball.position.x = hit_point.x;
        png_ball.position.y = hit_point.y;
        playdate->sprite->moveTo(png_ball.sprite, png_ball.position.x, png_ball.position.y);
        collision |= true;
        playdate->sound->sampleplayer->play(png_paddle_hit_sfx, 1, 1.0);
    }

    return collision;
}

// Collision with the top wall
void Png_CollisionWallTop(void)
{
    if (png_ball.speed.y > 0.0) return;

    if (png_ball.position.y > png_ball.collisions.top) return;

    Png_WallHit(png_ball.collisions.top);

    png_ball.speed.y = fabs(png_ball.speed.y);
}

// Collision with the bottom wall
void Png_CollisionWallBottom(void)
{
    if (png_ball.speed.y < 0.0) return;

    if (png_ball.position.y < png_ball.collisions.bottom) return;

    Png_WallHit(png_ball.collisions.bottom);

    png_ball.speed.y = -fabs(png_ball.speed.y);
}

// Collision with the walls (calculated by interpolation)
void Png_WallHit(float hit_line)
{
    Vector2 distance;
    distance.y = fabs(png_ball.position.y - png_ball.last_position.y);
    distance.x = (png_ball.position.x - png_ball.last_position.x);
    Vector2 delta;
    delta.y = fabs(png_ball.last_position.y - hit_line);
    delta.x = ((distance.x * delta.y) / distance.y);
    Vector2 hit_point;
    hit_point.y = hit_line;
    hit_point.x = (png_ball.last_position.x + delta.x);

    png_ball.position.x = hit_point.x;
    png_ball.position.y = hit_point.y;
    playdate->sprite->moveTo(png_ball.sprite, png_ball.position.x, png_ball.position.y);

    playdate->sound->sampleplayer->play(png_ball_hit_sfx, 1, 1.0);
}

// Returns the new bounce angle
float Png_GetNewAngle(PlayerStruct* paddle)
{
    float height = (paddle->height / 2.0);
    float distance = (png_ball.position.y - paddle->position.y);
    float angle = ((distance * BALL_MAX_ANGLE) / height);
    if (fabs(angle) < BALL_MIN_ANGLE) {
        if (distance > 0.0) {
            angle = BALL_MIN_ANGLE;
        } else {
            angle = -BALL_MIN_ANGLE;
        }
    }
    return angle;
}

// Returns the service angle
float Png_GetServiceAngle(PlayerStruct* paddle)
{
    float distance = ((SCR_HEIGHT / 2) - paddle->position.y);
    float max_distance = fabs(paddle->stage_bounds.bottom - (SCR_HEIGHT / 2));
    float angle = ((distance * BALL_MAX_ANGLE) / max_distance);
    if (fabs(angle) < BALL_MIN_ANGLE) {
        if (distance > 0.0) {
            angle = BALL_MIN_ANGLE;
        } else {
            angle = -BALL_MIN_ANGLE;
        }
    }
    return angle;
}

// Resolves the collisions between the ball and a paddle's edges
void Png_PaddleEdgeCollisions(PlayerStruct* paddle)
{
    if (NGN_Collisions_SpriteBox(png_ball.sprite, paddle->sprite)) {
        png_game_data.input_enabled = false;
        if (png_ball.position.y < paddle->position.y) {
            png_ball.speed.y = -fabs(png_ball.speed.y);
            paddle->target_position.y = png_ball.position.y + ((paddle->height / 2) + (png_ball.height / 2) + 2);
        } else {
            png_ball.speed.y = fabs(png_ball.speed.y);
            paddle->target_position.y = png_ball.position.y - ((paddle->height / 2) + (png_ball.height / 2) + 2);
        }
        if (paddle->target_position.y < paddle->stage_bounds.top) paddle->target_position.y = paddle->stage_bounds.top;
        if (paddle->target_position.y > paddle->stage_bounds.bottom) paddle->target_position.y = paddle->stage_bounds.bottom;
        paddle->last_position = paddle->position = paddle->target_position;
        playdate->sprite->moveTo(paddle->sprite, paddle->position.x, paddle->position.y);
    }
}

// AI control of a player
void Png_AiControl(PlayerStruct* paddle)
{
    if (!png_game_data.input_enabled) return;

    float distance_x = fabs(png_ball.position.x - paddle->position.x);
    if (distance_x > png_ai.min_distance) {
        png_ai.timer --;
        if (png_ai.mode_activity) {
            if (png_ai.timer < 0) {
                png_ai.mode_activity = false;
                png_ai.timer = png_ai.colddown_time;
            }
        } else {
            if (png_ai.timer > 0) return;
            png_ai.mode_activity = true;
            png_ai.timer = png_ai.activity_time;
        }
    } else {
        png_ai.mode_activity = true;
        png_ai.timer = png_ai.activity_time;
    }

    float distance_y = (png_ball.position.y - paddle->position.y);
    if (distance_y > PLAYER_SPEED) {
        paddle->target_position.y += PLAYER_SPEED;
    } else if (distance_y < -PLAYER_SPEED) {
        paddle->target_position.y -= PLAYER_SPEED;
    }

    if (paddle->target_position.y < paddle->stage_bounds.top) paddle->target_position.y = paddle->stage_bounds.top;
    if (paddle->target_position.y > paddle->stage_bounds.bottom) paddle->target_position.y = paddle->stage_bounds.bottom;

    float v = ((paddle->target_position.y - paddle->position.y) / PLAYER_SMOOTH);
    if (fabs(v) < PLAYER_SNAP) {
        paddle->position.y = paddle->target_position.y;
    } else {
        paddle->position.y += v;
    }

    playdate->sprite->moveTo(paddle->sprite, paddle->position.x, paddle->position.y);
    paddle->last_position = paddle->position;
}

// AI difficulty level based on the scoreboard handicap
void Png_AiGetDifficultyLevel(void)
{
    int handicap = 0;
    if (png_ai.player_id == PLAYER_ID_LEFT) {
        handicap = (png_game_data.score_right - png_game_data.score_left);
    } else if (png_ai.player_id == PLAYER_ID_RIGHT) {
        handicap = (png_game_data.score_left - png_game_data.score_right);
    }

    if ((handicap >= -3) && (handicap <= 3)) {
        png_ai.difficulty = AI_DIFFICULTY_NORMAL;
        png_ai.activity_time = 20;
        png_ai.colddown_time = 10;
        png_ai.min_distance = 100.0;
    } else if (handicap > 7) {
        png_ai.difficulty = AI_DIFFICULTY_VERY_HARD;
        png_ai.activity_time = 30;
        png_ai.colddown_time = 0;
        png_ai.min_distance = 250.0;
    } else if (handicap > 3) {
        png_ai.difficulty = AI_DIFFICULTY_HARD;
        png_ai.activity_time = 24;
        png_ai.colddown_time = 8;
        png_ai.min_distance = 200.0;
    } else if (handicap < -7) {
        png_ai.difficulty = AI_DIFFICULTY_VERY_EASY;
        png_ai.activity_time = 10;
        png_ai.colddown_time = 20;
        png_ai.min_distance = 50.0;
    } else if (handicap < -3) {
        png_ai.difficulty = AI_DIFFICULTY_EASY;
        png_ai.activity_time = 15;
        png_ai.colddown_time = 15;
        png_ai.min_distance = 75.0;
    }

    png_ai.mode_activity = true;
    png_ai.enabled = true;
    png_ai.timer = png_ai.activity_time;
}

// AI-controlled serve
bool Png_AiService(PlayerStruct* paddle, bool serving)
{
    bool r = false;

    bool up = false, down = false;

    if (serving) {

        switch (png_ai.state) {

            // Decide the wait
            case 0:
                png_ai.timer = 0;
                png_ai.activity_time = ((rand() % 20) + 20);
                png_ai.next_state = 1;
                break;

            // Wait
            case 1:
                png_ai.timer ++;
                if (png_ai.timer < png_ai.activity_time) break;
                png_ai.next_state = 2;
                break;

            // Decide direction and duration
            case 2:
                png_ai.timer = 0;
                png_ai.activity_time = ((rand() % 6) + 4);
                if (((rand() % 8192) % 256) >= 127) {
                    png_ai.direction = true;
                } else {
                    png_ai.direction = false;
                }
                png_ai.next_state = 3;
                break;

            // Move
            case 3:
                if (png_ai.direction) {
                    up = true;
                } else {
                    down = true;
                }
                png_ai.timer ++;
                if (png_ai.timer < png_ai.activity_time) break;
                png_ai.timer = 0;
                png_ai.activity_time = 0;
                png_ai.next_state = png_ai.state = 0;
                r |= true;
                break;
        }

        png_ai.state = png_ai.next_state;

    } else {

        // Human player serves
        float m = ((float)SCR_HEIGHT / 2.0);
        float d1 = (fabs(m - png_ball.position.y) / 2.0);
        float d2 = fabs(m - paddle->position.y);
        if (png_ball.position.y < m) {
            if (paddle->position.y < m) {
                down = true;
            } else if ((d1 - d2) > PLAYER_SPEED) {
                down = true;
            } else if ((d2 - d1) > PLAYER_SPEED) {
                up = true;
            }
        } else {
            if (paddle->position.y > m) {
                up = true;
            } else if ((d1 - d2) > PLAYER_SPEED) {
                up = true;
            } else if ((d2 - d1) > PLAYER_SPEED) {
                down = true;
            }
        }

    }

    if (down) {
        paddle->target_position.y += PLAYER_SPEED;
    } else if (up) {
        paddle->target_position.y -= PLAYER_SPEED;
    }

    if (paddle->target_position.y < paddle->stage_bounds.top) paddle->target_position.y = paddle->stage_bounds.top;
    if (paddle->target_position.y > paddle->stage_bounds.bottom) paddle->target_position.y = paddle->stage_bounds.bottom;

    float v = ((paddle->target_position.y - paddle->position.y) / PLAYER_SMOOTH);
    if (fabs(v) < PLAYER_SNAP) {
        paddle->position.y = paddle->target_position.y;
    } else {
        paddle->position.y += v;
    }

    playdate->sprite->moveTo(paddle->sprite, paddle->position.x, paddle->position.y);
    paddle->last_position = paddle->position;

    return r;
}

// Gameplay state: Service
void Png_StGameService(void)
{
    png_game_data.input_enabled = true;

    bool service = false;
    bool ai_service = false;
    float angle = 0.0;

    // Manual paddle control
    if (png_ai.player_id != PLAYER_ID_LEFT) Png_PaddleLeftUpdate();
    if (png_ai.player_id != PLAYER_ID_RIGHT) Png_PaddleRightUpdate();

    // AI paddle control
    if (png_ai.player_id == PLAYER_ID_LEFT) ai_service |= Png_AiService(&png_paddle_left, (png_game_data.who_serves == PLAYER_ID_LEFT));
    if (png_ai.player_id == PLAYER_ID_RIGHT) ai_service |= Png_AiService(&png_paddle_right, (png_game_data.who_serves == PLAYER_ID_RIGHT));

    switch (png_game_data.who_serves) {
        case PLAYER_ID_NEUTRAL:
            if (ngn_input.button.a.press || ngn_input.button.b.press) {
                switch ((rand() % 4)) {
                    case 0:
                        angle = -BALL_MIN_ANGLE;
                        break;
                    case 1:
                        angle = BALL_MIN_ANGLE;
                        break;
                    case 2:
                        angle = (PI + BALL_MIN_ANGLE);
                        break;
                    case 3:
                        angle = (PI - BALL_MIN_ANGLE);
                        break;
                }
                service |= true;
            }
            break;
        case PLAYER_ID_LEFT:
            png_ball.position.x = (png_paddle_left.position.x + BALL_SERVICE_OFFSET);
            png_ball.position.y = png_paddle_left.position.y;
            if (
                (ngn_input.button.b.press && (png_ai.player_id != PLAYER_ID_LEFT))
                ||
                ((png_ai.player_id == PLAYER_ID_LEFT) && ai_service)
            ) {
                angle = Png_GetServiceAngle(&png_paddle_left);
                service |= true;
            }
            break;
        case PLAYER_ID_RIGHT:
            png_ball.position.x = (png_paddle_right.position.x - BALL_SERVICE_OFFSET);
            png_ball.position.y = png_paddle_right.position.y;
            if (
                (ngn_input.button.a.press && (png_ai.player_id != PLAYER_ID_RIGHT))
                ||
                ((png_ai.player_id == PLAYER_ID_RIGHT) && ai_service)
            ) {
                angle = (PI - Png_GetServiceAngle(&png_paddle_right));
                service |= true;
            }
            break;
    }

    playdate->sprite->moveTo(png_ball.sprite, png_ball.position.x, png_ball.position.y);
    png_ball.last_position = png_ball.position;

    if (!service) return;

    png_ball.velocity = BALL_MIN_SPEED;
    png_ball.speed.x = (cos(angle) * png_ball.velocity);
    png_ball.speed.y = (sin(angle) * png_ball.velocity);

    if (png_ai.player_id != PLAYER_ID_NEUTRAL) Png_AiGetDifficultyLevel();

    png_game_next_state = GAME_STATE_PLAY;
}

// Gameplay state: match play
void Png_StGamePlay(void)
{
    if (png_ai.player_id != PLAYER_ID_LEFT) {
        Png_PaddleLeftUpdate();
    } else {
        Png_AiControl(&png_paddle_left);
    }

    if (png_ai.player_id != PLAYER_ID_RIGHT) {
        Png_PaddleRightUpdate();
    } else {
        Png_AiControl(&png_paddle_right);
    }

    Png_BallUpdate();
}

// Gameplay state: a point has been scored
void Png_StGamePoint(void)
{
    int tens = 0;
    int units = 0;

    switch (png_game_data.who_scored) {
        case PLAYER_ID_LEFT:
            png_game_data.score_left ++;
            tens = (png_game_data.score_left / 10);
            units = (png_game_data.score_left % 10);
            playdate->sprite->setImage(png_score_left_t_spr, png_numbers_img[tens], kBitmapUnflipped);
            playdate->sprite->setImage(png_score_left_u_spr, png_numbers_img[units], kBitmapUnflipped);
            break;
        case PLAYER_ID_RIGHT:
            png_game_data.score_right ++;
            tens = (png_game_data.score_right / 10);
            units = (png_game_data.score_right % 10);
            playdate->sprite->setImage(png_score_right_t_spr, png_numbers_img[tens], kBitmapUnflipped);
            playdate->sprite->setImage(png_score_right_u_spr, png_numbers_img[units], kBitmapUnflipped);
            break;
    }

    playdate->sound->sampleplayer->play(png_game_point_sfx, 1, 1.0);

    png_game_next_state = GAME_STATE_NEXT_SET;
}

// Waits for the next SET
void Png_StGameNextSet(void)
{
    if (playdate->sound->sampleplayer->isPlaying(png_game_point_sfx)) return;

    if (!ngn_input.button.a.press && !ngn_input.button.b.press) return;

    if (png_game_data.score_left >= png_game_data.max_score) {
        playdate->sprite->setVisible(png_left_wins_spr, true);
        playdate->sound->sampleplayer->setSample(png_winner_sfx, png_player_left_wav);
        playdate->sound->sampleplayer->play(png_winner_sfx, 1, 1.0);
        png_game_next_state = GAME_STATE_GAME_OVER;
    } else if (png_game_data.score_right >= png_game_data.max_score) {
        playdate->sprite->setVisible(png_right_wins_spr, true);
        playdate->sound->sampleplayer->setSample(png_winner_sfx, png_player_left_wav);
        playdate->sound->sampleplayer->play(png_winner_sfx, 1, 1.0);
        png_game_next_state = GAME_STATE_GAME_OVER;
    } else {
        png_paddle_left.target_position.y = png_paddle_left.position.y = png_paddle_left.last_position.y = (SCR_HEIGHT / 2);
        png_paddle_right.target_position.y = png_paddle_right.position.y = png_paddle_right.last_position.y = (SCR_HEIGHT / 2);
        playdate->sprite->moveTo(png_paddle_left.sprite, png_paddle_left.position.x, png_paddle_left.position.y);
        playdate->sprite->moveTo(png_paddle_right.sprite, png_paddle_right.position.x, png_paddle_right.position.y);
        png_game_next_state = GAME_STATE_SERVICE;
    }
}

// End of match
void Png_StGameOver(void)
{
    if (playdate->sound->sampleplayer->isPlaying(png_winner_sfx)) return;

    if (!ngn_input.button.a.press && !ngn_input.button.b.press) return;

    Vfx_FadeOutSetup();

    png_next_state = PNG_SCR_FADE_OUT;
}

// Fade-in effect
void Png_StFadeIn(void)
{
    bool r = Vfx_FadeInRun();
    Png_Render();
    Vfx_FadeRender();

    if (r) return;

    png_next_state = PNG_SCR_UPDATE;
}

// Fade-out effect
void Png_StFadeOut(void)
{
    bool r = Vfx_FadeOutRun();
    Vfx_FadeRender();

    if (r) return;

    Vfx_Cls();

    png_next_state = PNG_SCR_EXIT;
}
