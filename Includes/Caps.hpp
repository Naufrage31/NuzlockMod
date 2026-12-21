#pragma once
#include <3ds/types.h>

// =====================================================================
//  Paliers de niveau (Level Cap), du plus bas au plus haut.
//  Source : liste de niveaux par combat (Pokemon Ultra-Lune). Plusieurs
//  combats au meme niveau sont regroupes en un seul palier.
//
//  Le niveau d'un palier est le niveau maximum autorise pour affronter
//  le(s) combat(s) indique(s) (le plus haut niveau de leur equipe).
//
//  flagAddr / flagMask : drapeau d'histoire "ce palier est vaincu"
//  (0 = non configure -> palier a regler a la main). Voir OFFSETS.md.
// =====================================================================
namespace Caps
{
    struct Stage { u8 cap; const char *label; u32 flagAddr; u8 flagMask; };

    constexpr Stage kStages[] = {
        {  5, "Hau - Route 1",              0, 0x01},
        {  7, "Hau - Fete d'Iki",           0, 0x01},
        { 11, "Ilima - Hau'oli",            0, 0x01},
        { 12, "Epreuve d'Ilima",            0, 0x01},
        { 13, "Soliera / Hau - Route 3",    0, 0x01},
        { 15, "Sina - Heahea",              0, 0x01},
        { 16, "Kahuna Hala / Hau",          0, 0x01},
        { 18, "Gladion - Route 5",          0, 0x01},
        { 20, "Epreuve de Lana / Soliera",  0, 0x01},
        { 22, "Epreuve de Kiawe",           0, 0x01},
        { 24, "Epreuve de Mallow",          0, 0x01},
        { 27, "Plumeria - Akala",           0, 0x01},
        { 28, "Kahuna Olivia",              0, 0x01},
        { 29, "Ryuki",                      0, 0x01},
        { 30, "Hau - Malie",                0, 0x01},
        { 33, "Epreuve de Sophocles",       0, 0x01},
        { 34, "Guzma - Jardin de Malie",    0, 0x01},
        { 35, "Epreuve d'Acerola",          0, 0x01},
        { 38, "Plumeria - Route 15",        0, 0x01},
        { 41, "Guzma - Maison louche",      0, 0x01},
        { 43, "Gladion / Faba - Aether",    0, 0x01},
        { 44, "Kahuna Nanu - Malie",        0, 0x01},
        { 45, "Faba+employe / Guzma",       0, 0x01},
        { 47, "Lusamine / Soliera",         0, 0x01},
        { 49, "Epreuve de Kommo-o",         0, 0x01},
        { 51, "Capitaines",                 0, 0x01},
        { 52, "Nanu - Aether House",        0, 0x01},
        { 54, "Kahuna Hapu",                0, 0x01},
        { 55, "Epreuve de Mina / Gladion",  0, 0x01},
        { 57, "Conseil des 4",              0, 0x01},
        { 60, "Champion Hau / Necrozma",    0, 0x01},
        { 63, "Faba + employe (Aether)",    0, 0x01},
        { 66, "Maxie / Archie",             0, 0x01},
        { 67, "Cyrus / Lysandre",           0, 0x01},
        { 68, "Ghetsis",                    0, 0x01},
        { 70, "Giovanni",                   0, 0x01},
    };
    constexpr int kCount = sizeof(kStages) / sizeof(kStages[0]);
}
