/* SPDX-License-Identifier: GPL-3.0-or-later */
/* GrKind (src/melee/gr/forward.h) mirrored for fork code, which does not
 * include the decomp's headers. game_access.c checks every number against the
 * decomp's own at compile time, as stage_kinds.h's. A GrKind is the stage as a
 * match plays it, where a StKind (stage_kinds.h) is stage select's tile: the
 * game maps one to the other (stage_id_map, Stage_8022519C). Only the grounds
 * of stage select's 29 stages are here, in stage_kinds.h's order, so the two
 * lists read side by side; the single-player modes' own grounds (the targets,
 * the Home-Run Contest's, Adventure's routes) are added when a feature needs
 * one. */
#pragma once

/* X(name, number) for the ground of every stage on stage select. */
#define A11Y_GROUND_KINDS(X)                                                                       \
    X(Gr_Kind_Izumi, 0x0C)                                                                         \
    X(Gr_Kind_PStadium, 0x10)                                                                      \
    X(Gr_Kind_Castle, 0x02)                                                                        \
    X(Gr_Kind_Kongo, 0x04)                                                                         \
    X(Gr_Kind_Zebes, 0x08)                                                                         \
    X(Gr_Kind_Corneria, 0x0E)                                                                      \
    X(Gr_Kind_Story, 0x0A)                                                                         \
    X(Gr_Kind_Onett, 0x14)                                                                         \
    X(Gr_Kind_MuteCity, 0x12)                                                                      \
    X(Gr_Kind_RCruise, 0x03)                                                                       \
    X(Gr_Kind_Garden, 0x05)                                                                        \
    X(Gr_Kind_GreatBay, 0x06)                                                                      \
    X(Gr_Kind_Shrine, 0x07)                                                                        \
    X(Gr_Kind_Kraid, 0x09)                                                                         \
    X(Gr_Kind_Yorster, 0x0B)                                                                       \
    X(Gr_Kind_Greens, 0x0D)                                                                        \
    X(Gr_Kind_Fourside, 0x15)                                                                      \
    X(Gr_Kind_Inishie1, 0x18)                                                                      \
    X(Gr_Kind_Inishie2, 0x19)                                                                      \
    X(Gr_Kind_Venom, 0x0F)                                                                         \
    X(Gr_Kind_Pura, 0x11)                                                                          \
    X(Gr_Kind_BigBlue, 0x13)                                                                       \
    X(Gr_Kind_Icemt, 0x16)                                                                         \
    X(Gr_Kind_Flatzone, 0x1B)                                                                      \
    X(Gr_Kind_OldPupupu, 0x1C)                                                                     \
    X(Gr_Kind_OldYoshi, 0x1D)                                                                      \
    X(Gr_Kind_OldKongo, 0x1E)                                                                      \
    X(Gr_Kind_Battle, 0x24)                                                                        \
    X(Gr_Kind_Last, 0x25)

/* A ground as fork code holds it, in C and in C++: the kinds under the fork's
 * own names (A11Y_Gr_Kind_Battle), and none for any ground not listed. A C
 * enum for the same reason as A11yStage. */
typedef enum A11yGround {
    A11Y_NO_GROUND = -1,
#define A11Y_GROUND_ENUMERATOR(name, number) A11Y_##name = (number),
    A11Y_GROUND_KINDS(A11Y_GROUND_ENUMERATOR)
#undef A11Y_GROUND_ENUMERATOR
} A11yGround;
