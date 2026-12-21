// Nuzlocke Ultra-Lune – logique principale (GPL-3.0)
#include "Nuzlocke.hpp"
#include "Offsets.hpp"
#include "Caps.hpp"
#include <cstring>
#include <vector>
#include <string>
using StringVector = std::vector<std::string>;   // correctif de compilation
using namespace CTRPluginFramework;
namespace O = Offsets;
namespace C = Caps;

namespace Nuzlocke
{
namespace
{
    // ================== Données persistantes ==================
    constexpr u32 MAGIC = 0x4B5A4C4E;
    constexpr u32 SPECIES_MAX = 808;
    enum ZoneState : u8 { Libre = 0, Verrouille = 1, Capture = 2, EnCours = 3 };
    enum RuleBit : u8 { R_PERMA = 1, R_CAP = 2, R_ONE = 4, R_DUPE = 8, R_SET = 16 };

    struct Saved
    {
        u32 magic;
        u32 version;
        u8  rules;
        u8  levelCap;
        u16 deaths;
        u8  ballsStashed;
        u8  stage;          // index du palier dans Caps::kStages (255 = niveau personnalisé)
        u8  pad[2];
        u32 ballBackup[O::BAG_BALL_SLOTS];
        u8  zones[O::ZONE_MAX];
        u8  caught[(SPECIES_MAX + 7) / 8];   // lignées capturées (espèce de base)
    } g;

    const char *kDir  = "/luma/Nuzlocke";
    const char *kPath = "/luma/Nuzlocke/UltraLune.bin";

    // ================== État runtime ==================
    MenuEntry *eEngine, *ePerma, *eCap, *eOne, *eDupe, *eSet;
    bool  dirty = false;
    bool  wasInBattle = false;
    int   pendingEnd = 0;           // frames d'attente après fin de combat
    u16   zoneOutside = 0;          // dernière zone connue hors combat
    u16   battleZone = 0;
    bool  battleWild = false, battleConsumes = false;
    u8    partyBefore = 0;
    u16   enemySpecies = 0;
    int   saveCooldown = 0;
    bool  firstFrame = true;

    // ================== Utilitaires mémoire ==================
    bool ReadBytes(u32 a, u8 *out, u32 n)
    {
        for (u32 i = 0; i < n; i += 4)
        {
            u32 v; if (!Process::Read32(a + i, v)) return false;
            memcpy(out + i, &v, 4);
        }
        return true;
    }
    bool WriteBytes(u32 a, const u8 *in, u32 n)
    {
        for (u32 i = 0; i < n; i += 4)
        {
            u32 v; memcpy(&v, in + i, 4);
            if (!Process::Write32(a + i, v)) return false;
        }
        return true;
    }
    u16 U16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
    u32 U32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }

    // ================== Chiffrement PK7 (algo PKHeX) ==================
    const u8 kPos[24 * 4] = {
        0,1,2,3, 0,1,3,2, 0,2,1,3, 0,3,1,2, 0,2,3,1, 0,3,2,1,
        1,0,2,3, 1,0,3,2, 2,0,1,3, 3,0,1,2, 2,0,3,1, 3,0,2,1,
        1,2,0,3, 1,3,0,2, 2,1,0,3, 3,1,0,2, 2,3,0,1, 3,2,0,1,
        1,2,3,0, 1,3,2,0, 2,1,3,0, 3,1,2,0, 2,3,1,0, 3,2,1,0 };
    const u8 kInv[24] = {0,1,2,4,3,5,6,7,12,18,13,19,8,10,14,20,16,22,9,11,15,21,17,23};

    void Crypt(u8 *d, u32 seed, u32 s, u32 e)
    {
        for (u32 i = s; i < e; i += 2)
        {
            seed = seed * 0x41C64E6D + 0x6073;
            u16 w = U16(d + i) ^ (u16)(seed >> 16);
            memcpy(d + i, &w, 2);
        }
    }
    void Shuffle(u8 *d, u32 sv)
    {
        u8 tmp[O::PK7_STORED]; memcpy(tmp, d, O::PK7_STORED);
        for (int b = 0; b < 4; b++)
            memcpy(d + 8 + 56 * b, tmp + 8 + 56 * kPos[sv * 4 + b], 56);
    }
    u32 SV(const u8 *d) { return ((U32(d) >> 13) & 31) % 24; }
    void Decrypt(u8 *d)
    {
        u32 ec = U32(d);
        Crypt(d, ec, 8, O::PK7_STORED);
        Shuffle(d, SV(d));
        Crypt(d, ec, O::PK7_STORED, O::PK7_PARTY);
    }
    void Encrypt(u8 *d)
    {
        u32 ec = U32(d);
        Shuffle(d, kInv[SV(d)]);
        Crypt(d, ec, 8, O::PK7_STORED);
        Crypt(d, ec, O::PK7_STORED, O::PK7_PARTY);
    }

    // ================== Pokémon (équipe) ==================
    struct Mon
    {
        u32 addr;
        u8  raw[O::PK7_PARTY];   // tel qu'en RAM
        u8  d[O::PK7_PARTY];     // déchiffré
        bool enc, empty;
    };

    // Détecte automatiquement si la RAM contient des données chiffrées ou non
    bool LoadMon(u32 addr, Mon &m)
    {
        m.addr = addr;
        if (!ReadBytes(addr, m.raw, O::PK7_PARTY)) return false;
        memcpy(m.d, m.raw, O::PK7_PARTY);
        m.empty = (U32(m.raw) == 0);
        m.enc = false;
        if (m.empty) return true;
        u16 sp = U16(m.raw + O::PK7_SPECIES), san = U16(m.raw + O::PK7_SANITY);
        m.enc = !(sp >= 1 && sp <= 807 && san == 0);
        if (m.enc) Decrypt(m.d);
        return true;
    }
    bool StoreMon(Mon &m)
    {
        u8 out[O::PK7_PARTY]; memcpy(out, m.d, sizeof out);
        if (m.enc) Encrypt(out);
        return WriteBytes(m.addr, out, O::PK7_PARTY);
    }
    u32 PartySlot(int i) { return O::PARTY_BASE + i * O::PK7_PARTY; }
    int PartyCount()
    {
        u8 n = 0; Process::Read8(O::PARTY_COUNT, n);
        return n > 6 ? 0 : n;
    }
    bool IsEgg(const Mon &m) { return (U32(m.d + O::PK7_IV32) >> 30) & 1; }

    // ================== Lignées (Dupes Clause) ==================
    // TODO : table complète (espèce -> espèce de base), voir README / contributions.
    const u16 kEvoPairs[][2] = { {2,1},{3,1},{5,4},{6,4},{8,7},{9,7} /* ... */ };
    u16 BaseSpecies(u16 s)
    {
        for (auto &p : kEvoPairs) if (p[0] == s) return p[1];
        return s;
    }
    bool IsCaught(u16 s)  { u16 b = BaseSpecies(s); return b < SPECIES_MAX && (g.caught[b >> 3] & (1 << (b & 7))); }
    void MarkCaught(u16 s){ u16 b = BaseSpecies(s); if (b < SPECIES_MAX) g.caught[b >> 3] |= (1 << (b & 7)); }

    // ================== Sauvegarde fichier ==================
    void Load()
    {
        memset(&g, 0, sizeof g);
        g.magic = MAGIC; g.version = 2; g.stage = 0; g.levelCap = C::kStages[0].cap;
        File f;
        if (File::Exists(kPath) && File::Open(f, kPath, File::READ) == 0)
        {
            Saved tmp;
            if (f.Read(&tmp, sizeof tmp) == 0 && tmp.magic == MAGIC && tmp.version == 2) g = tmp;
            f.Close();
        }
    }
    u8 CurrentRules()
    {
        u8 r = 0;
        if (ePerma && ePerma->IsActivated()) r |= R_PERMA;
        if (eCap   && eCap->IsActivated())   r |= R_CAP;
        if (eOne   && eOne->IsActivated())   r |= R_ONE;
        if (eDupe  && eDupe->IsActivated())  r |= R_DUPE;
        if (eSet   && eSet->IsActivated())   r |= R_SET;
        return r;
    }
    void SaveNow()
    {
        g.rules = CurrentRules();
        Directory::Create(kDir);
        File f;
        if (File::Open(f, kPath, File::RWC | File::TRUNCATE) == 0)
        {
            f.Write(&g, sizeof g);
            f.Close();
        }
        dirty = false;
    }

    // ================== Poké Balls (blocage en zone verrouillée) ==================
    // Pas de hook de code : la quantité de Balls est mise à zéro pendant le
    // combat puis restaurée à la fin (sauvegardée dans le .bin si le jeu se ferme).
    void StashBalls()
    {
        if (g.ballsStashed || !O::BAG_BALLS) return;
        for (u32 i = 0; i < O::BAG_BALL_SLOTS; i++)
        {
            u32 v = 0; if (!Process::Read32(O::BAG_BALLS + 4 * i, v)) return;
            g.ballBackup[i] = v;
            Process::Write32(O::BAG_BALLS + 4 * i, v & ~(0x3FFu << 10)); // quantité = 0 (à vérifier)
        }
        g.ballsStashed = 1; SaveNow();
    }
    void RestoreBalls()
    {
        if (!g.ballsStashed || !O::BAG_BALLS) return;
        for (u32 i = 0; i < O::BAG_BALL_SLOTS; i++)
            Process::Write32(O::BAG_BALLS + 4 * i, g.ballBackup[i]);
        g.ballsStashed = 0; SaveNow();
    }

    // ================== Level Cap (gel de l'XP) ==================
    struct Snap { u32 ec; u8 d[O::PK7_PARTY]; };
    std::vector<Snap> snaps;

    void TakeSnapshots()
    {
        snaps.clear();
        for (int i = 0, n = PartyCount(); i < n; i++)
        {
            Mon m; if (!LoadMon(PartySlot(i), m) || m.empty) continue;
            Snap s; s.ec = U32(m.d); memcpy(s.d, m.d, sizeof s.d);
            snaps.push_back(s);
        }
    }
    void ApplyLevelCap()
    {
        for (int i = 0, n = PartyCount(); i < n; i++)
        {
            Mon m; if (!LoadMon(PartySlot(i), m) || m.empty) continue;
            const Snap *s = nullptr;
            for (auto &x : snaps) if (x.ec == U32(m.d)) { s = &x; break; }
            if (!s) continue;

            u8 lvl = m.d[O::PK7_LEVEL], slvl = s->d[O::PK7_LEVEL];
            bool gained = U32(m.d + O::PK7_EXP) > U32(s->d + O::PK7_EXP) || lvl > slvl;
            if (gained && (slvl >= g.levelCap || lvl > g.levelCap))
            {
                memcpy(m.d + O::PK7_EXP, s->d + O::PK7_EXP, 4);
                m.d[O::PK7_LEVEL] = slvl;
                memcpy(m.d + O::PK7_STATS, s->d + O::PK7_STATS, O::PK7_PARTY - O::PK7_STATS);
                u16 hp = U16(m.d + O::PK7_HP), mx = U16(m.d + O::PK7_MAXHP);
                if (hp > mx) memcpy(m.d + O::PK7_HP, &mx, 2);
                StoreMon(m);
            }
        }
    }

    // ================== Permadeath ==================
    bool SendToGraveyard(Mon &m)
    {
        for (u32 s = 0; s < O::BOX_SLOTS; s++)
        {
            u32 a = O::BOX_BASE + (O::GRAVEYARD_BOX * O::BOX_SLOTS + s) * O::PK7_STORED;
            u32 ec = 0; if (!Process::Read32(a, ec)) return false;
            if (ec != 0) continue;
            u8 out[O::PK7_PARTY]; memcpy(out, m.d, sizeof out);
            Encrypt(out);                       // boîtes chiffrées en RAM (à vérifier)
            return WriteBytes(a, out, O::PK7_STORED);
        }
        return false;                           // cimetière plein
    }
    void RemoveFromParty(int idx, int count)
    {
        u8 buf[O::PK7_PARTY];
        for (int i = idx; i < count - 1; i++)
        {
            ReadBytes(PartySlot(i + 1), buf, sizeof buf);
            WriteBytes(PartySlot(i), buf, sizeof buf);
        }
        memset(buf, 0, sizeof buf);
        WriteBytes(PartySlot(count - 1), buf, sizeof buf);
        Process::Write8(O::PARTY_COUNT, (u8)(count - 1));
    }
    void ApplyPermadeath()
    {
        int n = PartyCount();
        for (int i = n - 1; i >= 0 && n > 1; --i)
        {
            Mon m; if (!LoadMon(PartySlot(i), m) || m.empty || IsEgg(m)) continue;
            if (U16(m.d + O::PK7_SPECIES) == 0 || U16(m.d + O::PK7_HP) != 0) continue;
            if (SendToGraveyard(m))
            {
                RemoveFromParty(i, n); --n; ++g.deaths; dirty = true;
            }
        }
    }

    // ================== Cycle de combat ==================
    bool InBattle()
    {
        u8 v = 0; Process::Read8(O::IN_BATTLE, v);
        return v == O::IN_BATTLE_VALUE;
    }
    bool HasRule(u8 r) { return CurrentRules() & r; }

    void OnBattleStart()
    {
        partyBefore = PartyCount();
        TakeSnapshots();
        u8 t = 0; Process::Read8(O::BATTLE_TYPE, t);
        battleWild = (t == O::BATTLE_WILD_VALUE);
        battleConsumes = false;
        battleZone = zoneOutside;
        Process::Read16(O::ENEMY_SPECIES, enemySpecies);

        if (battleWild && HasRule(R_ONE) && battleZone < O::ZONE_MAX)
        {
            u8 &z = g.zones[battleZone];
            if (z == Verrouille || z == Capture) StashBalls();         // zone déjà utilisée
            else if (HasRule(R_DUPE) && IsCaught(enemySpecies)) { /* doublon : ignoré */ }
            else { z = EnCours; battleConsumes = true; dirty = true; }
        }
    }
    void OnBattleEnd()
    {
        RestoreBalls();
        if (battleConsumes && battleZone < O::ZONE_MAX)
        {
            int now = PartyCount();
            if (now > (int)partyBefore)
            {
                g.zones[battleZone] = Capture;
                Mon m;
                if (LoadMon(PartySlot(now - 1), m) && !m.empty)
                    MarkCaught(U16(m.d + O::PK7_SPECIES));
            }
            else g.zones[battleZone] = Verrouille; // fuite / KO / capture en boîte -> corriger via Outils
            dirty = true;
        }
        if (HasRule(R_CAP))   ApplyLevelCap();
        if (HasRule(R_PERMA)) ApplyPermadeath();
        dirty = true;
    }

    // ================== Palier / Level Cap automatique ==================
    constexpr u8  STAGE_CUSTOM = 255;
    constexpr int kNumCaps = C::kCount;

    void SetStage(int s)
    {
        if (s < 0) s = 0;
        if (s >= kNumCaps) s = kNumCaps - 1;
        g.stage = (u8)s; g.levelCap = C::kStages[s].cap; dirty = true;
    }
    // Lit les drapeaux d'histoire configurés ; renvoie le palier correspondant,
    // ou -1 si aucun drapeau n'est configuré ou actif.
    int StageFromFlags()
    {
        int best = -1;
        for (int i = 0; i < kNumCaps; i++)
        {
            if (!C::kStages[i].flagAddr) continue;
            u8 v = 0;
            if (Process::Read8(C::kStages[i].flagAddr, v) && (v & C::kStages[i].flagMask))
                best = i + 1;                 // palier i vaincu -> palier i+1
        }
        return best;
    }
    // Ne fait jamais redescendre le palier, et respecte un niveau personnalisé.
    void AutoStage()
    {
        if (g.stage == STAGE_CUSTOM) return;
        int s = StageFromFlags();
        if (s > (int)g.stage) SetStage(s);
    }

    // ================== Moteur (appelé chaque frame) ==================
    void Engine(MenuEntry *)
    {
        if (!O::Ready()) return;
        bool inB = InBattle();

        if (firstFrame)
        {
            firstFrame = false;
            if (!inB) RestoreBalls();      // récupération après un arrêt brutal
        }
        if (!inB) Process::Read16(O::ZONE_ID, zoneOutside);

        if (inB && !wasInBattle)       { pendingEnd = 0; OnBattleStart(); }
        else if (!inB && wasInBattle)  { pendingEnd = 90; }            // ~1,5 s de stabilisation
        wasInBattle = inB;

        if (pendingEnd > 0 && --pendingEnd == 0 && !inB) OnBattleEnd();

        if (HasRule(R_SET) && O::CFG_BATTLE_STYLE)
            Process::Write8(O::CFG_BATTLE_STYLE, O::STYLE_SET_VALUE);

        static int tick = 0;
        if (++tick % 30 == 0) AutoStage();        // ~2 fois par seconde

        if (CurrentRules() != g.rules) dirty = true;
        if (dirty && --saveCooldown <= 0) { SaveNow(); saveCooldown = 120; }
    }

    // ================== Callbacks de menu ==================
    void Dummy(MenuEntry *) {}

    void ChooseCap(MenuEntry *)
    {
        StringVector opts;
        for (int i = 0; i < kNumCaps; i++)
            opts.push_back(Utils::Format("Niv. %d - %s", C::kStages[i].cap, C::kStages[i].label));
        opts.push_back("Personnalisé...");
        Keyboard kb("Limite de niveau :", opts);
        int c = kb.Open();
        if (c < 0) return;
        if (c < kNumCaps) SetStage(c);
        else
        {
            u8 v = g.levelCap;
            if (Keyboard("Niveau max (1-100) :").Open(v, v) == 0) { g.levelCap = v ? v : 1; g.stage = STAGE_CUSTOM; }
        }
        dirty = true;
    }
    void ApplyDeathNow(MenuEntry *)
    {
        if (!O::Ready()) { MessageBox("Offsets non configurés.")(); return; }
        ApplyPermadeath();
    }
    // Repasse en palier standard le plus proche (utile en sortant d'un niveau personnalisé)
    int NearestStage()
    {
        if (g.stage != STAGE_CUSTOM) return g.stage;
        for (int i = 0; i < kNumCaps; i++) if (C::kStages[i].cap >= g.levelCap) return i;
        return kNumCaps - 1;
    }
    void NextStage(MenuEntry *) { SetStage(g.stage == STAGE_CUSTOM ? NearestStage() : g.stage + 1); }
    void PrevStage(MenuEntry *) { SetStage(NearestStage() - 1); }
    void EditZone(MenuEntry *)
    {
        StringVector o = {"Libre", "Verrouillée", "Capturée"};
        int c = Keyboard(Utils::Format("Zone #%d :", zoneOutside), o).Open();
        if (c >= 0 && zoneOutside < O::ZONE_MAX) { g.zones[zoneOutside] = (u8)c; dirty = true; }
    }
    void ResetRun(MenuEntry *)
    {
        if (!(MessageBox("Réinitialiser", "Effacer zones, morts et lignées ?", DialogType::DialogYesNo))()) return;
        memset(g.zones, 0, sizeof g.zones); memset(g.caught, 0, sizeof g.caught);
        g.deaths = 0; dirty = true;
    }
    void Diag(MenuEntry *)
    {
        u8 pc = 0, ib = 0, bt = 0; u16 z = 0, sp = 0, hp = 0;
        Process::Read8(O::PARTY_COUNT, pc); Process::Read8(O::IN_BATTLE, ib);
        Process::Read8(O::BATTLE_TYPE, bt); Process::Read16(O::ZONE_ID, z);
        Mon m; bool ok = O::PARTY_BASE && LoadMon(PartySlot(0), m) && !m.empty;
        if (ok) { sp = U16(m.d + O::PK7_SPECIES); hp = U16(m.d + O::PK7_HP); }
        MessageBox("Diagnostic", Utils::Format(
            "Offsets OK : %s\nEquipe : %d\nZone : %d\nCombat : %d (type %d)\n"
            "Slot0 : espece %d, PV %d, %s\nPalier : %d/%d (cap %d)",
            O::Ready() ? "oui" : "NON", pc, z, ib, bt, sp, hp,
            ok ? (m.enc ? "chiffre" : "clair") : "-",
            g.stage == STAGE_CUSTOM ? 0 : g.stage + 1, kNumCaps, g.levelCap))();
    }
}

// ================== API publique ==================
void Init() { Load(); }
void Save() { SaveNow(); }

void BuildMenu(PluginMenu &menu)
{
    eEngine = new MenuEntry("Moteur Nuzlocke (laisser ON)", Engine, "Surveille combats, zones, morts.");
    ePerma  = new MenuEntry("Mort définitive", Dummy, "PV=0 après combat : envoi Boîte 32.");
    eCap    = new MenuEntry("Limite de niveau", Dummy, ChooseCap, "Gèle l'XP au niveau max. Auto si les drapeaux de progression sont configurés.");
    eOne    = new MenuEntry("1 capture par zone", Dummy, "Verrouille la zone après la 1ère rencontre.");
    eDupe   = new MenuEntry("Clause des doublons", Dummy, "Ignore une rencontre déjà capturée (lignée).");
    eSet    = new MenuEntry("Mode Défini forcé", Dummy, "Force le style de combat 'Défini'.");

    MenuFolder *rules = new MenuFolder("Règles");
    *rules += ePerma; *rules += eCap; *rules += eOne; *rules += eDupe; *rules += eSet;

    MenuFolder *tools = new MenuFolder("Outils");
    *tools += new MenuEntry("Appliquer la mort maintenant", nullptr, ApplyDeathNow);
    *tools += new MenuEntry("Palier de niveau suivant", nullptr, NextStage);
    *tools += new MenuEntry("Palier de niveau précédent", nullptr, PrevStage);
    *tools += new MenuEntry("Modifier statut de la zone", nullptr, EditZone);
    *tools += new MenuEntry("Diagnostic des offsets", nullptr, Diag);
    *tools += new MenuEntry("Réinitialiser le run", nullptr, ResetRun);

    menu += eEngine; menu += rules; menu += tools;

    // Restauration de l'état des règles
    eEngine->Enable();
    if (g.rules & R_PERMA) ePerma->Enable();
    if (g.rules & R_CAP)   eCap->Enable();
    if (g.rules & R_ONE)   eOne->Enable();
    if (g.rules & R_DUPE)  eDupe->Enable();
    if (g.rules & R_SET)   eSet->Enable();
}

bool Hud(const Screen &s)
{
    if (!s.IsTop) return false;
    const char *st[] = {"Libre", "Verrouillé", "Capturé", "En cours"};
    u8 z = zoneOutside < O::ZONE_MAX ? g.zones[zoneOutside] : 0;
    std::string cap = (g.rules & R_CAP) ? Utils::Format("Cap:%d", g.levelCap) : "Cap:--";
    s.Draw(Utils::Format("%s | Zone %d: %s | Morts:%d", cap.c_str(), zoneOutside, st[z & 3], g.deaths),
           4, 4, Color::White, Color::Black);
    if ((g.rules & R_CAP) && g.stage < kNumCaps)
        s.Draw(Utils::Format("Objectif : %s", C::kStages[g.stage].label), 4, 16, Color::White, Color::Black);
    return true;
}
}
