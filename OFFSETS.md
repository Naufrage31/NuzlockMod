# Offsets mémoire – Pokémon Ultra-Lune (00040000001B5100)

Le plugin **ne touche à aucune adresse tant que `Offsets::Ready()` est faux**
(toutes les adresses valent `0` par défaut). Ce fichier explique comment les
trouver et comment les partager.

## Déjà connu (structure PK7, source PKHeX)
Taille boîte `0xE8`, équipe `0x104`. Espèce `0x08`, EXP `0x10`, niveau `0xEC`,
PV `0xF0`, PV max `0xF2`. Chiffrement géré par le plugin (auto-détecté).

## À trouver (menu CTRPF : Select → Outils → Recherche / Éditeur hexa)
| Constante | Méthode |
|---|---|
| `PARTY_BASE` | Chercher le niveau/EC du 1er Pokémon ; slots espacés de 0x104. |
| `PARTY_COUNT` | Octet égal à la taille d'équipe ; changer la taille (dépôt au PC), refiltrer. |
| `BOX_BASE` | Chercher l'espèce/EC du Pokémon boîte 1 slot 1 ; stride 0xE8. |
| `ZONE_ID` | u16 « inconnu » ; changer de zone → modifié, rester → inchangé ; répéter. |
| `IN_BATTLE` | u8 : 0 hors combat / 1 en combat. |
| `BATTLE_TYPE` | Comparer combat sauvage et dresseur. |
| `ENEMY_SPECIES` | Chercher le n° Pokédex de l'adversaire en combat sauvage. |
| `CFG_BATTLE_STYLE` | Basculer Options → Style de combat, recherche modifié/inchangé. |
| `BAG_BALLS` | Chercher la quantité de Poké Balls (format à vérifier). |

Utilise **Outils → Diagnostic des offsets** du plugin pour valider.

## Level Cap automatique (drapeaux de progression)
Chaque palier de `Includes/Caps.hpp` a deux champs `flagAddr` et `flagMask` : le drapeau
« ce palier est vaincu ». Quand il passe
à 1, le plafond passe automatiquement au palier suivant. Le palier ne redescend jamais
tout seul. À `flagAddr = 0`, le palier reste manuel (Outils → Palier suivant / précédent).

Pour trouver un drapeau : compare la mémoire juste avant et juste après avoir vaincu
le boss (Hex Editor / recherche « modifié » de CTRPF, ou comparaison de deux
sauvegardes avec les drapeaux d'événements de PKHeX), puis confirme avec une partie
où le boss n'est pas encore vaincu. Une valeur non testée ne doit pas être fusionnée.

## Contribuer
Ouvre une *issue* ou une *pull request* avec : version du jeu (1.0 / 1.2),
adresses trouvées, et la méthode de validation. Une valeur non testée ne doit
pas être fusionnée.
