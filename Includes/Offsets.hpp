#pragma once
#include <3ds/types.h>

// =====================================================================
//  Pokémon Ultra-Lune (00040000001B5100) – v1.0
//
//  ⚠ Les adresses RAM ci-dessous valent 0 (= non configuré) tant que
//  personne ne les a vérifiées. Tant que Offsets::Ready() est faux, le
//  plugin ne lit ni n'écrit RIEN dans la mémoire du jeu.
//  Voir OFFSETS.md pour la méthode de recherche et pour contribuer.
// =====================================================================
namespace Offsets
{
    // ---------- Structure PK7 (source : PKHeX) ----------
    constexpr u32 PK7_STORED   = 0xE8;   // taille "boîte"
    constexpr u32 PK7_PARTY    = 0x104;  // taille "équipe"
    constexpr u32 PK7_SANITY   = 0x04;   // u16
    constexpr u32 PK7_SPECIES  = 0x08;   // u16
    constexpr u32 PK7_EXP      = 0x10;   // u32
    constexpr u32 PK7_IV32     = 0x74;   // u32, bit 30 = œuf
    constexpr u32 PK7_LEVEL    = 0xEC;   // u8
    constexpr u32 PK7_HP       = 0xF0;   // u16
    constexpr u32 PK7_MAXHP    = 0xF2;   // u16
    constexpr u32 PK7_STATS    = 0xF2;   // début des stats calculées

    // ---------- Adresses RAM : À TROUVER (0 = non configuré) ----------
    constexpr u32 PARTY_BASE        = 0x00000000; // slot 0 de l'équipe (6 x 0x104)
    constexpr u32 PARTY_COUNT       = 0x00000000; // u8  : nb de Pokémon
    constexpr u32 BOX_BASE          = 0x00000000; // Boîte 1, slot 1 (30 x 0xE8 / boîte)
    constexpr u32 ZONE_ID           = 0x00000000; // u16 : zone courante
    constexpr u32 IN_BATTLE         = 0x00000000; // u8  : flag combat
    constexpr u8  IN_BATTLE_VALUE   = 1;
    constexpr u32 BATTLE_TYPE       = 0x00000000; // u8  : type de combat
    constexpr u8  BATTLE_WILD_VALUE = 0;
    constexpr u32 ENEMY_SPECIES     = 0x00000000; // u16 : espèce adverse
    constexpr u32 CFG_BATTLE_STYLE  = 0x00000000; // u8  : option "Style de combat"
    constexpr u8  STYLE_SET_VALUE   = 1;          // à vérifier
    constexpr u32 BAG_BALLS         = 0x00000000; // poche Poké Balls (u32 / entrée)
    constexpr u32 BAG_BALL_SLOTS    = 16;

    // ---------- Paramètres Nuzlocke ----------
    constexpr u32 GRAVEYARD_BOX     = 31;         // Boîte 32 (index 0)
    constexpr u32 BOX_SLOTS         = 30;
    constexpr u32 ZONE_MAX          = 2048;

    constexpr bool Ready()
    {
        return PARTY_BASE && PARTY_COUNT && BOX_BASE && ZONE_ID && IN_BATTLE
            && BATTLE_TYPE && ENEMY_SPECIES;
    }
}
