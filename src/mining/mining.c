#include "debug.h"
#include "types.h"

#include "mining/mining.h"

#include "constants/buttons.h"
#include "constants/file.h"
#include "constants/graphics.h"
#include "constants/menu.h"
#include "constants/sndseq.h"

#include "field/hblank_system.h"
#include "mining/text_printer.h"

#include "bag.h"
#include "bg_window.h"
#include "brightness.h"
#include "communication_system.h"
#include "field_system.h"
#include "graphics.h"
#include "gx_layers.h"
#include "heap.h"
#include "list_menu_2d.h"
#include "nitro.h"
#include "obj_char_transfer.h"
#include "obj_pltt_transfer.h"
#include "options.h"
#include "overlay.h"
#include "player_data.h"
#include "pokedex.h"
#include "pokepic.h" // Only for NNSG2dPaletteData, which should not be in there.
#include "render_oam.h"
#include "save.h"
#include "screen_fade.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "sprite_resource_manager.h"
#include "sprite_transfer.h"
#include "sprite_util.h"
#include "system.h"
#include "task.h"
#include "text.h"
#include "vram_transfer_manager.h"
#include "window.h"

#define MAX_BURIED_OBJECTS 8
#define MAX_BURIED_ITEMS   4

#define INITIAL_WALL_INTEGRITY 196

#define MINING_GAME_WIDTH  13
#define MINING_GAME_HEIGHT 10

#define MINING_BASE_TILE_SCROLLING_MESSAGE_BOX (512 - SCROLLING_MESSAGE_BOX_TILE_COUNT)
#define MINING_BASE_TILE_MESSAGE_WINDOW        (MINING_BASE_TILE_SCROLLING_MESSAGE_BOX - 73 - MESSAGE_WINDOW_TILE_COUNT)

#define MINING_BASE_TILE_HAMMER_BUTTON_UNPRESSED  18
#define MINING_BASE_TILE_HAMMER_BUTTON_TRANSITION 24
#define MINING_BASE_TILE_HAMMER_BUTTON_PRESSED    30

#define MINING_BASE_TILE_PICKAXE_BUTTON_UNPRESSED  36
#define MINING_BASE_TILE_PICKAXE_BUTTON_TRANSITION 42
#define MINING_BASE_TILE_PICKAXE_BUTTON_PRESSED    48

#define MINING_BASE_TILE_CRACK_ROW_1 11
#define MINING_BASE_TILE_CRACK_ROW_2 65
#define MINING_BASE_TILE_CRACK_ROW_3 119
#define MINING_BASE_TILE_CRACK_ROW_4 173

#define CRACK_START_TILEMAP_INDEX_ROW_1 25
#define CRACK_START_TILEMAP_INDEX_ROW_2 57
#define CRACK_START_TILEMAP_INDEX_ROW_3 89
#define CRACK_START_TILEMAP_INDEX_ROW_4 121

#define ITEM_SHINE_ANIM_FRAME_DELAY 0xFE
#define ITEM_SHINE_ANIM_END         0xFF

#define BUTTON_ROW_GAP_LENGTH 54

#define SIDEBAR_TOUCH_START 2

#define DIRT_TILES_OFFSET 1
#define DIRT_TILES_W      16
#define DIRT_TILES_H      2
#define DIRT_TILES_COUNT  (DIRT_TILES_W * DIRT_TILES_H)

// TODO: Move these defines to their own file(s).
#define HEAP_SIZE_MINING 0x50000
//

enum MiningTextBankEntry {
    MINING_TEXT_ITEM_WAS_OBTAINED = 0,
    MINING_TEXT_WALL_IS_BULGING,
    MINING_TEXT_SOMETHING_PINGED_IN_WALL,
    MINING_TEXT_WALL_COLLAPSED,
    MINING_TEXT_EVERYTHING_DUG_UP,
    MINING_TEXT_BAG_IS_FULL,
    MINING_TEXT_YOU_OBTAINED_SPHERE,
    MINING_TEXT_TUTORIAL,
};

enum MiningButton {
    MINING_BUTTON_HAMMER = 0,
    MINING_BUTTON_PICKAXE,
};

enum MiningAnimation {
    MINING_ANIM_PICKAXE_SWING = 0,
    MINING_ANIM_HAMMER_SWING,
    MINING_ANIM_HIT_ROCK_IMPACT,
    MINING_ANIM_PICKAXE_IMPACT,
    MINING_ANIM_HAMMER_IMPACT,
    MINING_ANIM_ITEM_HIT_SPARKLE,
    MINING_ANIM_HAMMER_BUTTON_PRESSED,
    MINING_ANIM_PICKAXE_BUTTON_PRESSED,
    MINING_ANIM_ITEM_DUG_UP_SPARKLES_1,
    MINING_ANIM_ITEM_DUG_UP_SPARKLES_2,
    MINING_ANIM_ITEM_DUG_UP_SPARKLES_3,
};

enum MiningSprite {
    MINING_SPRITE_TOOL = 0,
    MINING_SPRITE_CRACK_END,
    MINING_SPRITE_BUTTON_PRESS_EFFECT,
    MINING_SPRITE_IMPACT,
    MINING_SPRITE_ITEM_HIT_SPARKLE,
    MINING_SPRITE_ITEM_DUG_UP_SPARKLES_1,
    MINING_SPRITE_ITEM_DUG_UP_SPARKLES_2,
    MINING_SPRITE_ITEM_DUG_UP_SPARKLES_3,
    MINING_SPRITE_COUNT,
};

enum MiningGameState {
    MINING_STATE_FADE_OUT_START = 0,
    MINING_STATE_WAIT_FOR_FADE_OUT_START,
    MINING_STATE_DESTROY_NETWORK_ICON,
    MINING_STATE_INIT_GAME,
    MINING_STATE_INIT_GRAPHICS,
    MINING_STATE_FADE_IN_START,
    MINING_STATE_WAIT_FOR_FADE_IN_START,
    MINING_STATE_WAIT,
    MINING_STATE_PRINT_MESSAGE,
    MINING_STATE_WAIT_2,
    MINING_STATE_PRINT_TUTORIAL,
    MINING_STATE_WAIT_FOR_TUTORIAL,
    MINING_STATE_MAIN,
    MINING_STATE_EVERYTHING_DUG,
    MINING_STATE_WAIT_FOR_TEXT,
    MINING_STATE_PRINT_DUG_UP_ITEM,
    MINING_STATE_PROCESS_DUG_UP_ITEM,
    MINING_STATE_FADE_OUT_END,
    MINING_STATE_FREE,
    MINING_STATE_FADE_IN_END,
    MINING_STATE_END,
    MINING_STATE_COLLAPSE_SHAKE,
    MINING_STATE_COLLAPSE_FADE_OUT,
    MINING_STATE_COLLAPSE_WAIT_FOR_FADE,
    MINING_STATE_CHANGE_BRIGHTNESS,
    MINING_STATE_PRINT_COLLAPSE_MESSAGE,
    MINING_STATE_UNUSED_27,
};

typedef struct MiningButtonRectangle {
    u8 startX;
    u8 startY;
    u8 endX;
    u8 endY;
} MiningButtonRectangle;

typedef struct MiningGameContext {
    int state;
    int timer;
    int itemCount;
    FieldSystem *fieldSystem;
    int soundEffectTimer;
    void *nclrBuffers[MAX_BURIED_ITEMS];
    NNSG2dPaletteData *buriedItemPalettes[MAX_BURIED_ITEMS];
    int itemShineAnimIndices[MAX_BURIED_ITEMS];
    int sizeOfCurrentSphere;
    int textTimer;
    u8 dugUpAllItems;
} MiningGameContext;

typedef struct MiningSpot {
    u16 x;
    u16 z;
    u8 alwaysFF;
    u8 saveDataIndex;
} MiningSpot;

typedef struct MiningObject {
    void *shape;
    u16 oddTIDWeight;
    u16 evenTIDWeight;
    u16 oddTIDNatDexWeight;
    u16 evenTIDNatDexWeight;
    u8 width;
    u8 height;
    u8 itemID;
    u16 spriteNARCIndex;
    u16 paletteNARCIndex;
} MiningObject;

typedef struct BuriedObject {
    MiningObject *miningObject;
    u8 itemID;
    u8 x;
    u8 y;
    u8 unused;
    u8 isDugUp;
} BuriedObject;

// TODO: SDK data.
typedef struct MATHRandContext32 {
    u64 x;
    u64 mul;
    u64 add;
} MATHRandContext32;

typedef struct MiningEnv {
    FieldSystem *fieldSystem;
    void *bgConfig; // BgConfig
    MATHRandContext32 rand;
    void *spriteList; // SpriteList
    G2dRenderer g2DRenderer;
    void *spriteResourceCollection[MAX_SPRITE_RESOURCE_GEN4]; // SpriteResourceCollection
    void *spriteResources[MAX_SPRITE_RESOURCE_GEN4 * 2]; // SpriteResource
    SpriteResourcesHeader resourceData[2];
    void *sprites[MINING_SPRITE_COUNT]; // Sprite
    void *confirmStartMiningMenu; // ListMenu2D
    BuriedObject buriedObjects[MAX_BURIED_OBJECTS];
    SysTask *confirmStartMiningTask;
    SysTask *miningGameTask;
    u8 buriedObjectGrid[MINING_GAME_HEIGHT][MINING_GAME_WIDTH];
    u8 dirtLayers[MINING_GAME_HEIGHT][MINING_GAME_WIDTH];
    MiningTextPrinter *textPrinter;
    int printerID;
    u8 pickaxeSelected;
    u8 sidebarTouchState;
    u8 buttonSelected;
    u8 wallIntegrity;
    u8 shakeTimer;
    s8 screenShakeX;
    s8 screenShakeY;
    u8 spriteResourceIndex;
} MiningEnv;

// Inlines (not really sure where to put these)
static inline u32 MATH_Rand32(MATHRandContext32 *context, u32 max)
{
    context->x = context->mul * context->x + context->add;

    if (max == 0) {
        return (u32)(context->x >> 32);
    } else {
        return (u32)(((context->x >> 32) * max) >> 32);
    }
}

#define HW_CACHE_LINE_SIZE 32

void __attribute__((naked, target("arm"))) DC_FlushRange(UNUSED register const void *startAddr, UNUSED register unsigned long nBytes)
{
    __asm("                           \
        mov r12, #0;                  \
        add r1, r1, r0;               \
        bic r0, r0, #31;              \
    @1:                               \
        mcr p15, 0, r12, c7, c10, 4;  \
        mcr p15, 0, r0, c7, c14, 1;   \
        add r0, r0, #32;              \
        cmp r0, r1;                   \
        blt @1                        \
        bx lr                         \
    ");
}
//

static void Mining_DrawWallCrack(void *bgConfig);
static void Mining_ConfirmStartMiningTask(SysTask *sysTask, UNUSED void *unused);
static void Mining_ProcessStartMiningConfirm(void);
static void Mining_StartGameTask(FieldSystem *fieldSystem);
static void Mining_GenerateGameLayout(void *bgConfig, int unused, MiningGameContext *ctx);
static void Mining_DrawBuriedObjects(int buriedObjectCount, void *bgConfig, UNUSED int unused, MiningGameContext *ctx);
static void Mining_RandomizeDirtLayers(UNUSED void *bgConfig);
static void Mining_DrawDirt(void *bgConfig);
static BOOL Mining_MainGameLoop(MiningGameContext *ctx);
static void Mining_InitButtons(void *bgConfig);
static BOOL Mining_PrintNextDugUpItem(MiningGameContext *ctx);
static BOOL Mining_ProcessNextDugUpItem(MiningGameContext *ctx);
static void Mining_InitSpriteResources(void);
static void Mining_InitSprites(void);
static void Mining_InitCharPlttTransferBuffers(void);
static void Mining_VBlankCallback(void *data);
static void Mining_DrawUncoveredItemShines(MiningGameContext *ctx);
static void Mining_QueueScreenShake(UNUSED void *bgConfig);

enum MiningObjectID {
    MINING_TREASURE_NONE = 0,
    MINING_SMALL_PRISM_SPHERE,
    MINING_SMALL_PALE_SPHERE,
    MINING_SMALL_RED_SPHERE,
    MINING_SMALL_BLUE_SPHERE,
    MINING_SMALL_GREEN_SPHERE,
    MINING_LARGE_PRISM_SPHERE,
    MINING_LARGE_PALE_SPHERE,
    MINING_LARGE_RED_SPHERE,
    MINING_LARGE_BLUE_SPHERE,
    MINING_LARGE_GREEN_SPHERE,
    MINING_SPHERES_MAX,
    MINING_TREASURE_OVAL_STONE = MINING_SPHERES_MAX,
    MINING_TREASURE_ODD_KEYSTONE,
    MINING_TREASURE_SUN_STONE,
    MINING_TREASURE_STAR_PIECE,
    MINING_TREASURE_MOON_STONE,
    MINING_TREASURE_HARD_STONE,
    MINING_TREASURE_THUNDERSTONE,
    MINING_TREASURE_EVERSTONE,
    MINING_TREASURE_FIRE_STONE,
    MINING_TREASURE_WATER_STONE,
    MINING_TREASURE_LEAF_STONE,
    MINING_TREASURE_NUGGET_UNUSED,
    MINING_TREASURE_HELIX_FOSSIL,
    MINING_TREASURE_DOME_FOSSIL,
    MINING_TREASURE_CLAW_FOSSIL,
    MINING_TREASURE_ROOT_FOSSIL,
    MINING_TREASURE_OLD_AMBER,
    MINING_TREASURE_RARE_BONE,
    MINING_TREASURE_REVIVE,
    MINING_TREASURE_MAX_REVIVE,
    MINING_TREASURE_RED_SHARD,
    MINING_TREASURE_BLUE_SHARD,
    MINING_TREASURE_YELLOW_SHARD,
    MINING_TREASURE_GREEN_SHARD,
    MINING_TREASURE_HEART_SCALE,
    MINING_TREASURE_ARMOR_FOSSIL,
    MINING_TREASURE_SKULL_FOSSIL,
    MINING_TREASURE_LIGHT_CLAY,
    MINING_TREASURE_IRON_BALL,
    MINING_TREASURE_ICY_ROCK,
    MINING_TREASURE_SMOOTH_ROCK,
    MINING_TREASURE_HEAT_ROCK,
    MINING_TREASURE_DAMP_ROCK,
    MINING_TREASURE_FLAME_PLATE,
    MINING_TREASURE_SPLASH_PLATE,
    MINING_TREASURE_ZAP_PLATE,
    MINING_TREASURE_MEADOW_PLATE,
    MINING_TREASURE_ICICLE_PLATE,
    MINING_TREASURE_FIST_PLATE,
    MINING_TREASURE_TOXIC_PLATE,
    MINING_TREASURE_EARTH_PLATE,
    MINING_TREASURE_SKY_PLATE,
    MINING_TREASURE_MIND_PLATE,
    MINING_TREASURE_INSECT_PLATE,
    MINING_TREASURE_STONE_PLATE,
    MINING_TREASURE_SPOOKY_PLATE,
    MINING_TREASURE_DRACO_PLATE,
    MINING_TREASURE_DREAD_PLATE,
    MINING_TREASURE_IRON_PLATE,
    MINING_TREASURE_PIXIE_PLATE,
    MINING_TREASURE_MAX,
    MINING_ROCK_1 = MINING_TREASURE_MAX,
    MINING_ROCK_2,
    MINING_ROCK_3,
    MINING_ROCK_4,
    MINING_ROCK_5,
    MINING_ROCK_6,
    MINING_ROCK_7
};

static u16 sMiningItems[] = {
    [MINING_TREASURE_OVAL_STONE] = ITEM_OVAL_STONE,
    [MINING_TREASURE_ODD_KEYSTONE] = ITEM_ODD_KEYSTONE,
    [MINING_TREASURE_SUN_STONE] = ITEM_SUN_STONE,
    [MINING_TREASURE_STAR_PIECE] = ITEM_STAR_PIECE,
    [MINING_TREASURE_MOON_STONE] = ITEM_MOON_STONE,
    [MINING_TREASURE_HARD_STONE] = ITEM_HARD_STONE,
    [MINING_TREASURE_THUNDERSTONE] = ITEM_THUNDER_STONE,
    [MINING_TREASURE_EVERSTONE] = ITEM_EVERSTONE,
    [MINING_TREASURE_FIRE_STONE] = ITEM_FIRE_STONE,
    [MINING_TREASURE_WATER_STONE] = ITEM_WATER_STONE,
    [MINING_TREASURE_LEAF_STONE] = ITEM_LEAF_STONE,
    [MINING_TREASURE_NUGGET_UNUSED] = ITEM_NUGGET,
    [MINING_TREASURE_HELIX_FOSSIL] = ITEM_HELIX_FOSSIL,
    [MINING_TREASURE_DOME_FOSSIL] = ITEM_DOME_FOSSIL,
    [MINING_TREASURE_CLAW_FOSSIL] = ITEM_CLAW_FOSSIL,
    [MINING_TREASURE_ROOT_FOSSIL] = ITEM_ROOT_FOSSIL,
    [MINING_TREASURE_OLD_AMBER] = ITEM_OLD_AMBER,
    [MINING_TREASURE_RARE_BONE] = ITEM_RARE_BONE,
    [MINING_TREASURE_REVIVE] = ITEM_REVIVE,
    [MINING_TREASURE_MAX_REVIVE] = ITEM_MAX_REVIVE,
    [MINING_TREASURE_RED_SHARD] = ITEM_RED_SHARD,
    [MINING_TREASURE_BLUE_SHARD] = ITEM_BLUE_SHARD,
    [MINING_TREASURE_YELLOW_SHARD] = ITEM_YELLOW_SHARD,
    [MINING_TREASURE_GREEN_SHARD] = ITEM_GREEN_SHARD,
    [MINING_TREASURE_HEART_SCALE] = ITEM_HEART_SCALE,
    [MINING_TREASURE_ARMOR_FOSSIL] = ITEM_ARMOR_FOSSIL,
    [MINING_TREASURE_SKULL_FOSSIL] = ITEM_SKULL_FOSSIL,
    [MINING_TREASURE_LIGHT_CLAY] = ITEM_LIGHT_CLAY,
    [MINING_TREASURE_IRON_BALL] = ITEM_IRON_BALL,
    [MINING_TREASURE_ICY_ROCK] = ITEM_ICY_ROCK,
    [MINING_TREASURE_SMOOTH_ROCK] = ITEM_SMOOTH_ROCK,
    [MINING_TREASURE_HEAT_ROCK] = ITEM_HEAT_ROCK,
    [MINING_TREASURE_DAMP_ROCK] = ITEM_DAMP_ROCK,
    [MINING_TREASURE_FLAME_PLATE] = ITEM_FLAME_PLATE,
    [MINING_TREASURE_SPLASH_PLATE] = ITEM_SPLASH_PLATE,
    [MINING_TREASURE_ZAP_PLATE] = ITEM_ZAP_PLATE,
    [MINING_TREASURE_MEADOW_PLATE] = ITEM_MEADOW_PLATE,
    [MINING_TREASURE_ICICLE_PLATE] = ITEM_ICICLE_PLATE,
    [MINING_TREASURE_FIST_PLATE] = ITEM_FIST_PLATE,
    [MINING_TREASURE_TOXIC_PLATE] = ITEM_TOXIC_PLATE,
    [MINING_TREASURE_EARTH_PLATE] = ITEM_EARTH_PLATE,
    [MINING_TREASURE_SKY_PLATE] = ITEM_SKY_PLATE,
    [MINING_TREASURE_MIND_PLATE] = ITEM_MIND_PLATE,
    [MINING_TREASURE_INSECT_PLATE] = ITEM_INSECT_PLATE,
    [MINING_TREASURE_STONE_PLATE] = ITEM_STONE_PLATE,
    [MINING_TREASURE_SPOOKY_PLATE] = ITEM_SPOOKY_PLATE,
    [MINING_TREASURE_DRACO_PLATE] = ITEM_DRACO_PLATE,
    [MINING_TREASURE_DREAD_PLATE] = ITEM_DREAD_PLATE,
    [MINING_TREASURE_IRON_PLATE] = ITEM_IRON_PLATE,
    [MINING_TREASURE_PIXIE_PLATE] = ITEM_PIXIE_PLATE
};

enum MiningAssetIDs {
    red_sphere_NCLR = 0,
    large_red_sphere_NCGR,
    small_red_sphere_NCGR,
    blue_sphere_NCLR,
    large_blue_sphere_NCGR,
    small_blue_sphere_NCGR,
    iron_ball_NCGR,
    iron_ball_NCLR,
    dirt_tiles_NCLR,
    dirt_tiles_NCGR,
    rare_bone_NCGR,
    rare_bone_NCLR,
    rare_bone_90deg_NCGR,
    icy_rock_NCGR,
    icy_rock_NCLR,
    revive_NCLR,
    max_revive_NCGR,
    revive_NCGR,
    hard_stone_NCGR,
    hard_stone_NCLR,
    heart_scale_NCGR,
    heart_scale_NCLR,
    heat_rock_NCGR,
    heat_rock_NCLR,
    fire_stone_NCGR,
    fire_stone_NCLR,
    rock_NCLR,
    rock_horizontal_line_NCGR,
    rock_vertical_line_NCGR,
    rock_square_NCGR,
    rock_T_shape_NCGR,
    rock_T_shape_180deg_NCGR,
    rock_T_shape_270deg_NCGR,
    rock_T_shape_90deg_NCGR,
    rock_z_shape_NCGR,
    rock_z_shape_90deg_NCGR,
    rock_s_shape_NCGR,
    rock_s_shape_90deg_NCGR,
    rock_large_square_NCGR,
    rock_vertical_rectangle_NCGR,
    rock_horizontal_rectangle_NCGR,
    helix_fossil_NCGR,
    helix_fossil_180deg_NCGR,
    helix_fossil_270deg_NCGR,
    helix_fossil_90deg_NCGR,
    thunderstone_NCGR,
    thunderstone_NCLR,
    odd_keystone_NCGR,
    odd_keystone_NCLR,
    fossil_NCLR,
    everstone_NCGR,
    everstone_NCLR,
    old_amber_NCGR,
    old_amber_NCLR,
    old_amber_90deg_NCGR,
    prism_sphere_NCLR,
    large_prism_sphere_NCGR,
    small_prism_sphere_NCGR,
    dome_fossil_NCGR,
    oval_stone_NCGR,
    oval_stone_NCLR,
    green_sphere_NCLR,
    large_green_sphere_NCGR,
    small_green_sphere_NCGR,
    water_stone_NCGR,
    water_stone_NCLR,
    moon_stone_NCGR,
    moon_stone_NCLR,
    moon_stone_90deg_NCGR,
    root_fossil_NCGR,
    root_fossil_180deg_NCGR,
    root_fossil_270deg_NCGR,
    root_fossil_90deg_NCGR,
    light_clay_NCGR,
    light_clay_NCLR,
    blue_shard_NCGR,
    insect_plate_NCLR,
    dread_plate_NCLR,
    draco_plate_NCLR,
    flame_plate_NCLR,
    fist_plate_NCLR,
    green_shard_NCGR,
    spooky_plate_NCLR,
    earth_plate_NCLR,
    icicle_plate_NCLR,
    iron_plate_NCLR,
    plate_NCGR,
    toxic_plate_NCLR,
    red_shard_NCGR,
    meadow_plate_NCLR,
    stone_plate_NCLR,
    sky_plate_NCLR,
    zap_plate_NCLR,
    splash_plate_NCLR,
    mind_plate_NCLR,
    yellow_shard_NCGR,
    leaf_stone_NCGR,
    leaf_stone_NCLR,
    leaf_stone_90deg_NCGR,
    smooth_rock_NCGR,
    smooth_rock_NCLR,
    pale_sphere_NCLR,
    large_pale_sphere_NCGR,
    small_pale_sphere_NCGR,
    star_piece_NCGR,
    star_piece_NCLR,
    sun_stone_NCGR,
    sun_stone_NCLR,
    armor_fossil_NCGR,
    claw_fossil_NCGR,
    claw_fossil_180deg_NCGR,
    claw_fossil_270deg_NCGR,
    claw_fossil_90deg_NCGR,
    damp_rock_NCGR,
    damp_rock_NCLR,
    skull_fossil_NCGR,
    pixie_plate_NCLR, // TODO: Add the actual file
};

enum MiningAnimIDs {
    crack_end_NCLR = 0,
    crack_end_anim_NANR,
    crack_end_cell_NCER,
    crack_end_NCGR,
    animations_anim_NANR,
    animations_cell_NCER,
    animations_NCGR,
    animations_NCLR,
};

enum MiningInterfaceIDs {
    interface_tiles_NCGR = 0,
    interface_tiles_NCLR,
    interface_NSCR,
};

#define text_window_NCLR 52

static MiningEnv *sMiningEnv = NULL;

static u8 sRareBoneShape[6][3] = {
    { 'x', 'x', 'x' },
    { 'o', 'x', 'o' },
    { 'o', 'x', 'o' },
    { 'o', 'x', 'o' },
    { 'o', 'x', 'o' },
    { 'x', 'x', 'x' },
};

static u8 sRareBoneShape90deg[3][6] = {
    { 'x', 'o', 'o', 'o', 'o', 'x' },
    { 'x', 'x', 'x', 'x', 'x', 'x' },
    { 'x', 'o', 'o', 'o', 'o', 'x' },
};

static u8 sRockTShape[2][3] = {
    { 'x', 'x', 'x' },
    { 'o', 'x', 'o' },
};

static u8 sRockTShape90deg[3][2] = {
    { 'o', 'x' },
    { 'x', 'x' },
    { 'o', 'x' },
};

static u8 sRockTShape180deg[2][3] = {
    { 'o', 'x', 'o' },
    { 'x', 'x', 'x' },
};

static u8 sRockTShape270deg[3][2] = {
    { 'x', 'o' },
    { 'x', 'x' },
    { 'x', 'o' },
};

static u8 sRockZShape[2][3] = {
    { 'x', 'x', 'o' },
    { 'o', 'x', 'x' },
};

static u8 sRockZShape90deg[3][2] = {
    { 'o', 'x' },
    { 'x', 'x' },
    { 'x', 'o' },
};

static u8 sRockSShape[2][3] = {
    { 'o', 'x', 'x' },
    { 'x', 'x', 'o' },
};

static u8 sRockSShape90deg[3][2] = {
    { 'x', 'o' },
    { 'x', 'x' },
    { 'o', 'x' },
};

static u8 sHelixFossilShape[4][4] = {
    { 'o', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'o' },
};

static u8 sHelixFossilShape90deg[4][4] = {
    { 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x' },
};

static u8 sThunderstoneShape[3][3] = {
    { 'o', 'x', 'x' },
    { 'x', 'x', 'x' },
    { 'x', 'x', 'o' },
};

static u8 sOldAmberShape[4][4] = {
    { 'o', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'o' },
};

static u8 sOldAmberShape90deg[4][4] = {
    { 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x' },
};

static u8 sDomeFossilShape[4][5] = {
    { 'x', 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x', 'o' },
};

static u8 sWaterStoneShape[3][3] = {
    { 'x', 'x', 'x' },
    { 'x', 'x', 'x' },
    { 'x', 'x', 'o' },
};

static u8 sMoonStoneShape[2][4] = {
    { 'o', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'o' },
};

static u8 sMoonStoneShape90deg[4][2] = {
    { 'x', 'o' },
    { 'x', 'x' },
    { 'x', 'x' },
    { 'o', 'x' },
};

static u8 sClawFossilShape[5][4] = {
    { 'o', 'o', 'x', 'x' },
    { 'o', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'o', 'o' },
};

static u8 sClawFossilShape90deg[4][5] = {
    { 'x', 'x', 'o', 'o', 'o' },
    { 'x', 'x', 'x', 'x', 'o' },
    { 'o', 'x', 'x', 'x', 'x' },
    { 'o', 'o', 'x', 'x', 'x' },
};

static u8 sClawFossilShape180deg[5][4] = {
    { 'o', 'o', 'x', 'x' },
    { 'o', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'o', 'o' },
};

static u8 sClawFossilShape270deg[4][5] = {
    { 'x', 'x', 'x', 'o', 'o' },
    { 'x', 'x', 'x', 'x', 'o' },
    { 'o', 'x', 'x', 'x', 'x' },
    { 'o', 'o', 'o', 'x', 'x' },
};

static u8 sSunStoneShape[3][3] = {
    { 'o', 'x', 'o' },
    { 'x', 'x', 'x' },
    { 'x', 'x', 'x' },
};

static u8 sStarPieceReviveShape[3][3] = {
    { 'o', 'x', 'o' },
    { 'x', 'x', 'x' },
    { 'o', 'x', 'o' },
};

static u8 sLeafStoneShape90deg[3][4] = {
    { 'o', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'o' },
};

static u8 sLeafStoneShape[4][3] = {
    { 'o', 'x', 'o' },
    { 'x', 'x', 'x' },
    { 'x', 'x', 'x' },
    { 'o', 'x', 'o' },
};

static u8 sRootFossilShape[5][5] = {
    { 'x', 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'o', 'x', 'x' },
    { 'o', 'o', 'o', 'x', 'x' },
    { 'o', 'o', 'x', 'x', 'o' },
};

static u8 sRootFossilShape90deg[5][5] = {
    { 'o', 'o', 'x', 'x', 'x' },
    { 'o', 'o', 'x', 'x', 'x' },
    { 'x', 'o', 'o', 'x', 'x' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x', 'o' },
};

static u8 sRootFossilShape180deg[5][5] = {
    { 'o', 'x', 'x', 'o', 'o' },
    { 'x', 'x', 'o', 'o', 'o' },
    { 'x', 'x', 'o', 'x', 'x' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x', 'x' },
};

static u8 sRootFossilShape270deg[5][5] = {
    { 'o', 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'o', 'o', 'x' },
    { 'x', 'x', 'x', 'o', 'o' },
    { 'x', 'x', 'x', 'o', 'o' },
};

static u8 sRedShardShape[3][3] = {
    { 'x', 'x', 'x' },
    { 'x', 'x', 'o' },
    { 'x', 'x', 'x' },
};
static u8 sBlueShardShape[3][3] = {
    { 'x', 'x', 'x' },
    { 'x', 'x', 'x' },
    { 'x', 'x', 'o' },
};
static u8 sYellowShardShape[3][4] = {
    { 'x', 'o', 'x', 'o' },
    { 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
};
static u8 sGreenShardShape[3][4] = {
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'o', 'x' },
};

static u8 sHeartScaleShape[2][2] = {
    { 'x', 'o' },
    { 'x', 'x' },
};

static u8 sArmorFossilShape[4][5] = {
    { 'o', 'x', 'x', 'x', 'o' },
    { 'o', 'x', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'x', 'o' },
};

static u8 sSkullFossilShape[4][4] = {
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'x', 'o' },
};

static u8 sLightClayShape[4][4] = {
    { 'x', 'o', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'o', 'x', 'o', 'x' },
};

static u8 sIcyRockShape[4][4] = {
    { 'o', 'x', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'o', 'o', 'x' },
};

static u8 sHeatRockShape[3][4] = {
    { 'x', 'o', 'x', 'o' },
    { 'x', 'x', 'x', 'x' },
    { 'x', 'x', 'x', 'x' },
};

static u8 sSmoothRockShape[4][4] = {
    { 'o', 'o', 'x', 'o' },
    { 'x', 'x', 'x', 'o' },
    { 'o', 'x', 'x', 'x' },
    { 'o', 'x', 'o', 'o' },
};

static u8 sDampRockShape[3][4] = {
    { 'x', 'x', 'x' },
    { 'x', 'x', 'x' },
    { 'x', 'o', 'x' },
};

static MiningObject sMiningObjects[] = {
    { .itemID = MINING_SMALL_PRISM_SPHERE, .oddTIDWeight = 30, .evenTIDWeight = 22, .oddTIDNatDexWeight = 27, .evenTIDNatDexWeight = 20, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = small_prism_sphere_NCGR, .paletteNARCIndex = prism_sphere_NCLR },
    { .itemID = MINING_SMALL_PALE_SPHERE, .oddTIDWeight = 22, .evenTIDWeight = 30, .oddTIDNatDexWeight = 20, .evenTIDNatDexWeight = 27, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = small_pale_sphere_NCGR, .paletteNARCIndex = pale_sphere_NCLR },
    { .itemID = MINING_SMALL_RED_SPHERE, .oddTIDWeight = 167, .evenTIDWeight = 194, .oddTIDNatDexWeight = 110, .evenTIDNatDexWeight = 164, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = small_red_sphere_NCGR, .paletteNARCIndex = red_sphere_NCLR },
    { .itemID = MINING_SMALL_BLUE_SPHERE, .oddTIDWeight = 194, .evenTIDWeight = 167, .oddTIDNatDexWeight = 150, .evenTIDNatDexWeight = 124, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = small_blue_sphere_NCGR, .paletteNARCIndex = blue_sphere_NCLR },
    { .itemID = MINING_SMALL_GREEN_SPHERE, .oddTIDWeight = 150, .evenTIDWeight = 150, .oddTIDNatDexWeight = 107, .evenTIDNatDexWeight = 107, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = small_green_sphere_NCGR, .paletteNARCIndex = green_sphere_NCLR },
    { .itemID = MINING_LARGE_PRISM_SPHERE, .oddTIDWeight = 15, .evenTIDWeight = 13, .oddTIDNatDexWeight = 13, .evenTIDNatDexWeight = 10, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = large_prism_sphere_NCGR, .paletteNARCIndex = prism_sphere_NCLR },
    { .itemID = MINING_LARGE_PALE_SPHERE, .oddTIDWeight = 13, .evenTIDWeight = 15, .oddTIDNatDexWeight = 10, .evenTIDNatDexWeight = 13, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = large_pale_sphere_NCGR, .paletteNARCIndex = pale_sphere_NCLR },
    { .itemID = MINING_LARGE_RED_SPHERE, .oddTIDWeight = 83, .evenTIDWeight = 96, .oddTIDNatDexWeight = 61, .evenTIDNatDexWeight = 75, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = large_red_sphere_NCGR, .paletteNARCIndex = red_sphere_NCLR },
    { .itemID = MINING_LARGE_BLUE_SPHERE, .oddTIDWeight = 96, .evenTIDWeight = 83, .oddTIDNatDexWeight = 75, .evenTIDNatDexWeight = 61, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = large_blue_sphere_NCGR, .paletteNARCIndex = blue_sphere_NCLR },
    { .itemID = MINING_LARGE_GREEN_SPHERE, .oddTIDWeight = 75, .evenTIDWeight = 75, .oddTIDNatDexWeight = 53, .evenTIDNatDexWeight = 53, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = large_green_sphere_NCGR, .paletteNARCIndex = green_sphere_NCLR },
    { .itemID = MINING_TREASURE_OVAL_STONE, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 0, .evenTIDNatDexWeight = 0, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = oval_stone_NCGR, .paletteNARCIndex = oval_stone_NCLR },
    { .itemID = MINING_TREASURE_ODD_KEYSTONE, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 2, .evenTIDNatDexWeight = 2, .width = 4 * 2, .height = 4 * 2, .shape = NULL, .spriteNARCIndex = odd_keystone_NCGR, .paletteNARCIndex = odd_keystone_NCLR },
    { .itemID = MINING_TREASURE_SUN_STONE, .oddTIDWeight = 4, .evenTIDWeight = 1, .oddTIDNatDexWeight = 15, .evenTIDNatDexWeight = 3, .width = 3 * 2, .height = 3 * 2, .shape = sSunStoneShape, .spriteNARCIndex = sun_stone_NCGR, .paletteNARCIndex = sun_stone_NCLR },
    { .itemID = MINING_TREASURE_STAR_PIECE, .oddTIDWeight = 2, .evenTIDWeight = 2, .oddTIDNatDexWeight = 10, .evenTIDNatDexWeight = 10, .width = 3 * 2, .height = 3 * 2, .shape = sStarPieceReviveShape, .spriteNARCIndex = star_piece_NCGR, .paletteNARCIndex = star_piece_NCLR },
    { .itemID = MINING_TREASURE_MOON_STONE, .oddTIDWeight = 1, .evenTIDWeight = 2, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 8, .width = 4 * 2, .height = 2 * 2, .shape = sMoonStoneShape, .spriteNARCIndex = moon_stone_NCGR, .paletteNARCIndex = moon_stone_NCLR },
    { .itemID = MINING_TREASURE_MOON_STONE, .oddTIDWeight = 1, .evenTIDWeight = 2, .oddTIDNatDexWeight = 2, .evenTIDNatDexWeight = 7, .width = 2 * 2, .height = 4 * 2, .shape = sMoonStoneShape90deg, .spriteNARCIndex = moon_stone_90deg_NCGR, .paletteNARCIndex = moon_stone_NCLR },
    { .itemID = MINING_TREASURE_HARD_STONE, .oddTIDWeight = 4, .evenTIDWeight = 4, .oddTIDNatDexWeight = 20, .evenTIDNatDexWeight = 20, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = hard_stone_NCGR, .paletteNARCIndex = hard_stone_NCLR },
    { .itemID = MINING_TREASURE_THUNDERSTONE, .oddTIDWeight = 4, .evenTIDWeight = 1, .oddTIDNatDexWeight = 30, .evenTIDNatDexWeight = 5, .width = 3 * 2, .height = 3 * 2, .shape = sThunderstoneShape, .spriteNARCIndex = thunderstone_NCGR, .paletteNARCIndex = thunderstone_NCLR },
    { .itemID = MINING_TREASURE_EVERSTONE, .oddTIDWeight = 4, .evenTIDWeight = 4, .oddTIDNatDexWeight = 20, .evenTIDNatDexWeight = 20, .width = 4 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = everstone_NCGR, .paletteNARCIndex = everstone_NCLR },
    { .itemID = MINING_TREASURE_FIRE_STONE, .oddTIDWeight = 4, .evenTIDWeight = 1, .oddTIDNatDexWeight = 30, .evenTIDNatDexWeight = 5, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = fire_stone_NCGR, .paletteNARCIndex = fire_stone_NCLR },
    { .itemID = MINING_TREASURE_WATER_STONE, .oddTIDWeight = 1, .evenTIDWeight = 4, .oddTIDNatDexWeight = 5, .evenTIDNatDexWeight = 30, .width = 3 * 2, .height = 3 * 2, .shape = sWaterStoneShape, .spriteNARCIndex = water_stone_NCGR, .paletteNARCIndex = water_stone_NCLR },
    { .itemID = MINING_TREASURE_LEAF_STONE, .oddTIDWeight = 1, .evenTIDWeight = 2, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 15, .width = 3 * 2, .height = 4 * 2, .shape = sLeafStoneShape, .spriteNARCIndex = leaf_stone_NCGR, .paletteNARCIndex = leaf_stone_NCLR },
    { .itemID = MINING_TREASURE_LEAF_STONE, .oddTIDWeight = 1, .evenTIDWeight = 2, .oddTIDNatDexWeight = 2, .evenTIDNatDexWeight = 15, .width = 4 * 2, .height = 3 * 2, .shape = sLeafStoneShape90deg, .spriteNARCIndex = leaf_stone_90deg_NCGR, .paletteNARCIndex = leaf_stone_NCLR },
    { .itemID = MINING_TREASURE_HELIX_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 4 * 2, .shape = sHelixFossilShape, .spriteNARCIndex = helix_fossil_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_HELIX_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 4 * 2, .shape = sHelixFossilShape90deg, .spriteNARCIndex = helix_fossil_90deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_HELIX_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 4 * 2, .shape = sHelixFossilShape, .spriteNARCIndex = helix_fossil_180deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_HELIX_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 4 * 2, .shape = sHelixFossilShape90deg, .spriteNARCIndex = helix_fossil_270deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_DOME_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 13, .width = 5 * 2, .height = 4 * 2, .shape = sDomeFossilShape, .spriteNARCIndex = dome_fossil_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_CLAW_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 5 * 2, .shape = sClawFossilShape, .spriteNARCIndex = claw_fossil_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_CLAW_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 5 * 2, .height = 4 * 2, .shape = sClawFossilShape90deg, .spriteNARCIndex = claw_fossil_90deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_CLAW_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 5 * 2, .shape = sClawFossilShape180deg, .spriteNARCIndex = claw_fossil_180deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_CLAW_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 1, .width = 5 * 2, .height = 4 * 2, .shape = sClawFossilShape270deg, .spriteNARCIndex = claw_fossil_270deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_ROOT_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 3, .width = 5 * 2, .height = 5 * 2, .shape = sRootFossilShape, .spriteNARCIndex = root_fossil_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_ROOT_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 3, .width = 5 * 2, .height = 5 * 2, .shape = sRootFossilShape90deg, .spriteNARCIndex = root_fossil_90deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_ROOT_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 3, .width = 5 * 2, .height = 5 * 2, .shape = sRootFossilShape180deg, .spriteNARCIndex = root_fossil_180deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_ROOT_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 3, .width = 5 * 2, .height = 5 * 2, .shape = sRootFossilShape270deg, .spriteNARCIndex = root_fossil_270deg_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_OLD_AMBER, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 2, .evenTIDNatDexWeight = 2, .width = 4 * 2, .height = 4 * 2, .shape = sOldAmberShape, .spriteNARCIndex = old_amber_NCGR, .paletteNARCIndex = old_amber_NCLR },
    { .itemID = MINING_TREASURE_OLD_AMBER, .oddTIDWeight = 0, .evenTIDWeight = 0, .oddTIDNatDexWeight = 3, .evenTIDNatDexWeight = 3, .width = 4 * 2, .height = 4 * 2, .shape = sOldAmberShape90deg, .spriteNARCIndex = old_amber_90deg_NCGR, .paletteNARCIndex = old_amber_NCLR },
    { .itemID = MINING_TREASURE_RARE_BONE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 5, .evenTIDNatDexWeight = 5, .width = 3 * 2, .height = 6 * 2, .shape = sRareBoneShape, .spriteNARCIndex = rare_bone_NCGR, .paletteNARCIndex = rare_bone_NCLR },
    { .itemID = MINING_TREASURE_RARE_BONE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 5, .evenTIDNatDexWeight = 5, .width = 6 * 2, .height = 3 * 2, .shape = sRareBoneShape90deg, .spriteNARCIndex = rare_bone_90deg_NCGR, .paletteNARCIndex = rare_bone_NCLR },
    { .itemID = MINING_TREASURE_REVIVE, .oddTIDWeight = 8, .evenTIDWeight = 8, .oddTIDNatDexWeight = 10, .evenTIDNatDexWeight = 10, .width = 3 * 2, .height = 3 * 2, .shape = sStarPieceReviveShape, .spriteNARCIndex = revive_NCGR, .paletteNARCIndex = revive_NCLR },
    { .itemID = MINING_TREASURE_MAX_REVIVE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 2, .evenTIDNatDexWeight = 2, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = max_revive_NCGR, .paletteNARCIndex = revive_NCLR },
    { .itemID = MINING_TREASURE_RED_SHARD, .oddTIDWeight = 13, .evenTIDWeight = 13, .oddTIDNatDexWeight = 17, .evenTIDNatDexWeight = 17, .width = 3 * 2, .height = 3 * 2, .shape = sRedShardShape, .spriteNARCIndex = red_shard_NCGR, .paletteNARCIndex = flame_plate_NCLR },
    { .itemID = MINING_TREASURE_BLUE_SHARD, .oddTIDWeight = 13, .evenTIDWeight = 13, .oddTIDNatDexWeight = 17, .evenTIDNatDexWeight = 17, .width = 3 * 2, .height = 3 * 2, .shape = sBlueShardShape, .spriteNARCIndex = blue_shard_NCGR, .paletteNARCIndex = splash_plate_NCLR },
    { .itemID = MINING_TREASURE_YELLOW_SHARD, .oddTIDWeight = 13, .evenTIDWeight = 13, .oddTIDNatDexWeight = 17, .evenTIDNatDexWeight = 17, .width = 4 * 2, .height = 3 * 2, .shape = sYellowShardShape, .spriteNARCIndex = yellow_shard_NCGR, .paletteNARCIndex = zap_plate_NCLR },
    { .itemID = MINING_TREASURE_GREEN_SHARD, .oddTIDWeight = 13, .evenTIDWeight = 13, .oddTIDNatDexWeight = 17, .evenTIDNatDexWeight = 17, .width = 4 * 2, .height = 3 * 2, .shape = sGreenShardShape, .spriteNARCIndex = green_shard_NCGR, .paletteNARCIndex = meadow_plate_NCLR },
    { .itemID = MINING_TREASURE_HEART_SCALE, .oddTIDWeight = 33, .evenTIDWeight = 33, .oddTIDNatDexWeight = 30, .evenTIDNatDexWeight = 30, .width = 2 * 2, .height = 2 * 2, .shape = sHeartScaleShape, .spriteNARCIndex = heart_scale_NCGR, .paletteNARCIndex = heart_scale_NCLR },
    { .itemID = MINING_TREASURE_ARMOR_FOSSIL, .oddTIDWeight = 0, .evenTIDWeight = 25, .oddTIDNatDexWeight = 0, .evenTIDNatDexWeight = 12, .width = 5 * 2, .height = 4 * 2, .shape = sArmorFossilShape, .spriteNARCIndex = armor_fossil_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_SKULL_FOSSIL, .oddTIDWeight = 25, .evenTIDWeight = 0, .oddTIDNatDexWeight = 12, .evenTIDNatDexWeight = 0, .width = 4 * 2, .height = 4 * 2, .shape = sSkullFossilShape, .spriteNARCIndex = skull_fossil_NCGR, .paletteNARCIndex = fossil_NCLR },
    { .itemID = MINING_TREASURE_LIGHT_CLAY, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 5, .evenTIDNatDexWeight = 2, .width = 4 * 2, .height = 4 * 2, .shape = sLightClayShape, .spriteNARCIndex = light_clay_NCGR, .paletteNARCIndex = light_clay_NCLR },
    { .itemID = MINING_TREASURE_IRON_BALL, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 2, .evenTIDNatDexWeight = 5, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = iron_ball_NCGR, .paletteNARCIndex = iron_ball_NCLR },
    { .itemID = MINING_TREASURE_ICY_ROCK, .oddTIDWeight = 2, .evenTIDWeight = 1, .oddTIDNatDexWeight = 11, .evenTIDNatDexWeight = 5, .width = 4 * 2, .height = 4 * 2, .shape = sIcyRockShape, .spriteNARCIndex = icy_rock_NCGR, .paletteNARCIndex = icy_rock_NCLR },
    { .itemID = MINING_TREASURE_SMOOTH_ROCK, .oddTIDWeight = 1, .evenTIDWeight = 2, .oddTIDNatDexWeight = 5, .evenTIDNatDexWeight = 11, .width = 4 * 2, .height = 4 * 2, .shape = sSmoothRockShape, .spriteNARCIndex = smooth_rock_NCGR, .paletteNARCIndex = smooth_rock_NCLR },
    { .itemID = MINING_TREASURE_HEAT_ROCK, .oddTIDWeight = 2, .evenTIDWeight = 1, .oddTIDNatDexWeight = 11, .evenTIDNatDexWeight = 5, .width = 4 * 2, .height = 3 * 2, .shape = sHeatRockShape, .spriteNARCIndex = heat_rock_NCGR, .paletteNARCIndex = heat_rock_NCLR },
    { .itemID = MINING_TREASURE_DAMP_ROCK, .oddTIDWeight = 1, .evenTIDWeight = 2, .oddTIDNatDexWeight = 5, .evenTIDNatDexWeight = 11, .width = 3 * 2, .height = 3 * 2, .shape = sDampRockShape, .spriteNARCIndex = damp_rock_NCGR, .paletteNARCIndex = damp_rock_NCLR },
    { .itemID = MINING_TREASURE_FLAME_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = flame_plate_NCLR },
    { .itemID = MINING_TREASURE_SPLASH_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = splash_plate_NCLR },
    { .itemID = MINING_TREASURE_ZAP_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = zap_plate_NCLR },
    { .itemID = MINING_TREASURE_MEADOW_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = meadow_plate_NCLR },
    { .itemID = MINING_TREASURE_ICICLE_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = icicle_plate_NCLR },
    { .itemID = MINING_TREASURE_FIST_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = fist_plate_NCLR },
    { .itemID = MINING_TREASURE_TOXIC_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = toxic_plate_NCLR },
    { .itemID = MINING_TREASURE_EARTH_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = earth_plate_NCLR },
    { .itemID = MINING_TREASURE_SKY_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = sky_plate_NCLR },
    { .itemID = MINING_TREASURE_MIND_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = mind_plate_NCLR },
    { .itemID = MINING_TREASURE_INSECT_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = insect_plate_NCLR },
    { .itemID = MINING_TREASURE_STONE_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = stone_plate_NCLR },
    { .itemID = MINING_TREASURE_SPOOKY_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = spooky_plate_NCLR },
    { .itemID = MINING_TREASURE_DRACO_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = draco_plate_NCLR },
    { .itemID = MINING_TREASURE_DREAD_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = dread_plate_NCLR },
    { .itemID = MINING_TREASURE_IRON_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = iron_plate_NCLR },
    { .itemID = MINING_TREASURE_PIXIE_PLATE, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = plate_NCGR, .paletteNARCIndex = flame_plate_NCLR }, // pixie_plate_NCLR
    { .itemID = MINING_ROCK_1, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 1 * 2, .shape = NULL, .spriteNARCIndex = rock_horizontal_line_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_1, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 1 * 2, .height = 4 * 2, .shape = NULL, .spriteNARCIndex = rock_vertical_line_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_2, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 2 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = rock_square_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_3, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 3 * 2, .height = 2 * 2, .shape = sRockTShape, .spriteNARCIndex = rock_T_shape_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_3, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 2 * 2, .height = 3 * 2, .shape = sRockTShape90deg, .spriteNARCIndex = rock_T_shape_90deg_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_3, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 3 * 2, .height = 2 * 2, .shape = sRockTShape180deg, .spriteNARCIndex = rock_T_shape_180deg_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_3, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 2 * 2, .height = 3 * 2, .shape = sRockTShape270deg, .spriteNARCIndex = rock_T_shape_270deg_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_4, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 3 * 2, .height = 2 * 2, .shape = sRockZShape, .spriteNARCIndex = rock_z_shape_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_4, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 2 * 2, .height = 3 * 2, .shape = sRockZShape90deg, .spriteNARCIndex = rock_z_shape_90deg_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_5, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 3 * 2, .height = 2 * 2, .shape = sRockSShape, .spriteNARCIndex = rock_s_shape_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_5, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 2 * 2, .height = 3 * 2, .shape = sRockSShape90deg, .spriteNARCIndex = rock_s_shape_90deg_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_6, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 3 * 2, .height = 3 * 2, .shape = NULL, .spriteNARCIndex = rock_large_square_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_7, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 2 * 2, .height = 4 * 2, .shape = NULL, .spriteNARCIndex = rock_vertical_rectangle_NCGR, .paletteNARCIndex = rock_NCLR },
    { .itemID = MINING_ROCK_7, .oddTIDWeight = 1, .evenTIDWeight = 1, .oddTIDNatDexWeight = 1, .evenTIDNatDexWeight = 1, .width = 4 * 2, .height = 2 * 2, .shape = NULL, .spriteNARCIndex = rock_horizontal_rectangle_NCGR, .paletteNARCIndex = rock_NCLR }
};

// TODO: constants/field_base_tiles.h in pokeplatinum.
#define BASE_TILE_SCROLLING_MESSAGE_BOX   (1024 - SCROLLING_MESSAGE_BOX_TILE_COUNT)
#define BASE_TILE_STANDARD_WINDOW_FRAME   (BASE_TILE_SCROLLING_MESSAGE_BOX - (3 * 3)) // STANDARD_WINDOW_TILE_COUNT
#define BASE_TILE_MAP_TRANSITION_DROPDOWN (BASE_TILE_STANDARD_WINDOW_FRAME - (32 * 8)) // MAP_TRANSITION_DROPDOWN_TILE_COUNT
#define BASE_TILE_SIGNPOST                (BASE_TILE_MAP_TRANSITION_DROPDOWN - ((6 * 3) + ((2 * 2) * 3) + (6 * 4))) // SIGNPOST_FRAME_TILE_COUNT + SCROLLING_CURSOR_TILE_COUNT + SIGNPOST_CONTENT_SIZE_TILES
#define BASE_TILE_MESSAGE_WINDOW          (BASE_TILE_SIGNPOST - MESSAGE_WINDOW_TILE_COUNT)
#define BASE_TILE_YES_NO_MENU             (BASE_TILE_MESSAGE_WINDOW - YES_NO_MENU_TILE_COUNT)

static const WindowTemplate sYesNoWindowTemplate = {
    .bgId = BG_LAYER_MAIN_3,
    .left = 25,
    .top = 13,
    .width = YES_NO_MENU_TILE_W,
    .height = YES_NO_MENU_TILE_H,
    .palette = 13,
    .baseTile = BASE_TILE_YES_NO_MENU
};

// Entry point needed due to linker shenanigans.
// .init section guarantees it will be right at the start.
void __attribute__((section(".init"))) Mining_Init(void)
{
#ifdef DEBUG_MINING
    debug_printf("[Mining_Init]:\n");
#endif // DEBUG_MINING
    MiningEnv_Init(Heap_Alloc(HEAPID_MAIN_HEAP, MiningEnv_Size()), gFieldSysPtr);
    Mining_ProcessMiningSpotInteract();
#ifdef DEBUG_MINING
    debug_printf("[Mining_Init] Finished!\n");
#endif // DEBUG_MINING
}

static void Mining_InitGameState(void)
{
#ifdef DEBUG_MINING
    debug_printf("[Mining_InitGameState]:\n");
#endif // DEBUG_MINING
    int i;

    sMiningEnv->pickaxeSelected = TRUE;
    sMiningEnv->sidebarTouchState = 0;
    sMiningEnv->wallIntegrity = INITIAL_WALL_INTEGRITY;

    for (i = 0; i < MAX_BURIED_OBJECTS; i++) {
        sMiningEnv->buriedObjects[i].miningObject = NULL;
        sMiningEnv->buriedObjects[i].isDugUp = FALSE;
    }

    for (i = 0; i < MINING_GAME_WIDTH * MINING_GAME_HEIGHT; i++) {
        sMiningEnv->buriedObjectGrid[i / MINING_GAME_WIDTH][i % MINING_GAME_WIDTH] = 0;
        sMiningEnv->dirtLayers[i / MINING_GAME_WIDTH][i % MINING_GAME_WIDTH] = 2;
    }

#ifdef DEBUG_MINING
    debug_printf("[Mining_InitGameState] Mining game state initialized.\n");
#endif // DEBUG_MINING
}

// Can be handled on lab entrance.
void MiningEnv_Init(void *dest, FieldSystem *fieldSystem)
{
#ifdef DEBUG_MINING
    debug_printf("[MiningEnv_Init]:\n");
#endif // DEBUG_MINING
    if (sMiningEnv) {
        return;
    }

    sMiningEnv = dest;

    memset(sMiningEnv, 0, sizeof(MiningEnv)); // MI_CpuFill8
#ifdef DEBUG_MINING
    debug_printf("[MiningEnv_Init] MiningEnv memset successful.\n");
#endif // DEBUG_MINING
    sub_0203778C(&sMiningEnv->rand); // CommSys_Seed in pokeplatinum.
#ifdef DEBUG_MINING
    debug_printf("[MiningEnv_Init] Random seed set.\n");
#endif // DEBUG_MINING

    sMiningEnv->fieldSystem = fieldSystem;

    Mining_InitGameState();

    // Moved from UndergroundMan_Init since it no longer exists.
    u8 renderDelay = Options_GetTextSpeed(Save_PlayerData_GetOptionsAddr(fieldSystem->savedata));
    debug_printf("[MiningEnv_Init] Text speed set.\n");

    sMiningEnv->textPrinter = MiningTextPrinter_New(TEXT_BANK_MINING, HEAPID_FIELD1, fieldSystem->bg_config, renderDelay, 500);
    debug_printf("[MiningEnv_Init] Text printer initialized.\n");

    debug_printf("[MiningEnv_Init] Before Loading all those graphics, %08X\n", sMiningEnv);
    TalkWinGraphicSet(fieldSystem->bg_config, BG_LAYER_MAIN_3, BASE_TILE_SCROLLING_MESSAGE_BOX, 10, 0, HEAPID_FIELD1);
    ArcUtil_PalSet(ARC_UG_TRAP, text_window_NCLR, 0, PLTT_OFFSET(10), 4 * PALETTE_SIZE_BYTES, HEAPID_FIELD1);
    LoadUserFrameGfx1(fieldSystem->bg_config, BG_LAYER_MAIN_3, BASE_TILE_STANDARD_WINDOW_FRAME, 11, 0, HEAPID_FIELD1); // STANDARD_WINDOW_UNDERGROUND

    sMiningEnv->printerID = -1;
#ifdef DEBUG_MINING
    debug_printf("[MiningEnv_Init] Finished!\n");
#endif // DEBUG_MINING
}

int MiningEnv_Size(void)
{
    return sizeof(MiningEnv);
}

// Can be handled on lab exit.
void MiningEnv_Free(void)
{
    if (sMiningEnv) {
        if (sMiningEnv->confirmStartMiningTask) {
            DestroySysTask(sMiningEnv->confirmStartMiningTask);
            sMiningEnv->confirmStartMiningTask = NULL;
            MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);

            if (sMiningEnv->confirmStartMiningMenu) {
                Clear2dMenuWindowAndDelete(sMiningEnv->confirmStartMiningMenu, HEAPID_FIELD1);
            }

            FieldSystem_ResumeProcessing();
        }

        MiningTextPrinter_Free(sMiningEnv->textPrinter);

        sys_FreeMemoryEz(sMiningEnv);
        sMiningEnv = NULL;
    }

    // Where am i unloading OVERLAY_MINING??
    // Am I allowed to do that here??
    UnloadOverlayByID(OVERLAY_MINING);
}

void Mining_ProcessMiningSpotInteract(void)
{
#ifdef DEBUG_MINING
    debug_printf("[Mining_ProcessMiningSpotInteract]:\n");
#endif // DEBUG_MINING
    sMiningEnv->printerID = MiningTextPrinter_PrintText(sMiningEnv->textPrinter, MINING_TEXT_WALL_IS_BULGING, FALSE, NULL);
    sMiningEnv->confirmStartMiningTask = CreateSysTask(Mining_ConfirmStartMiningTask, sMiningEnv, 0);

    FieldSystem_PauseProcessing();
#ifdef DEBUG_MINING
    debug_printf("[Mining_ProcessMiningSpotInteract] Finished!\n");
#endif // DEBUG_MINING
}

static void Mining_ConfirmStartMiningTask(SysTask *sysTask, UNUSED void *unused)
{
    if (sMiningEnv->printerID != -1) {
        if (!TextPrinterCheckActive(sMiningEnv->printerID)) {
#ifdef DEBUG_MINING
            debug_printf("[Mining_ConfirmStartMiningTask]:\n");
#endif // DEBUG_MINING
            sMiningEnv->confirmStartMiningMenu = Std_CreateYesNoMenu(sMiningEnv->fieldSystem->bg_config, &sYesNoWindowTemplate, BASE_TILE_STANDARD_WINDOW_FRAME, 11, HEAPID_FIELD1);
            sMiningEnv->printerID = -1;
#ifdef DEBUG_MINING
            debug_printf("[Mining_ConfirmStartMiningTask] Created YesNoMenu. Waiting on answer...\n");
#endif // DEBUG_MINING
        }
    } else {
        int input = Handle2dMenuInput_DeleteOnFinish(sMiningEnv->confirmStartMiningMenu, HEAPID_FIELD1);

        u8 confirmResult;
        if (input == LIST_NOTHING_CHOSEN) {
            return;
        } else if (input == MENU_YES) {
            confirmResult = TRUE;
        } else {
            confirmResult = FALSE;
            FieldSystem_ResumeProcessing();
        }

#ifdef DEBUG_MINING
        debug_printf("[Mining_ConfirmStartMiningTask] Answer chosen.\n");
#endif // DEBUG_MINING

        if (confirmResult) {
            Mining_ProcessStartMiningConfirm();
        }

        sMiningEnv->confirmStartMiningMenu = NULL;

        MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);
        DestroySysTask(sysTask);

        sMiningEnv->confirmStartMiningTask = NULL;

        if (!confirmResult) {
            MiningEnv_Free(); // This can be moved to lab exit if necessary.
        }
    }
}

static void Mining_ProcessStartMiningConfirm()
{
#ifdef DEBUG_MINING
    debug_printf("[Mining_ProcessStartMiningConfirm]:\n");
#endif // DEBUG_MINING
    FieldSystem_PauseProcessing();
    Mining_StartGameTask(sMiningEnv->fieldSystem);
#ifdef DEBUG_MINING
    debug_printf("[Mining_ProcessStartMiningConfirm] Start Mining processed.\n");
#endif // DEBUG_MINING
}

static void Mining_InitBackgrounds(void *bgConfig)
{
    GXBanks banks = {
        0x1, // GX_VRAM_BG_128_A
        0, // GX_VRAM_BGEXTPLTT_NONE
        0x80, // GX_VRAM_SUB_BG_32_H
        0, // GX_VRAM_SUB_BGEXTPLTT_NONE
        0x10, // GX_VRAM_OBJ_64_E
        0, // GX_VRAM_OBJEXTPLTT_NONE
        0x100, // GX_VRAM_SUB_OBJ_16_I
        0, // GX_VRAM_SUB_OBJEXTPLTT_NONE
        (0x2 | 0x4), // GX_VRAM_TEX_01_BC
        (0x20 | 0x40) // GX_VRAM_TEXPLTT_01_FG
    };

    GfGfx_SetBanks(&banks);

    GraphicsModes graphicsModes = {
        .dispMode = 1, // GX_DISPMODE_GRAPHICS
        .bgMode = 0, // GX_BGMODE_0
        .subMode = 0, // GX_BGMODE_0
        ._2d3dMode = 0 // GX_BG0_AS_2D
    };

    SetBothScreensModesAndDisable(&graphicsModes);

    BgTemplate main0Template = {
        .x = 0,
        .y = 0,
        .bufferSize = 0x1000,
        .baseTile = 0,
        .size = BG_SCREEN_SIZE_512x256,
        .colorMode = 0, // GX_BG_COLORMODE_16
        .screenBase = 24, // GX_BG_SCRBASE_0xc000
        .charBase = 1, // GX_BG_CHARBASE_0x04000
        .bgExtPltt = 0, // GX_BG_EXTPLTT_01
        .priority = 0,
        .areaOver = 0,
        .mosaic = FALSE,
    };

    InitBgFromTemplate(bgConfig, BG_LAYER_MAIN_0, &main0Template, 0); // BG_TYPE_STATIC
    BG_ClearCharDataRange(BG_LAYER_MAIN_0, TILE_SIZE_4BPP, 0, HEAP_ID_MINING);
    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_0);

    BgTemplate main1Template = {
        .x = 0,
        .y = 0,
        .bufferSize = 0x1000,
        .baseTile = 0,
        .size = BG_SCREEN_SIZE_512x256,
        .colorMode = 0, // GX_BG_COLORMODE_16
        .screenBase = 26, // GX_BG_SCRBASE_0xd000
        .charBase = 1, // GX_BG_CHARBASE_0x04000
        .bgExtPltt = 0, // GX_BG_EXTPLTT_01
        .priority = 1,
        .areaOver = 0,
        .mosaic = FALSE,
    };

    InitBgFromTemplate(bgConfig, BG_LAYER_MAIN_1, &main1Template, 0); // BG_TYPE_STATIC
    BG_ClearCharDataRange(BG_LAYER_MAIN_1, TILE_SIZE_4BPP, 0, HEAP_ID_MINING);
    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_1);

    BgTemplate main2Template = {
        .x = 0,
        .y = 0,
        .bufferSize = 0x1000,
        .baseTile = 0,
        .size = BG_SCREEN_SIZE_512x256,
        .colorMode = 0, // GX_BG_COLORMODE_16
        .screenBase = 28, // GX_BG_SCRBASE_0xe000
        .charBase = 2, // GX_BG_CHARBASE_0x08000
        .bgExtPltt = 1, // GX_BG_EXTPLTT_23
        .priority = 2,
        .areaOver = 0,
        .mosaic = FALSE,
    };

    InitBgFromTemplate(bgConfig, BG_LAYER_MAIN_2, &main2Template, 0); // BG_TYPE_STATIC
    BG_ClearCharDataRange(BG_LAYER_MAIN_2, TILE_SIZE_4BPP, 0, HEAP_ID_MINING);
    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_2);

    BgTemplate main3Template = {
        .x = 0,
        .y = 0,
        .bufferSize = 0x800,
        .baseTile = 0,
        .size = BG_SCREEN_SIZE_256x256,
        .colorMode = 0, // GX_BG_COLORMODE_16
        .screenBase = 31, // GX_BG_SCRBASE_0xf800
        .charBase = 0, // GX_BG_CHARBASE_0x00000
        .bgExtPltt = 1, // GX_BG_EXTPLTT_23
        .priority = 3,
        .areaOver = 0,
        .mosaic = FALSE,
    };

    InitBgFromTemplate(bgConfig, BG_LAYER_MAIN_3, &main3Template, 0); // BG_TYPE_STATIC
    BG_ClearCharDataRange(BG_LAYER_MAIN_3, TILE_SIZE_4BPP, 0, HEAP_ID_MINING);
    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_3);

    BG_ClearCharDataRange(BG_LAYER_SUB_0, TILE_SIZE_4BPP, 0, HEAP_ID_MINING);
    BG_ClearCharDataRange(BG_LAYER_MAIN_0, TILE_SIZE_4BPP, 0, HEAP_ID_MINING);
}

static void Mining_PlayHitAnimationsAndSoundEffects(int x, int y, BOOL pickaxeSelected, BOOL hitRock, BOOL foundItem)
{
    VecFx32 position;

    if (pickaxeSelected) {
        Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_TOOL], MINING_ANIM_PICKAXE_SWING);
    } else {
        Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_TOOL], MINING_ANIM_HAMMER_SWING);
    }

    if (hitRock) {
        Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_IMPACT], MINING_ANIM_HIT_ROCK_IMPACT);
        PlaySE(SEQ_SE_DP_UG_004);
    } else if (pickaxeSelected) {
        Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_IMPACT], MINING_ANIM_PICKAXE_IMPACT);
        PlaySE(SEQ_SE_DP_UG_002);
    } else {
        Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_IMPACT], MINING_ANIM_HAMMER_IMPACT);
        PlaySE(SEQ_SE_DP_UG_003);
    }

    Sprite_SetAnimActiveFlag(sMiningEnv->sprites[MINING_SPRITE_TOOL], TRUE);
    Sprite_SetAnimActiveFlag(sMiningEnv->sprites[MINING_SPRITE_IMPACT], TRUE);

    position.x = 0x1000 * (x + 8); // FX32_ONE
    position.y = 0x1000 * (y + 8); // FX32_ONE

    Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_TOOL], &position);
    Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_IMPACT], &position);

    if (foundItem) {
        Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_ITEM_HIT_SPARKLE], MINING_ANIM_ITEM_HIT_SPARKLE);
        Sprite_SetAnimActiveFlag(sMiningEnv->sprites[MINING_SPRITE_ITEM_HIT_SPARKLE], TRUE);
        Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_ITEM_HIT_SPARKLE], &position);
    }
}

static void Mining_InitGame(MiningGameContext *ctx)
{
#ifdef DEBUG_MINING
    debug_printf("[Mining_InitGame]:\n");
#endif
    Sound_SetSceneAndPlayBGM(58, SEQ_NONE, 0); // SOUND_SCENE_SUB_58 - Hopefully this is still the right scene in HGSS...
#ifdef DEBUG_MINING
    debug_printf("[Mining_InitGame] Sound scene and BGM set.\n");
#endif
    Mining_InitGameState();

    GfGfx_EngineATogglePlanes((1 << 0), FALSE); // GX_PLANEMASK_BG0
    GfGfx_EngineATogglePlanes((1 << 1), FALSE); // GX_PLANEMASK_BG1
    GfGfx_EngineATogglePlanes((1 << 2), FALSE); // GX_PLANEMASK_BG2
    GfGfx_EngineATogglePlanes((1 << 3), FALSE); // GX_PLANEMASK_BG3
    Heap_Create(HEAPID_MAIN_HEAP, HEAP_ID_MINING, HEAP_SIZE_MINING);

    void *bgConfig = BgConfig_Alloc(HEAP_ID_MINING);
    sMiningEnv->bgConfig = bgConfig;

    Main_SetVBlankIntrCB(Mining_VBlankCallback, bgConfig);

    MiningTextPrinter_SetBackground(sMiningEnv->textPrinter, bgConfig, MINING_BASE_TILE_SCROLLING_MESSAGE_BOX, MINING_BASE_TILE_MESSAGE_WINDOW);
    Mining_InitBackgrounds(bgConfig);

    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_0);
    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_1);
    BgClearTilemapBufferAndCommit(bgConfig, BG_LAYER_MAIN_2);
    TalkWinGraphicSet(bgConfig, BG_LAYER_MAIN_3, MINING_BASE_TILE_SCROLLING_MESSAGE_BOX, 10, 0, HEAP_ID_MINING);

    void *narc = NARC_New(ARC_UG_MINING_INTERFACE, HEAP_ID_MINING);
    GfGfxLoader_GXLoadPalFromOpenNarc(narc, interface_tiles_NCLR, 0, 0, PALETTE_SIZE_BYTES * 3, HEAP_ID_MINING); // PAL_LOAD_MAIN_BG

    int size = GfGfxLoader_LoadCharDataFromOpenNarc(narc, interface_tiles_NCGR, bgConfig, BG_LAYER_MAIN_0, 0, 0, FALSE, HEAP_ID_MINING);
    GfGfxLoader_LoadScrnDataFromOpenNarc(narc, interface_NSCR, bgConfig, BG_LAYER_MAIN_0, 0, 0, FALSE, HEAP_ID_MINING);
    NARC_Delete(narc);

    ArcUtil_PalSet(ARC_UG_TRAP, text_window_NCLR, 0, PLTT_OFFSET(10), PALETTE_SIZE_BYTES * 4, HEAP_ID_MINING); // PAL_LOAD_MAIN_BG
    Mining_GenerateGameLayout(bgConfig, size, ctx);
}

static void Mining_InitGraphics(void)
{
    Mining_InitButtons(sMiningEnv->bgConfig);
    BgCommitTilemapBufferToVram(sMiningEnv->bgConfig, BG_LAYER_MAIN_1);

    Mining_RandomizeDirtLayers(sMiningEnv->bgConfig);
    GfGfxLoader_LoadCharData(ARC_UG_MINING_ITEMS, dirt_tiles_NCGR, sMiningEnv->bgConfig, BG_LAYER_MAIN_2, DIRT_TILES_OFFSET, 0, FALSE, HEAP_ID_MINING);

    Mining_DrawDirt(sMiningEnv->bgConfig);

    SetBgPriority(BG_LAYER_MAIN_0, 3);
    SetBgPriority(BG_LAYER_MAIN_1, 2);
    SetBgPriority(BG_LAYER_MAIN_2, 1);
    SetBgPriority(BG_LAYER_MAIN_3, 0);

    Mining_InitSpriteResources();
    Mining_InitSprites();
    Mining_DrawWallCrack(sMiningEnv->bgConfig);
}

static void Mining_FreeGameResources(MiningGameContext *ctx)
{
    FreeBgTilemapBuffer(sMiningEnv->bgConfig, BG_LAYER_MAIN_0);
    FreeBgTilemapBuffer(sMiningEnv->bgConfig, BG_LAYER_MAIN_1);
    FreeBgTilemapBuffer(sMiningEnv->bgConfig, BG_LAYER_MAIN_2);
    FreeBgTilemapBuffer(sMiningEnv->bgConfig, BG_LAYER_MAIN_3);
    SpriteTransfer_DeleteCharTransferTask(sMiningEnv->spriteResources[SPRITE_RESOURCE_CHAR]);
    SpriteTransfer_DeleteCharTransferTask(sMiningEnv->spriteResources[SPRITE_RESOURCE_CHAR + MAX_SPRITE_RESOURCE_GEN4]);
    SpriteTransfer_DeletePlttTransferTask(sMiningEnv->spriteResources[SPRITE_RESOURCE_PLTT]);
    SpriteTransfer_DeletePlttTransferTask(sMiningEnv->spriteResources[SPRITE_RESOURCE_PLTT + MAX_SPRITE_RESOURCE_GEN4]);

    for (int resourceType = SPRITE_RESOURCE_CHAR; resourceType < MAX_SPRITE_RESOURCE_GEN4; resourceType++) {
        Destroy2DGfxResObjMan(sMiningEnv->spriteResourceCollection[resourceType]);
    }

    for (int i = 0; i < MAX_BURIED_ITEMS; i++) {
        if (ctx->nclrBuffers[i] != NULL) {
            sys_FreeMemoryEz(ctx->nclrBuffers[i]);
            ctx->nclrBuffers[i] = NULL;
        }
    }

    SpriteList_Delete(sMiningEnv->spriteList);
    OamManager_Free();

    ObjCharTransfer_Destroy();
    ObjPlttTransfer_Destroy();

    Main_SetVBlankIntrCB(NULL, NULL);
    sys_FreeMemoryEz(sMiningEnv->bgConfig);

    sMiningEnv->bgConfig = NULL;

    Heap_Destroy(HEAP_ID_MINING);
    MiningTextPrinter_SetBackground(sMiningEnv->textPrinter, sMiningEnv->fieldSystem->bg_config, BASE_TILE_SCROLLING_MESSAGE_BOX, MINING_TEXT_BASE_TILE_MESSAGE_WINDOW);
}

static void Mining_GameTask(SysTask *sysTask, void *data)
{
    MiningGameContext *ctx = data;
    FieldSystem *fieldSystem = ctx->fieldSystem;

    switch (ctx->state) {
    case MINING_STATE_FADE_OUT_START:
#ifdef DEBUG_MINING
        debug_printf("[Mining_StartGameTask]:\n[Mining_StartGameTask] Fade out started.\n");
#endif
        BeginNormalPaletteFade(FADE_SUB_THEN_MAIN, FADE_TYPE_CIRCLE_OUT, FADE_TYPE_CAMERA_SHUTTER_CLOSE, RGB_BLACK, 6, 1, HEAPID_FIELD1);
        ctx->state++;
        break;
    case MINING_STATE_WAIT_FOR_FADE_OUT_START:
        if (IsPaletteFadeFinished()) {
#ifdef DEBUG_MINING
            debug_printf("[Mining_StartGameTask] Fade out finished.\n");
#endif
            FieldSystem_FlagNotRunningFieldMap(fieldSystem);
            ctx->state++;
        }
        break;
    case MINING_STATE_DESTROY_NETWORK_ICON:
        if (!FieldSystem_HasParentProcess(fieldSystem)) { // TODO: THIS LINE IS KILL
#ifdef DEBUG_MINING
            debug_printf("[Mining_StartGameTask] FieldMap stopped.\n");
#endif
            ctx->state++;
        }
        break;
    case MINING_STATE_INIT_GAME:
#ifdef DEBUG_MINING
        debug_printf("[Mining_StartGameTask] Initializing game...\n");
#endif
        Mining_InitGame(ctx);
        ctx->state++;
        break;
    case MINING_STATE_INIT_GRAPHICS:
        Mining_InitGraphics();
        ctx->state++;
        break;
    case MINING_STATE_FADE_IN_START:
        BeginNormalPaletteFade(FADE_MAIN_ONLY, FADE_TYPE_CIRCLE_IN, FADE_TYPE_CIRCLE_IN, RGB_BLACK, 6, 1, HEAP_ID_MINING);
        GfGfx_EngineATogglePlanes((1 << 0), TRUE); // GX_PLANEMASK_BG0
        GfGfx_EngineATogglePlanes((1 << 1), TRUE); // GX_PLANEMASK_BG1
        GfGfx_EngineATogglePlanes((1 << 2), TRUE); // GX_PLANEMASK_BG2
        GfGfx_EngineATogglePlanes((1 << 3), TRUE); // GX_PLANEMASK_BG3
        ctx->state++;
        break;
    case MINING_STATE_WAIT_FOR_FADE_IN_START:
        if (IsPaletteFadeFinished()) {
            ctx->timer = 0;
            // PlaySE(SEQ_SE_PL_UG_006); // TODO: This sound doesn't seem to exist in HGSS, may need to be reimported.
            ctx->state = MINING_STATE_WAIT;
        }
        break;
    case MINING_STATE_WAIT:
        ctx->timer++;

        if (ctx->timer > 20) {
            ctx->state = MINING_STATE_PRINT_MESSAGE;
        }
        break;
    case MINING_STATE_PRINT_MESSAGE:
        MiningTextPrinter_SetSingleDigitNumber(sMiningEnv->textPrinter, 0, ctx->itemCount);
        sMiningEnv->printerID = MiningTextPrinter_PrintTextInstant(sMiningEnv->textPrinter, MINING_TEXT_SOMETHING_PINGED_IN_WALL, FALSE, NULL);
        ctx->timer = 0;
        ctx->state++;
        break;
    case MINING_STATE_WAIT_2:
        ctx->timer++;

        if (ctx->timer > 80) {
            // Underground *underground = SaveData_GetUnderground(FieldSystem_GetSaveData(sMiningEnv->fieldSystem));

            MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);

            /*if (Underground_HasPlayerNeverMined(underground)) {
                ctx->state++;
            } else {*/
            ctx->state = MINING_STATE_MAIN;
            //}
        }
        break;
    case MINING_STATE_PRINT_TUTORIAL:
        sMiningEnv->printerID = MiningTextPrinter_PrintText(sMiningEnv->textPrinter, MINING_TEXT_TUTORIAL, FALSE, NULL);
        ctx->timer = 0;
        ctx->state++;
        break;
    case MINING_STATE_WAIT_FOR_TUTORIAL:
        if (!TextPrinterCheckActive(sMiningEnv->printerID)) {
            if (gSystem.touchNew || (gSystem.newKeys & PAD_BUTTON_A)) {
                MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);
                ctx->state++;
            }
        }
        break;
    case MINING_STATE_MAIN:
        Mining_MainGameLoop(ctx);
        Mining_QueueScreenShake(sMiningEnv->bgConfig);
        Mining_DrawUncoveredItemShines(ctx);
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);
        break;
    case MINING_STATE_EVERYTHING_DUG:
        Mining_DrawUncoveredItemShines(ctx);
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);

        ctx->timer--;

        if (ctx->timer == 0) {
            sMiningEnv->printerID = MiningTextPrinter_PrintText(sMiningEnv->textPrinter, MINING_TEXT_EVERYTHING_DUG_UP, FALSE, NULL);
            PlaySE(SEQ_SE_DP_PIRORIRO2);
            ctx->textTimer = 60;
            ctx->state = MINING_STATE_WAIT_FOR_TEXT;
        }
        break;
    case MINING_STATE_WAIT_FOR_TEXT:
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);

        if (!TextPrinterCheckActive(sMiningEnv->printerID)) {
            ctx->textTimer--;

            if (gSystem.touchNew || (gSystem.newKeys & PAD_BUTTON_A) || ctx->textTimer == 0) {
                MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);
                ctx->state = MINING_STATE_PRINT_DUG_UP_ITEM;
            }
        }
        break;
    case MINING_STATE_PRINT_DUG_UP_ITEM:
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);

        if (Mining_PrintNextDugUpItem(ctx)) {
            ctx->state = MINING_STATE_PROCESS_DUG_UP_ITEM;
            ctx->textTimer = 60;
        } else {
            ctx->state = MINING_STATE_FADE_OUT_END;
        }
        break;
    case MINING_STATE_PROCESS_DUG_UP_ITEM:
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);

        if (!TextPrinterCheckActive(sMiningEnv->printerID)) {
            ctx->textTimer--;

            if (gSystem.touchNew || (gSystem.newKeys & PAD_BUTTON_A) || ctx->textTimer == 0) {
                if (Mining_ProcessNextDugUpItem(ctx)) {
                    ctx->textTimer = 60;
                    ctx->state = MINING_STATE_WAIT_FOR_TEXT;
                } else {
                    ctx->state = MINING_STATE_PRINT_DUG_UP_ITEM;
                }
            }
        }
        break;
    case MINING_STATE_FADE_OUT_END:
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);
        MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);
        BeginNormalPaletteFade(FADE_MAIN_ONLY, FADE_TYPE_CIRCLE_OUT, FADE_TYPE_CIRCLE_OUT, RGB_BLACK, 6, 1, HEAP_ID_MINING);
        ctx->state++;
        break;
    case MINING_STATE_FREE:
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);

        if (IsPaletteFadeFinished()) {
            Mining_FreeGameResources(ctx);
            FieldSystem_LoadFieldOverlay(fieldSystem);
            ctx->state++;
        }
        break;
    case MINING_STATE_FADE_IN_END:
        if (FieldSystem_IsRunningFieldOverlay(fieldSystem)) {
            FieldSystem_PauseProcessing();
            HBlankSystem_Stop(ctx->fieldSystem->unk4->hBlankSystem);
            BeginNormalPaletteFade(FADE_MAIN_THEN_SUB, FADE_TYPE_CIRCLE_IN, FADE_TYPE_CAMERA_SHUTTER_OPEN, RGB_BLACK, 6, 1, HEAPID_FIELD1);
            ctx->state++;
            break;
        }
        break;
    case MINING_STATE_END:
        SetMasterBrightnessNeutral(0); // PM_LCD_TOP

        if (IsPaletteFadeFinished()) {
            HBlankSystem_Stop(ctx->fieldSystem->unk4->hBlankSystem);
            HBlankSystem_Start(ctx->fieldSystem->unk4->hBlankSystem);

            ArcUtil_PalSet(ARC_UG_TRAP, text_window_NCLR, 0, PLTT_OFFSET(10), PALETTE_SIZE_BYTES * 4, HEAPID_FIELD1); // PAL_LOAD_MAIN_BG
            LoadUserFrameGfx1(ctx->fieldSystem->bg_config, BG_LAYER_MAIN_3, BASE_TILE_STANDARD_WINDOW_FRAME, 11, 0, HEAPID_FIELD1); // STANDARD_WINDOW_UNDERGROUND

            FieldSystem_ResumeProcessing();

            sMiningEnv->miningGameTask = NULL;

            sys_FreeMemoryEz(ctx);
            DestroySysTask(sysTask);

            MiningEnv_Free(); // This can be moved to lab exit if necessary.
        }
        break;
    case MINING_STATE_COLLAPSE_SHAKE:
        sMiningEnv->shakeTimer = 1;
        ctx->timer--;

        if (ctx->timer == 0) {
            sMiningEnv->shakeTimer = 100;
            ctx->state = MINING_STATE_COLLAPSE_FADE_OUT;
        }

        Mining_QueueScreenShake(sMiningEnv->bgConfig);
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);
        break;
    case MINING_STATE_COLLAPSE_FADE_OUT:
        SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);
        BeginNormalPaletteFade(FADE_MAIN_ONLY, FADE_TYPE_DOWNWARD_OUT, FADE_TYPE_DOWNWARD_OUT, RGB_BLACK, 15, 1, HEAP_ID_MINING);
        PlaySE(SEQ_SE_DP_UG_001);
        ctx->state = MINING_STATE_COLLAPSE_WAIT_FOR_FADE;
        break;
    case MINING_STATE_COLLAPSE_WAIT_FOR_FADE:
        if (IsPaletteFadeFinished()) {
            for (int i = 0; i < MINING_SPRITE_COUNT; i++) {
                Sprite_SetDrawFlag(sMiningEnv->sprites[i], FALSE);
            }

            ctx->state = MINING_STATE_CHANGE_BRIGHTNESS;
        } else {
            SpriteList_RenderAndAnimateSprites(sMiningEnv->spriteList);
        }

        break;
    case MINING_STATE_CHANGE_BRIGHTNESS:
        StartBrightnessTransition(1, -16, -16, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, (1 << 0)); // BRIGHTNESS_MAIN_SCREEN
        ctx->state = MINING_STATE_PRINT_COLLAPSE_MESSAGE;
        break;
    case MINING_STATE_PRINT_COLLAPSE_MESSAGE:
        ResetVisibleHardwareWindows(0); // PM_LCD_TOP
        SetMasterBrightnessNeutral(0); // PM_LCD_TOP
        sMiningEnv->printerID = MiningTextPrinter_PrintText(sMiningEnv->textPrinter, MINING_TEXT_WALL_COLLAPSED, FALSE, NULL);
        ctx->textTimer = 60;
        ctx->state = MINING_STATE_WAIT_FOR_TEXT;
        break;
    case MINING_STATE_UNUSED_27:
        if (!TextPrinterCheckActive(sMiningEnv->printerID)) {
            ctx->textTimer--;

            if (gSystem.touchNew || (gSystem.newKeys & PAD_BUTTON_A) || ctx->textTimer == 0) {
                MiningTextPrinter_EraseMessageBoxWindow(sMiningEnv->textPrinter);
                ctx->state = MINING_STATE_FREE;
            }
        }
        break;
    }
}

static void Mining_StartGameTask(FieldSystem *fieldSystem)
{
#ifdef DEBUG_MINING
    debug_printf("[Mining_StartGameTask]:\n");
#endif
    MiningGameContext *ctx = sys_AllocMemoryLo(HEAPID_WORLD, sizeof(MiningGameContext));
#ifdef DEBUG_MINING
    debug_printf("[Mining_StartGameTask] MiningGameContext allocated to heap successfully.\n");
#endif

    memset(ctx, 0, sizeof(MiningGameContext)); // MI_CpuFill8
#ifdef DEBUG_MINING
    debug_printf("[Mining_StartGameTask] MiningGameContext memset successful.\n");
#endif
    ctx->fieldSystem = fieldSystem;

    HBlankSystem_Stop(fieldSystem->unk4->hBlankSystem);
#ifdef DEBUG_MINING
    debug_printf("[Mining_StartGameTask] HBlankSystem stopped.\n");
#endif

    sMiningEnv->miningGameTask = CreateSysTask(Mining_GameTask, ctx, 100);
#ifdef DEBUG_MINING
    debug_printf("[Mining_StartGameTask] SysTask created.\n");
#endif
}

static BOOL Mining_IsBuriedObjectSlotAvailable(void)
{
    for (int i = 0; i < MAX_BURIED_OBJECTS; i++) {
        if (sMiningEnv->buriedObjects[i].miningObject == NULL) {
            return TRUE;
        }
    }

    return FALSE;
}

static int Mining_AddBuriedObject(int index, int x, int y)
{
    for (int i = 0; i < MAX_BURIED_OBJECTS; i++) {
        if (sMiningEnv->buriedObjects[i].miningObject == NULL) {
            sMiningEnv->buriedObjects[i].miningObject = &sMiningObjects[index];
            sMiningEnv->buriedObjects[i].itemID = sMiningObjects[index].itemID;
            sMiningEnv->buriedObjects[i].x = x;
            sMiningEnv->buriedObjects[i].y = y;
            sMiningEnv->buriedObjects[i].isDugUp = FALSE;

            return i + 1;
        }
    }

    // Should be unreachable.
    return 0;
}

static BOOL Mining_AreCoordinatesWithinObjectShape(MiningObject *object, int x, int y)
{
    u8 *shape = object->shape;
    int column, row, entriesPerRow;

    if (shape == NULL) {
        return TRUE;
    }

    row = y / 2;
    column = x / 2;
    entriesPerRow = object->width / 2;

    if (shape[row * entriesPerRow + column] == 'o') {
        return FALSE;
    }

    return TRUE;
}

static BOOL Mining_TryPlaceObject(int index, int x, int y)
{
    int i, j;

    if (!Mining_IsBuriedObjectSlotAvailable()) {
        return FALSE;
    }

    int endX = sMiningObjects[index].width / 2 + x;
    int endY = sMiningObjects[index].height / 2 + y;

    if (endX > MINING_GAME_WIDTH) {
        return FALSE;
    }

    if (endY > MINING_GAME_HEIGHT) {
        return FALSE;
    }

    for (i = x; i < endX; i++) {
        for (j = y; j < endY; j++) {
            if (Mining_AreCoordinatesWithinObjectShape(&sMiningObjects[index], (i - x) * 2, (j - y) * 2)) {
                if (sMiningEnv->buriedObjectGrid[j][i] != 0) {
                    return FALSE;
                }
            }
        }
    }

    int buriedIndex = Mining_AddBuriedObject(index, x, y);

    for (i = x; i < endX; i++) {
        for (j = y; j < endY; j++) {
            if (Mining_AreCoordinatesWithinObjectShape(&sMiningObjects[index], (i - x) * 2, (j - y) * 2)) {
                sMiningEnv->buriedObjectGrid[j][i] = buriedIndex;
            }
        }
    }

    return TRUE;
}

static int Mining_GetWeightOfItem(MiningObject *item)
{
    SaveData *saveData = FieldSystem_GetSaveData(sMiningEnv->fieldSystem);
    BOOL isTrainerIDOdd = PlayerProfile_GetTrainerID(Sav2_PlayerData_GetProfileAddr(saveData)) % 2;
    BOOL isNationalDexObtained = Pokedex_GetNatDexFlag(SaveData_GetDexPtr(saveData));
    int weight = 0;

    if (isNationalDexObtained) {
        if (isTrainerIDOdd) {
            weight += item->oddTIDNatDexWeight;
        } else {
            weight += item->evenTIDNatDexWeight;
        }
    } else {
        if (isTrainerIDOdd) {
            weight += item->oddTIDWeight;
        } else {
            weight += item->evenTIDWeight;
        }
    }

    return weight;
}

static int Mining_GetTotalItemWeight(void)
{
    int totalWeight = 0;

    for (int i = 0; i < (int)NELEMS(sMiningObjects); i++) {
        if (sMiningObjects[i].itemID == MINING_TREASURE_MAX) {
            break;
        }

        totalWeight += Mining_GetWeightOfItem(&sMiningObjects[i]);
    }

    return totalWeight;
}

static int Mining_PickItem(int randNum)
{
    int counter = randNum;

    for (int i = 0; i < (int)NELEMS(sMiningObjects); i++) {
        if (sMiningObjects[i].itemID == MINING_TREASURE_MAX) {
            break;
        }

        counter -= Mining_GetWeightOfItem(&sMiningObjects[i]);

        if (counter < 0) {
            return i;
        }
    }

    // Should be unreachable.
    return 0;
}

static int Mining_GetTotalTypesOfRocks(void)
{
    int total = 0;

    for (int i = 0; i < (int)NELEMS(sMiningObjects); i++) {
        if (sMiningObjects[i].itemID >= MINING_ROCK_1) {
            total++;
        }
    }

    return total;
}

static void Mining_GenerateGameLayout(void *bgConfig, int unused, MiningGameContext *ctx)
{
    // Underground *underground = SaveData_GetUnderground(FieldSystem_GetSaveData(sMiningEnv->fieldSystem));
    int objectsPlaced;
    int totalWeight = Mining_GetTotalItemWeight();
    int i;
    int j = 0;
    int typesOfRocks = Mining_GetTotalTypesOfRocks();
    int selectedPlates[MAX_BURIED_ITEMS];

    ctx->itemCount = MATH_Rand32(&sMiningEnv->rand, MAX_BURIED_ITEMS - 1) + 2; // TODO: rand

    /*if (Underground_HasPlayerNeverMined(underground)) {
        ctx->itemCount = 3;
    }*/

    for (objectsPlaced = 0; objectsPlaced < ctx->itemCount;) {
        int randNum = MATH_Rand32(&sMiningEnv->rand, totalWeight);
        int index = Mining_PickItem(randNum);
        int itemID = sMiningObjects[index].itemID;

        /*if (!Underground_HasPlateNeverBeenMined(underground, sMiningObjects[index].itemID)) {
            continue;
        }*/

        if (MINING_TREASURE_FLAME_PLATE <= itemID && itemID <= MINING_TREASURE_PIXIE_PLATE) {
            BOOL isPlateSelectedTwice = FALSE;

            selectedPlates[objectsPlaced] = itemID;

            for (i = 0; i < objectsPlaced; i++) {
                if (selectedPlates[i] == itemID) {
                    isPlateSelectedTwice = TRUE;
                }
            }

            if (isPlateSelectedTwice) {
                continue;
            }
        } else {
            selectedPlates[objectsPlaced] = MINING_TREASURE_RARE_BONE;
        }

        int x = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_WIDTH);
        int y = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_HEIGHT);

        if (Mining_TryPlaceObject(index, x, y)) {
            objectsPlaced++;
        }
    }

    // if (!Underground_HasPlayerNeverMined(underground)) {
    for (j = 0; j < 100; j++) {
        int index = MATH_Rand32(&sMiningEnv->rand, typesOfRocks);
        index += NELEMS(sMiningObjects) - typesOfRocks;
        int x = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_WIDTH);
        int y = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_HEIGHT);

        if (Mining_TryPlaceObject(index, x, y)) {
            objectsPlaced++;
        }

        // unreachable, objectsPlaced can never exceed 8
        if (objectsPlaced > 12) {
            break;
        }
    }
    // }

    Mining_DrawBuriedObjects(objectsPlaced, bgConfig, unused, ctx);
}

static int Mining_DrawBuriedObject(int index, void *bgConfig, int baseTile, MiningGameContext *ctx)
{
    BuriedObject *buriedObject = &sMiningEnv->buriedObjects[index];
    u16 *tilemapBuffer = GetBgTilemapBuffer(bgConfig, BG_LAYER_MAIN_1);
    int startX = buriedObject->x * 2;
    int startY = buriedObject->y * 2;
    int endX = startX + buriedObject->miningObject->width;
    int endY = startY + buriedObject->miningObject->height;
    int y, x;
    int tileOffset = baseTile;
    u32 size;
    int palIndex = index;

    void *narc = NARC_New(ARC_UG_MINING_ITEMS, HEAP_ID_MINING);

    if (index >= ctx->itemCount) {
        palIndex = MAX_BURIED_ITEMS;
    }

    if (index >= ctx->itemCount) {
        GfGfxLoader_GXLoadPalFromOpenNarc(narc, buriedObject->miningObject->paletteNARCIndex, 0, PLTT_OFFSET(palIndex + 3), PALETTE_SIZE_BYTES, HEAP_ID_MINING); // PAL_LOAD_MAIN_BG
    } else {
        ctx->nclrBuffers[index] = GfGfxLoader_GetPlttDataFromOpenNarc(narc, buriedObject->miningObject->paletteNARCIndex, &ctx->buriedItemPalettes[index], HEAP_ID_MINING);
        DC_FlushRange(ctx->buriedItemPalettes[index]->pRawData, PALETTE_SIZE_BYTES);
        GX_LoadBGPltt(ctx->buriedItemPalettes[index]->pRawData, PLTT_OFFSET(palIndex + 3), PALETTE_SIZE_BYTES);
    }

    size = GfGfxLoader_LoadCharDataFromOpenNarc(narc, buriedObject->miningObject->spriteNARCIndex, bgConfig, BG_LAYER_MAIN_1, tileOffset, 0, FALSE, HEAP_ID_MINING);
    NARC_Delete(narc);

    for (y = startY; y < endY; y++) {
        for (x = startX; x < endX; x++) {
            tileOffset++;

            if (!Mining_AreCoordinatesWithinObjectShape(buriedObject->miningObject, x - startX, y - startY)) {
                continue;
            }

            int tilemapIndex = (y + 4) * SCREEN_WIDTH_TILES + x;
            tilemapBuffer[tilemapIndex] = (palIndex + 3) * TILEMAP_PALETTE_SHIFT(1) + tileOffset - 1;
        }
    }

    return size;
}

static u8 sItemShineAnimSequence[] = {
    PLTT_OFFSET(1),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(2),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(1),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(0),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(1),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(2),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(1),
    ITEM_SHINE_ANIM_FRAME_DELAY,
    PLTT_OFFSET(0),
    ITEM_SHINE_ANIM_END
};

static void Mining_DrawUncoveredItemShines(MiningGameContext *ctx)
{
    for (int i = 0; i < MAX_BURIED_ITEMS; i++) {
        if (ctx->itemShineAnimIndices[i] == 1) {
            PlaySE(SEQ_SE_DP_KIRAKIRA4);

            for (int j = 0; j < 3; j++) {
                int x = MATH_Rand32(&sMiningEnv->rand, sMiningEnv->buriedObjects[i].miningObject->width * 8);
                int y = MATH_Rand32(&sMiningEnv->rand, sMiningEnv->buriedObjects[i].miningObject->height * 8);
                x += sMiningEnv->buriedObjects[i].x * 2 * TILE_WIDTH_PIXELS;
                y += sMiningEnv->buriedObjects[i].y * 2 * TILE_WIDTH_PIXELS;
                y += 4 * TILE_HEIGHT_PIXELS;

                VecFx32 position;
                position.x = 0x1000 * x; // FX32_ONE
                position.y = 0x1000 * y; // FX32_ONE

                Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_ITEM_DUG_UP_SPARKLES_1 + j], MINING_ANIM_ITEM_DUG_UP_SPARKLES_1 + j);
                Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_ITEM_DUG_UP_SPARKLES_1 + j], &position);
            }
        }
    }

    for (int i = 0; i < MAX_BURIED_ITEMS; i++) {
        if (ctx->itemShineAnimIndices[i]) {
            u16 *rawPlttData = ctx->buriedItemPalettes[i]->pRawData;
            u8 palIndex = sItemShineAnimSequence[ctx->itemShineAnimIndices[i] - 1];

            if (palIndex == ITEM_SHINE_ANIM_END) {
                ctx->itemShineAnimIndices[i] = 0;
                continue;
            }

            ctx->itemShineAnimIndices[i]++;

            if (palIndex == ITEM_SHINE_ANIM_FRAME_DELAY) {
                continue;
            }

            GX_LoadBGPltt(&rawPlttData[palIndex], PLTT_OFFSET(i + 3), PALETTE_SIZE_BYTES);
        }
    }
}

static void Mining_DrawBuriedObjects(int buriedObjectCount, void *bgConfig, UNUSED int unused, MiningGameContext *ctx)
{
    int i;
    int baseTile = 512 + 72 + DIRT_TILES_COUNT + DIRT_TILES_OFFSET;

    for (i = 0; i < buriedObjectCount; i++) {
        u32 size = Mining_DrawBuriedObject(i, bgConfig, baseTile, ctx);
        baseTile += size / TILE_SIZE_4BPP;
    }
}

static void Mining_RandomizeDirtLayers(UNUSED void *bgConfig)
{
    // Despite this declaration working in pokeplatinum, we have to avoid using it for the dirt maps below.
    const u8 dirtLayer4MapLength = 8;
    const u8 dirtLayer6MapLength = 5;

    u8 dirtLayer4Map[8][8] = {
        { 0, 0, 4, 4, 4, 4, 0, 0 },
        { 0, 4, 4, 4, 4, 4, 4, 0 },
        { 4, 4, 4, 4, 4, 4, 0, 0 },
        { 4, 4, 4, 4, 4, 4, 0, 0 },
        { 4, 4, 4, 4, 4, 4, 0, 0 },
        { 4, 4, 4, 4, 4, 4, 0, 0 },
        { 0, 4, 4, 4, 4, 4, 4, 0 },
        { 0, 0, 4, 4, 4, 4, 0, 0 }
    };

    u8 dirtLayer6Map[5][5] = {
        { 0, 6, 6, 6, 0 },
        { 6, 6, 6, 6, 6 },
        { 6, 6, 6, 6, 6 },
        { 6, 6, 6, 6, 6 },
        { 0, 6, 6, 6, 0 }
    };

    int x, y, startX, startY, i;
    BOOL canAddLayers = TRUE;

    for (i = 0; i < 10; i++) {
        startX = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_WIDTH + dirtLayer4MapLength) - dirtLayer4MapLength;
        startY = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_HEIGHT + dirtLayer4MapLength) - dirtLayer6MapLength;

        for (y = startY; y < startY + dirtLayer4MapLength; y++) {
            if (y >= MINING_GAME_HEIGHT || y < 0) {
                continue;
            }

            for (x = startX; x < startX + dirtLayer4MapLength; x++) {
                if (x >= MINING_GAME_WIDTH || x < 0) {
                    continue;
                }

                if (dirtLayer4Map[y - startY][x - startX] == 0) {
                    continue;
                }

                sMiningEnv->dirtLayers[y][x] = dirtLayer4Map[y - startY][x - startX];
            }
        }
    }

    for (i = 0; i < 15; i++) {
        startX = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_WIDTH + dirtLayer6MapLength) - dirtLayer6MapLength;
        startY = MATH_Rand32(&sMiningEnv->rand, MINING_GAME_HEIGHT + dirtLayer6MapLength) - dirtLayer6MapLength;
        canAddLayers = TRUE;

        for (y = startY; y < startY + dirtLayer6MapLength; y++) {
            if (y >= MINING_GAME_HEIGHT || y < 0) {
                continue;
            }

            for (x = startX; x < startX + dirtLayer6MapLength; x++) {
                if (x >= MINING_GAME_WIDTH || x < 0) {
                    continue;
                }

                if (dirtLayer4Map[y - startY][x - startX] == 0) {
                    continue;
                }

                if (sMiningEnv->dirtLayers[y][x] < 4) {
                    canAddLayers = FALSE;
                    break;
                }
            }

            if (!canAddLayers) {
                break;
            }
        }

        if (!canAddLayers) {
            continue;
        }

        for (y = startY; y < startY + dirtLayer6MapLength; y++) {
            if (y >= MINING_GAME_HEIGHT || y < 0) {
                continue;
            }

            for (x = startX; x < startX + dirtLayer6MapLength; x++) {
                if (x >= MINING_GAME_WIDTH || x < 0) {
                    continue;
                }

                if (dirtLayer6Map[y - startY][x - startX] == 0) {
                    continue;
                }

                sMiningEnv->dirtLayers[y][x] = dirtLayer6Map[y - startY][x - startX];
            }
        }
    }
}

static void Mining_DrawDirt(void *bgConfig)
{
    static u8 dirtLayer0Tiles[] = { 14, 15, 30, 31 };
    static u8 dirtLayer1Tiles[] = { 10, 11, 26, 27 };
    static u8 dirtLayer2Tiles[] = { 8, 9, 24, 25 };
    static u8 dirtLayer3Tiles[] = { 6, 7, 22, 23 };
    static u8 dirtLayer4Tiles[] = { 4, 5, 20, 21 };
    static u8 dirtLayer5Tiles[] = { 2, 3, 18, 19 };
    static u8 dirtLayer6Tiles[] = { 0, 1, 16, 17 };
    static u8 *dirtTiles[] = { dirtLayer0Tiles, dirtLayer1Tiles, dirtLayer2Tiles, dirtLayer3Tiles, dirtLayer4Tiles, dirtLayer5Tiles, dirtLayer6Tiles };
    u16 *tilemapBuffer = GetBgTilemapBuffer(bgConfig, BG_LAYER_MAIN_2);
    int y, x;

    for (y = 0; y < MINING_GAME_HEIGHT; y++) {
        for (x = 0; x < MINING_GAME_WIDTH; x++) {
            u8 *tiles = dirtTiles[sMiningEnv->dirtLayers[y][x]];

            int tileMapIndex = x * 2 + (y * 2 + 4) * SCREEN_WIDTH_TILES;
            tilemapBuffer[tileMapIndex] = tiles[0] + TILEMAP_PALETTE_SHIFT(2) + 1;
            tilemapBuffer[tileMapIndex + 1] = tiles[1] + TILEMAP_PALETTE_SHIFT(2) + 1;
            tilemapBuffer[tileMapIndex + SCREEN_WIDTH_TILES] = tiles[2] + TILEMAP_PALETTE_SHIFT(2) + 1;
            tilemapBuffer[tileMapIndex + SCREEN_WIDTH_TILES + 1] = tiles[3] + TILEMAP_PALETTE_SHIFT(2) + 1;
        }
    }

    BgCommitTilemapBufferToVram(bgConfig, BG_LAYER_MAIN_2);
}

static BOOL Mining_IsItemAtCoordinates(int x, int y)
{
    int index = sMiningEnv->buriedObjectGrid[y][x];

    if (index == 0) {
        return FALSE;
    }

    int itemID = sMiningEnv->buriedObjects[index - 1].itemID;

    if (itemID != MINING_TREASURE_NONE && itemID < MINING_TREASURE_MAX) {
        return TRUE;
    }

    return FALSE;
}

static BOOL Mining_IsRockAtCoordinates(int x, int y)
{
    int index = sMiningEnv->buriedObjectGrid[y][x];

    if (index == 0) {
        return FALSE;
    }

    if (sMiningEnv->buriedObjects[index - 1].itemID >= MINING_ROCK_1) {
        return TRUE;
    }

    return FALSE;
}

static void Mining_RemoveDirt(int touchX, int touchY, BOOL pickaxeSelected, MiningGameContext *ctx)
{
    static s8 diagonalXModifiers[] = { 1, -1, -1, 1 };
    static s8 diagonalYModifiers[] = { 1, -1, 1, -1 };
    static s8 adjacentXModifiers[] = { 0, 0, -1, 1 };
    static s8 adjacentYModifiers[] = { 1, -1, 0, 0 };
    int i;
    BOOL hitRock = FALSE, foundItem = FALSE;

    int x = touchX / (TILE_WIDTH_PIXELS * 2);
    int y = touchY / (TILE_HEIGHT_PIXELS * 2) - 2;

    if (x < 0 || x >= MINING_GAME_WIDTH || y < 0 || y >= MINING_GAME_HEIGHT) {
        return;
    }

    if (sMiningEnv->dirtLayers[y][x] != 0) {
        sMiningEnv->dirtLayers[y][x] -= 1;
    }

    if (sMiningEnv->dirtLayers[y][x] != 0) {
        sMiningEnv->dirtLayers[y][x] -= 1;
    }

    if (Mining_IsRockAtCoordinates(x, y) && (sMiningEnv->dirtLayers[y][x] == 0)) {
        hitRock = TRUE;
    }

    if (Mining_IsItemAtCoordinates(x, y) && (sMiningEnv->dirtLayers[y][x] == 0)) {
        foundItem = TRUE;
        ctx->soundEffectTimer = 15;
    }

    Mining_PlayHitAnimationsAndSoundEffects(x * TILE_WIDTH_PIXELS * 2, (y + 2) * TILE_HEIGHT_PIXELS * 2, pickaxeSelected, hitRock, foundItem);

    if (hitRock) {
        return;
    }

    if (!pickaxeSelected) {
        for (i = 0; i < 4; i++) {
            int diagonalY = y + diagonalYModifiers[i];
            int diagonalX = x + diagonalXModifiers[i];

            if (0 <= diagonalY && diagonalY < MINING_GAME_HEIGHT) {
                if (0 <= diagonalX && diagonalX < MINING_GAME_WIDTH) {
                    if (sMiningEnv->dirtLayers[diagonalY][diagonalX] != 0) {
                        sMiningEnv->dirtLayers[diagonalY][diagonalX] -= 1;
                    }
                }
            }
        }
    }

    for (i = 0; i < 4; i++) {
        int adjacentY = y + adjacentYModifiers[i];
        int adjacentX = x + adjacentXModifiers[i];

        if (0 <= adjacentY && adjacentY < MINING_GAME_HEIGHT) {
            if (0 <= adjacentX && adjacentX < MINING_GAME_WIDTH) {
                if (sMiningEnv->dirtLayers[adjacentY][adjacentX] != 0) {
                    sMiningEnv->dirtLayers[adjacentY][adjacentX] -= 1;
                }

                if (!pickaxeSelected) {
                    if (sMiningEnv->dirtLayers[adjacentY][adjacentX] != 0) {
                        sMiningEnv->dirtLayers[adjacentY][adjacentX] -= 1;
                    }
                }
            }
        }
    }
}

static void Mining_DrawButton(u16 *tilemapBuffer, MiningButtonRectangle *rect, int baseTile, int rowGapLength)
{
    int y, x;
    int tileRow;

    for (y = rect->startY, tileRow = 0; y < rect->endY; y++, tileRow++) {
        int tile = rowGapLength * tileRow + baseTile;

        for (x = rect->startX; x < rect->endX; x++) {
            int tilemapIndex = y * SCREEN_WIDTH_TILES + x;
            tilemapBuffer[tilemapIndex] = (tilemapBuffer[tilemapIndex] & 0xFC00) + tile;
            tile++;
        }
    }
}

static MiningButtonRectangle sHammerButtonRectangle = {
    .startX = 26,
    .startY = 6,
    .endX = 32,
    .endY = 14
};

static MiningButtonRectangle sPickaxeButtonRectangle = {
    .startX = 26,
    .startY = 15,
    .endX = 32,
    .endY = 23
};

/*static MiningButtonRectangle unused = {
    .startX = 26,
    .startY = 0,
    .endX = 32,
    .endY = 4
};*/

static void Mining_InitButtons(void *bgConfig)
{
    sMiningEnv->buttonSelected = MINING_BUTTON_PICKAXE;
    sMiningEnv->pickaxeSelected = TRUE;

    u16 *tilemapBuffer = GetBgTilemapBuffer(bgConfig, BG_LAYER_MAIN_1);
    Mining_DrawButton(tilemapBuffer, &sPickaxeButtonRectangle, MINING_BASE_TILE_PICKAXE_BUTTON_PRESSED, BUTTON_ROW_GAP_LENGTH);
}

static void Mining_ButtonTouchCheck(void *bgConfig, int touchX, int touchY, int sidebarTouchState)
{
    if (sidebarTouchState < SIDEBAR_TOUCH_START) {
        return;
    }

    if (sidebarTouchState == SIDEBAR_TOUCH_START) {
        if (26 * TILE_WIDTH_PIXELS + 6 < touchX && touchX < 31 * TILE_WIDTH_PIXELS + 4) {
            if (5 * TILE_HEIGHT_PIXELS + 3 < touchY && touchY < 13 * TILE_HEIGHT_PIXELS + 6) {
                sMiningEnv->buttonSelected = MINING_BUTTON_HAMMER;
                sMiningEnv->pickaxeSelected = FALSE;
            } else if (14 * TILE_HEIGHT_PIXELS + 2 < touchY && touchY < 21 * TILE_HEIGHT_PIXELS + 6) {
                sMiningEnv->buttonSelected = MINING_BUTTON_PICKAXE;
                sMiningEnv->pickaxeSelected = TRUE;
            } else {
                return;
            }
        } else {
            return;
        }
    }

    u16 *tileMapBuffer = GetBgTilemapBuffer(bgConfig, BG_LAYER_MAIN_1);

    VecFx32 position;

    switch (sMiningEnv->buttonSelected) {
    case MINING_BUTTON_HAMMER:
        if (sidebarTouchState == SIDEBAR_TOUCH_START) {
            Mining_DrawButton(tileMapBuffer, &sHammerButtonRectangle, MINING_BASE_TILE_HAMMER_BUTTON_TRANSITION, BUTTON_ROW_GAP_LENGTH);
            Mining_DrawButton(tileMapBuffer, &sPickaxeButtonRectangle, MINING_BASE_TILE_PICKAXE_BUTTON_UNPRESSED, BUTTON_ROW_GAP_LENGTH);
            PlaySE(SEQ_SE_DP_SELECT);
        } else if (sidebarTouchState == SIDEBAR_TOUCH_START + 1) {
            Mining_DrawButton(tileMapBuffer, &sHammerButtonRectangle, MINING_BASE_TILE_HAMMER_BUTTON_PRESSED, BUTTON_ROW_GAP_LENGTH);
        }

        if (sidebarTouchState == SIDEBAR_TOUCH_START) {
            Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_BUTTON_PRESS_EFFECT], MINING_ANIM_HAMMER_BUTTON_PRESSED);
            Sprite_SetAnimActiveFlag(sMiningEnv->sprites[MINING_SPRITE_BUTTON_PRESS_EFFECT], TRUE);

            position.x = 0x1000 * 232; // FX32_ONE
            position.y = 0x1000 * 80; // FX32_ONE

            Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_BUTTON_PRESS_EFFECT], &position);
        }

        break;
    case MINING_BUTTON_PICKAXE:
        if (sidebarTouchState == SIDEBAR_TOUCH_START) {
            Mining_DrawButton(tileMapBuffer, &sHammerButtonRectangle, MINING_BASE_TILE_HAMMER_BUTTON_UNPRESSED, BUTTON_ROW_GAP_LENGTH);
            Mining_DrawButton(tileMapBuffer, &sPickaxeButtonRectangle, MINING_BASE_TILE_PICKAXE_BUTTON_TRANSITION, BUTTON_ROW_GAP_LENGTH);
            PlaySE(SEQ_SE_DP_SELECT);
        } else if (sidebarTouchState == SIDEBAR_TOUCH_START + 1) {
            Mining_DrawButton(tileMapBuffer, &sPickaxeButtonRectangle, MINING_BASE_TILE_PICKAXE_BUTTON_PRESSED, BUTTON_ROW_GAP_LENGTH);
        }

        if (sidebarTouchState == SIDEBAR_TOUCH_START) {
            Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_BUTTON_PRESS_EFFECT], MINING_ANIM_PICKAXE_BUTTON_PRESSED);
            Sprite_SetAnimActiveFlag(sMiningEnv->sprites[MINING_SPRITE_BUTTON_PRESS_EFFECT], TRUE);

            position.x = 0x1000 * 232; // FX32_ONE
            position.y = 0x1000 * 152; // FX32_ONE

            Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_BUTTON_PRESS_EFFECT], &position);
        }

        break;
    }

    BgCommitTilemapBufferToVram(bgConfig, BG_LAYER_MAIN_1);
}

static void Mining_CalcWallCrackEndPos(VecFx32 *out)
{
    int wallIntegrity = sMiningEnv->wallIntegrity;

    wallIntegrity = (wallIntegrity / 4) * 4;
    wallIntegrity = wallIntegrity + 8;

    out->x = 0x1000 * (wallIntegrity + 8); // FX32_ONE
    out->y = 0x1000 * 16; // FX32_ONE
}

static void Mining_DrawWallCrack(void *bgConfig)
{
    int wallIntegrity = sMiningEnv->wallIntegrity;
    int i;
    u16 *tilemapBuffer = GetBgTilemapBuffer(bgConfig, BG_LAYER_MAIN_0);

    wallIntegrity = (wallIntegrity / 4) * 4;
    int animID = 6 - (wallIntegrity % 24) / 4;

    VecFx32 dummy;
    Mining_CalcWallCrackEndPos(&dummy);

    Sprite_SetAnimCtrlSeq(sMiningEnv->sprites[MINING_SPRITE_CRACK_END], animID);

    wallIntegrity = wallIntegrity + 8;
    int crackLength = (MINING_GAME_WIDTH * 2 * TILE_WIDTH_PIXELS - wallIntegrity) / TILE_WIDTH_PIXELS;

    for (i = 0; i < crackLength; i++) {
        tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_1 - i] = (tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_1 - i] & 0xFC00) + MINING_BASE_TILE_CRACK_ROW_1 - (i % 3);
        tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_2 - i] = (tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_2 - i] & 0xFC00) + MINING_BASE_TILE_CRACK_ROW_2 - (i % 3);
        tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_3 - i] = (tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_3 - i] & 0xFC00) + MINING_BASE_TILE_CRACK_ROW_3 - (i % 3);
        tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_4 - i] = (tilemapBuffer[CRACK_START_TILEMAP_INDEX_ROW_4 - i] & 0xFC00) + MINING_BASE_TILE_CRACK_ROW_4 - (i % 3);
    }

    BgCommitTilemapBufferToVram(bgConfig, BG_LAYER_MAIN_0);
}

// Moved from spheres.c because it no longer exists.
static BOOL Spheres_IsMiningItemSphere(int miningItemID)
{
    if (miningItemID != 0 && miningItemID < MINING_SPHERES_MAX) {
        return TRUE;
    }

    return FALSE;
}

static int Mining_GenerateSizeOfMinedSphere(int itemID)
{
    int sphereSize = 0;
    int id = itemID;

    if (Spheres_IsMiningItemSphere(id)) {
        if (id == MINING_LARGE_PRISM_SPHERE || id == MINING_LARGE_PALE_SPHERE || id == MINING_SMALL_PRISM_SPHERE || id == MINING_SMALL_PALE_SPHERE) {
            sphereSize = MATH_Rand32(&sMiningEnv->rand, 1) + 1;
        } else {
            sphereSize = MATH_Rand32(&sMiningEnv->rand, 4) + 1;
        }

        if (id == MINING_LARGE_PRISM_SPHERE || id == MINING_LARGE_PALE_SPHERE || id == MINING_LARGE_RED_SPHERE || id == MINING_LARGE_BLUE_SPHERE || id == MINING_LARGE_GREEN_SPHERE) {
            id = id - MINING_LARGE_PRISM_SPHERE + 1;
            sphereSize += 10;
        }

        sphereSize += sMiningEnv->wallIntegrity / (INITIAL_WALL_INTEGRITY / 5);

        if (sMiningEnv->wallIntegrity != 0) {
            sphereSize += 5;
        }
    }

    return sphereSize;
}

static int ConvertTreasureToBagItem(int treasureID)
{
    return sMiningItems[treasureID];
}

static BOOL Mining_AreAllItemsDugUp(MiningGameContext *ctx)
{
    int y, x, i;
    BOOL itemsDugUp[MAX_BURIED_ITEMS];
    BOOL everythingDugUp = TRUE;

    for (i = 0; i < ctx->itemCount; i++) {
        itemsDugUp[i] = TRUE;
    }

    for (y = 0; y < MINING_GAME_HEIGHT; y++) {
        for (x = 0; x < MINING_GAME_WIDTH; x++) {
            i = sMiningEnv->buriedObjectGrid[y][x];

            if (i <= ctx->itemCount && i != 0) {
                if (sMiningEnv->dirtLayers[y][x] != 0) {
                    itemsDugUp[i - 1] = FALSE;
                }
            }
        }
    }

    for (i = 0; i < ctx->itemCount; i++) {
        if (!itemsDugUp[i]) {
            everythingDugUp = FALSE;
        } else if (!sMiningEnv->buriedObjects[i].isDugUp) {
            ctx->itemShineAnimIndices[i] = 1;
            sMiningEnv->buriedObjects[i].isDugUp = TRUE;
        }
    }

    return everythingDugUp;
}

static BOOL Mining_PrintNextDugUpItem(MiningGameContext *ctx)
{
    for (int i = 0; i < ctx->itemCount; i++) {
        if (sMiningEnv->buriedObjects[i].isDugUp == TRUE) {
            ctx->sizeOfCurrentSphere = Mining_GenerateSizeOfMinedSphere(sMiningEnv->buriedObjects[i].itemID);

            MiningTextPrinter_SetUndergroundItemNameWithArticle(sMiningEnv->textPrinter, sMiningEnv->buriedObjects[i].itemID);

            int bankEntry;
            if (Spheres_IsMiningItemSphere(sMiningEnv->buriedObjects[i].itemID)) {
                bankEntry = MINING_TEXT_YOU_OBTAINED_SPHERE;
                MiningTextPrinter_SetTwoDigitNumberWithIndex(sMiningEnv->textPrinter, 1, ctx->sizeOfCurrentSphere);
                // TODO: Add text for money/SP conversion.
            } else {
                bankEntry = MINING_TEXT_ITEM_WAS_OBTAINED;
                MiningTextPrinter_CapitalizeArgAtIndex(sMiningEnv->textPrinter, 2);
                // TODO: Add text stating that the item was added to the bag?.
            }

            sMiningEnv->printerID = MiningTextPrinter_PrintText(sMiningEnv->textPrinter, bankEntry, FALSE, NULL);
            return TRUE;
        }
    }

    return FALSE;
}

static BOOL Mining_ProcessNextDugUpItem(MiningGameContext *ctx)
{
    BAG_DATA *bag = Sav2_Bag_get(FieldSystem_GetSaveData(sMiningEnv->fieldSystem));

    for (int i = 0; i < ctx->itemCount; i++) {
        if (sMiningEnv->buriedObjects[i].isDugUp == TRUE) {
            sMiningEnv->buriedObjects[i].isDugUp = FALSE;

            int itemID = sMiningEnv->buriedObjects[i].itemID;

            if (Spheres_IsMiningItemSphere(itemID)) {
#ifdef SPHERE_POINTS
                // TODO: Store sphere size as relevant Sphere Points type (RBG)
#else
                PlayerProfile_AddMoney(Sav2_PlayerData_GetProfileAddr(FieldSystem_GetSaveData(sMiningEnv->fieldSystem)), ctx->sizeOfCurrentSphere * 10);
#endif
            } else if (Bag_HasSpaceForItem(bag, ConvertTreasureToBagItem(itemID), 1, HEAP_ID_MINING)) { // TODO: Simplify checks.
                Bag_AddItem(bag, ConvertTreasureToBagItem(itemID), 1, HEAP_ID_MINING);
                break;
            } else {
                sMiningEnv->printerID = MiningTextPrinter_PrintText(sMiningEnv->textPrinter, MINING_TEXT_BAG_IS_FULL, FALSE, NULL);
                return TRUE;
            }
        }
    }

    return FALSE;
}

static void Mining_QueueScreenShake(UNUSED void *bgConfig)
{
    if (sMiningEnv->shakeTimer == 0) {
        return;
    }

    int shakeDuration = (INITIAL_WALL_INTEGRITY - sMiningEnv->wallIntegrity) / 15;
    int shakeMagnitude = (INITIAL_WALL_INTEGRITY - sMiningEnv->wallIntegrity) / 50;

    sMiningEnv->shakeTimer++;

    if (sMiningEnv->shakeTimer > shakeDuration) {
        sMiningEnv->screenShakeX = sMiningEnv->screenShakeY = 0;
    } else {
        sMiningEnv->screenShakeX = MATH_Rand32(&sMiningEnv->rand, 3 + shakeMagnitude) - (3 + shakeMagnitude) / 2;
        sMiningEnv->screenShakeY = MATH_Rand32(&sMiningEnv->rand, 3 + shakeMagnitude) - (3 + shakeMagnitude) / 2;
    }

    VecFx32 position;
    Mining_CalcWallCrackEndPos(&position);

    position.x -= sMiningEnv->screenShakeX * 0x1000; // FX32_ONE
    position.y -= sMiningEnv->screenShakeY * 0x1000; // FX32_ONE

    Sprite_SetMatrix(sMiningEnv->sprites[MINING_SPRITE_CRACK_END], &position);
}

static void Mining_ShakeScreen(void *bgConfig)
{
    if (sMiningEnv->shakeTimer == 0) {
        return;
    }

    int duration = (INITIAL_WALL_INTEGRITY - sMiningEnv->wallIntegrity) / 10;

    if (sMiningEnv->shakeTimer > duration) {
        sMiningEnv->shakeTimer = 0;
    }

    for (int bgLayer = BG_LAYER_MAIN_0; bgLayer < BG_LAYER_MAIN_3; bgLayer++) {
        BgSetPosTextAndCommit(bgConfig, bgLayer, BG_POS_OP_SET_X, sMiningEnv->screenShakeX);
        BgSetPosTextAndCommit(bgConfig, bgLayer, BG_POS_OP_SET_Y, sMiningEnv->screenShakeY);
    }
}

static BOOL Mining_MainGameLoop(MiningGameContext *ctx)
{
    // Underground *underground = SaveData_GetUnderground(FieldSystem_GetSaveData(sMiningEnv->fieldSystem));

    if (sMiningEnv->sidebarTouchState == 1) {
        sMiningEnv->sidebarTouchState = 0;
    }

    if (gSystem.touchNew) {
        if (gSystem.touchX < MINING_GAME_WIDTH * 2 * TILE_WIDTH_PIXELS && gSystem.touchY >= 4 * TILE_HEIGHT_PIXELS) {

            Mining_RemoveDirt(gSystem.touchX, gSystem.touchY, sMiningEnv->pickaxeSelected, ctx);

            int damageToWall;
            if (sMiningEnv->pickaxeSelected) {
                damageToWall = 4;
            } else {
                damageToWall = 8;
            }

            if (sMiningEnv->wallIntegrity > damageToWall) {
                sMiningEnv->wallIntegrity -= damageToWall;
            } else {
                sMiningEnv->wallIntegrity = 0;
            }

            Mining_DrawDirt(sMiningEnv->bgConfig);
            Mining_DrawWallCrack(sMiningEnv->bgConfig);

            sMiningEnv->shakeTimer = 1;
        } else if (gSystem.touchX >= MINING_GAME_WIDTH * 2 * TILE_WIDTH_PIXELS) {
            sMiningEnv->sidebarTouchState = SIDEBAR_TOUCH_START;
        }
    }

    if (ctx->soundEffectTimer) {
        ctx->soundEffectTimer--;

        if (ctx->soundEffectTimer == 0) {
            PlaySE(SEQ_SE_DP_KIRAKIRA3);
        }
    }

    Mining_ButtonTouchCheck(sMiningEnv->bgConfig, gSystem.touchX, gSystem.touchY, sMiningEnv->sidebarTouchState);

    if (sMiningEnv->sidebarTouchState >= SIDEBAR_TOUCH_START) {
        sMiningEnv->sidebarTouchState++;
    }

    if (Mining_AreAllItemsDugUp(ctx)) {
        // TODO: Reimplement trainer score and mining save.
        // Underground_SetHasMined(underground);
        // GameRecords_IncrementTrainerScore(SaveData_GetGameRecords(sMiningEnv->fieldSystem->savedata), TRAINER_SCORE_EVENT_UNDERGROUND_UNCOVER_FOSSIL);
        ctx->state = MINING_STATE_EVERYTHING_DUG;
        ctx->timer = 25;
        ctx->dugUpAllItems = TRUE;

        return TRUE;
    } else if (sMiningEnv->wallIntegrity == 0) {
        // Underground_SetHasMined(underground);
        ctx->dugUpAllItems = FALSE;
        ctx->timer = 45;
        ctx->state = MINING_STATE_COLLAPSE_SHAKE;

        return TRUE;
    }

    return FALSE;
}

static void Mining_AddSpriteResource(void *resource) // SpriteResource
{
    sMiningEnv->spriteResources[sMiningEnv->spriteResourceIndex] = resource;
    sMiningEnv->spriteResourceIndex++;
}

static void Mining_InitSpriteResources(void)
{
    sMiningEnv->spriteResourceIndex = 0;

    NNS_G2dInitOamManagerModule();

    OamManager_Create(0, 124, 0, 31, 0, 124, 0, 31, HEAP_ID_MINING);
    Mining_InitCharPlttTransferBuffers();

    sMiningEnv->spriteList = G2dRenderer_Init(26, &sMiningEnv->g2DRenderer, HEAP_ID_MINING);

    G2dRenderer_SetSubSurfaceCoords(&sMiningEnv->g2DRenderer, 0, (192 << FX32_SHIFT) * 2); // HW_LCD_HEIGHT

    for (int resourceType = SPRITE_RESOURCE_CHAR; resourceType < MAX_SPRITE_RESOURCE_GEN4; resourceType++) {
        sMiningEnv->spriteResourceCollection[resourceType] = Create2DGfxResObjMan(2, resourceType, HEAP_ID_MINING);
    }

    void *narc = NARC_New(ARC_UG_ANIM, HEAP_ID_MINING); // NARC

    Mining_AddSpriteResource(AddCharResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_CHAR], narc, animations_NCGR, FALSE, 0, NNS_G2D_VRAM_TYPE_2DMAIN, HEAP_ID_MINING));
    SpriteTransfer_CreateCharTransferTask(sMiningEnv->spriteResources[sMiningEnv->spriteResourceIndex - 1]);

    Mining_AddSpriteResource(AddPlttResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_PLTT], narc, animations_NCLR, FALSE, 0, NNS_G2D_VRAM_TYPE_2DMAIN, 1, HEAP_ID_MINING));
    SpriteTransfer_CreatePlttTransferTask(sMiningEnv->spriteResources[sMiningEnv->spriteResourceIndex - 1]);

    Mining_AddSpriteResource(AddCellOrAnimResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_CELL], narc, animations_cell_NCER, FALSE, 0, SPRITE_RESOURCE_CELL, HEAP_ID_MINING));
    Mining_AddSpriteResource(AddCellOrAnimResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_ANIM], narc, animations_anim_NANR, FALSE, 0, SPRITE_RESOURCE_ANIM, HEAP_ID_MINING));

    Mining_AddSpriteResource(AddCharResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_CHAR], narc, crack_end_NCGR, FALSE, 1, NNS_G2D_VRAM_TYPE_2DMAIN, HEAP_ID_MINING));
    SpriteTransfer_CreateCharTransferTask(sMiningEnv->spriteResources[sMiningEnv->spriteResourceIndex - 1]);

    Mining_AddSpriteResource(AddPlttResObjFromNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_PLTT], ARC_UG_MINING_INTERFACE, interface_tiles_NCLR, FALSE, 1, NNS_G2D_VRAM_TYPE_2DMAIN, 3, HEAP_ID_MINING));
    SpriteTransfer_CreatePlttTransferTask(sMiningEnv->spriteResources[sMiningEnv->spriteResourceIndex - 1]);

    Mining_AddSpriteResource(AddCellOrAnimResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_CELL], narc, crack_end_cell_NCER, FALSE, 1, SPRITE_RESOURCE_CELL, HEAP_ID_MINING));
    Mining_AddSpriteResource(AddCellOrAnimResObjFromOpenNarc(sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_ANIM], narc, crack_end_anim_NANR, FALSE, 1, SPRITE_RESOURCE_ANIM, HEAP_ID_MINING));
    NARC_Delete(narc);
}

// TODO: These are SDK consts.
#define FX32_SHIFT        12
#define FX_F32_TO_FX32(x) ((fx32)(((x) > 0) ? ((x) * (1 << FX32_SHIFT) + 0.5f) : ((x) * (1 << FX32_SHIFT) - 0.5f)))
#define FX32_CONST(x)     FX_F32_TO_FX32(x)

static void Mining_InitSprites(void)
{
    for (int i = 0; i < 2; i++) {
        CreateSpriteResourcesHeader(
            &sMiningEnv->resourceData[i],
            i,
            i,
            i,
            i,
            -1,
            -1,
            0,
            0,
            sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_CHAR],
            sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_PLTT],
            sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_CELL],
            sMiningEnv->spriteResourceCollection[SPRITE_RESOURCE_ANIM],
            NULL,
            NULL);

        AffineSpriteListTemplate template;
        template.list = sMiningEnv->spriteList;
        template.resourceData = &sMiningEnv->resourceData[i];
        template.position.x = FX32_CONST(32);
        template.position.y = FX32_CONST(96);
        template.position.z = 0;
        template.affineScale.x = 0x1000; // FX32_ONE
        template.affineScale.y = 0x1000; // FX32_ONE
        template.affineScale.z = 0x1000; // FX32_ONE
        template.affineZRotation = 0;
        template.priority = 0;
        template.vramType = NNS_G2D_VRAM_TYPE_2DMAIN;
        template.heapID = HEAP_ID_MINING;
        template.position.x = 0x1000 * 0; // FX32_ONE
        template.position.y = 0x1000 * 240; // FX32_ONE

        if (i == 0) {
            for (int j = 2; j <= MINING_SPRITE_COUNT - 1; j++) {
                sMiningEnv->sprites[j] = Sprite_CreateAffine(&template);
                Sprite_SetAnimActiveFlag(sMiningEnv->sprites[j], TRUE);
            }
        }

        sMiningEnv->sprites[i] = Sprite_CreateAffine(&template);
        Sprite_SetAnimActiveFlag(sMiningEnv->sprites[i], TRUE);
    }

    GfGfx_EngineATogglePlanes((1 << 4), TRUE); // GX_PLANEMASK_OBJ
    GfGfx_EngineBTogglePlanes((1 << 4), TRUE); // GX_PLANEMASK_OBJ
}

static void Mining_InitCharPlttTransferBuffers(void)
{
    ObjCharTransferTemplate template = {
        .maxTasks = 20,
        .sizeMain = 2048 * 2,
        .sizeSub = 2048 * 2,
        .heapID = HEAP_ID_MINING
    };

    ObjCharTransfer_InitEx(&template, GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K);

    ObjPlttTransfer_Init(20, HEAP_ID_MINING);
    ObjCharTransfer_ClearBuffers();
    ObjPlttTransfer_Reset();
}

static void Mining_VBlankCallback(void *data)
{
    void *bgConfig = data;

    Mining_ShakeScreen(bgConfig);

    DoScheduledBgGpuUpdates(bgConfig);
    GF_RunVramTransferTasks();
    OamManager_ApplyAndResetBuffers();
}
