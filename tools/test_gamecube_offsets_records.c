#define __assert libc_assert
#include <assert.h>
#undef __assert
#include "../src/melee/gm/gm_181A.c"
#include <string.h>

/* fn_80181E18's world: the game mode, the match clock and whether an enemy
 * still stands in slot 1. */
static int test_mode;
static u32 test_frames;
static bool test_enemy_standing;

u8 gm_GetCurrentGameMode(void) {
    return (u8)test_mode;
}
u32 gm_GetFrameCount(void) {
    return test_frames;
}
u32 gm_8016AEEC(void) {
    return 1;
}
u16 gm_8016AEFC(void) {
    return 0;
}
void gm_8016B328(void) {}
void gm_8016B33C(int arg0) {
    (void)arg0;
}
void ifStock_802FA2D0(int n) {
    (void)n;
}
s32 Player_GetFalls(s32 slot) {
    return slot == 1 && test_enemy_standing ? 0 : 1;
}
Gm_PKind Player_GetPlayerSlotType(s32 slot) {
    return slot == 1 && test_enemy_standing ? Gm_PKind_Cpu : Gm_PKind_NA;
}
/* Reached only through fn_80181C80, which a tick on the last row skips. */
void Player_SetFalls(int slot, s32 falls) {
    (void)slot, (void)falls;
}
void Player_SetSelfDestructs(s32 slot, u32 n) {
    (void)slot, (void)n;
}
bool fn_8016EF98(int slot) {
    return (void)slot, false;
}
bool gm_8016EDDC(int slot, struct PlayerInitData* data) {
    return (void)slot, (void)data, false;
}
int Player_GetTeam(int slot) {
    return (void)slot, 0;
}
void Player_SetNametagSlotID(int slot, int id) {
    (void)slot, (void)id;
}
void un_802FD28C(int slot) {
    (void)slot;
}

/* One tick of a run whose spawn list is at its last row (0x3E7), the end of
 * 10-Man's and 100-Man's lists: the KO of the last enemy clears the run, and
 * in those two modes the clear time follows the match clock. Both land in
 * lbl_80473594, never past lbl_80472ED8. */
static void check_tick(int mode, bool enemy_standing) {
    unsigned char before[sizeof(lbl_80472ED8)];
    bool timed = mode == 0x21 || mode == 0x22;

    memset(&lbl_80472ED8, 0, sizeof(lbl_80472ED8));
    lbl_80472ED8.x8 = 0x5B;
    lbl_80472ED8.x54[0].x0 = 0x3E7;
    memcpy(before, &lbl_80472ED8, sizeof(before));
    gm_80182554(CKind_Boy, mode);
    test_mode = mode;
    test_frames = 2471;
    test_enemy_standing = enemy_standing;

    fn_80181E18();

    assert(lbl_80473594.x0 == !enemy_standing);
    assert(lbl_80473594.x4 == (timed ? 2471 : 0));
    assert(lbl_80473594.x8 == mode);
    assert(memcmp(before, &lbl_80472ED8, sizeof(before)) == 0);
}

int main(void) {
    unsigned char before[sizeof(lbl_80472ED8)];
    memset(&lbl_80472ED8, 0xA5, sizeof(lbl_80472ED8));
    memcpy(before, &lbl_80472ED8, sizeof(before));
    for (int mode = 0x21; mode <= 0x26; ++mode) {
        for (int fighter = 0; fighter < 27; ++fighter) {
            memset(&lbl_80473594, 0x5A, sizeof(lbl_80473594));
            gm_80182554(fighter, mode);
            assert(lbl_80473594.xC == fighter);
            assert(lbl_80473594.x8 == mode);
            assert(lbl_80473594.x0 == 0);
            assert(lbl_80473594.x2 == 0);
            assert(lbl_80473594.x4 == 0);
            assert(lbl_80473594.x10 == 0x5A);
            assert(lbl_80473594.x11 == 0x5A);
            assert(memcmp(before, &lbl_80472ED8, sizeof(before)) == 0);
        }
    }
    for (int mode = 0x21; mode <= 0x26; ++mode) {
        check_tick(mode, false);
        check_tick(mode, true);
    }
}
