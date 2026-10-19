# Composants et systèmes de l'engine

Référence pour toute l'équipe (engine, serveur, client). Le catalogue des composants est **partagé** : client et serveur utilisent exactement les mêmes définitions, sans dépendance à SFML.

## 1. Conventions

### Unités (à respecter partout)

| Grandeur | Unité | Remarque |
| --- | --- | --- |
| Position | pixels | Origine en haut à gauche du rectangle de l'entité |
| Axe Y | vers le bas | `+y` = descendre, un saut a donc une vitesse `y` négative |
| Vitesse | px/s | |
| Accélération | px/s² | |
| Temps | secondes | `r.dt()` est en secondes |

### Includes

Tous les chemins sont relatifs au dossier `include/`. Pas de `../` ni de `include/` dans les chemins.

```cpp
#include "engine/ecs/registry.hpp"
#include "components/components.hpp"
```

Compilation : `clang++ -std=c++20 -Iinclude ...` (en CMake : `target_include_directories(engine PUBLIC include)`).

### Règles d'architecture

- Un système ne lit que `r.dt()` pour le temps. Il ne crée jamais de timer. Le timer (`fixed_timestep`) vit dans la boucle principale, qui appelle `run_systems(dt)`.
- Le moteur ne dépend pas de SFML. Les touches du clavier sont lues côté client uniquement.
- Le serveur decide décide du résultat final (dégâts, KO, collisions).

## 2. Composants

Tous dans `namespace component`, fichier `components/components.hpp`.

### Mouvement et physique

| Composant | Champs | Description |
| --- | --- | --- |
| `position` | `vec2 p` | Position en px, coin haut-gauche |
| `velocity` | `vec2 v` | Vitesse en px/s |
| `gravity_scale` | `float scale` | Multiplicateur de gravité : `1` joueur, `0` projectile droit |
| `grounded` | `bool grounded` | Vrai si l'entité est posée sur un solide. Recalculé à chaque tick par les collisions |

### Collisions

| Composant | Champs | Description |
| --- | --- | --- |
| `collider` | (vide) | Marqueur : l'entité participe aux collisions |
| `hit_box` | `vec2 size`, `vec2 offset` | Taille (largeur, hauteur) en px et décalage par rapport à `position` |
| `solid` | `bool is_solid` | Obstacle (sol, mur) |
| `one_way` | `bool is_one_way` | Plateforme traversable par le bas, bloquante seulement par le haut |
| `arena_bounds` | `vec2 min`, `vec2 max` | Zone de jeu en px. Sortir de la zone = KO |

### Joueur et combat

| Composant | Champs | Description |
| --- | --- | --- |
| `state` | `player_state state` | État courant (voir ci-dessous) |
| `lives` | `int lives` | Vies restantes |
| `damage` | `float percentage` | Pourcentage de dégâts cumulés |
| `owner` | `std::size_t id` | Id de l'entité propriétaire (ex : le joueur qui a tiré le projectile) |
| `lifetime` | `float live_time` | Secondes restantes avant destruction |

`player_state` : `ATTACK`, `SPECIAL_ATTACK`, `HIT`, `JUMP`, `SHIELD`, `FALLING`, `ON_GROUND`.

### Contrôle

| Composant | Champs | Description |
| --- | --- | --- |
| `input_actions` | `left`, `right`, `down`, `jump`, `attack`, `special`, `shield` (bool) | Intentions du joueur pour ce tick |
| `move_stats` | `float run_speed` (px/s), `float jump_speed` (px/s) | Paramètres de déplacement. Valeurs par défaut : 400 et 900 |

**Qui remplit `input_actions` ?**

- Client : à partir du clavier, via sa config `key_bindings` (SFML, côté client uniquement).
- Serveur : à partir des paquets reçus des joueurs.

## 3. Systèmes

Déclarés dans `engine/ecs/systems.hpp`, définis dans `engine/ecs/systems.cpp`.

| Système | Composants lus / écrits | Rôle |
| --- | --- | --- |
| `input_system` | lit `input_actions`, `move_stats`, `state`, `grounded` ; écrit `velocity` | Convertit les intentions en vitesse |
| `gravity_system` | lit `gravity_scale` ; écrit `velocity` | Ajoute la gravité à `v.y` |
| `position_system` | lit `velocity` ; écrit `position` | Déplace les entités |

### `input_system`

- `v.x = (right - left) * run_speed`.
- Le saut est une impulsion : `v.y = -jump_speed`, uniquement si `grounded` est vrai.
- Si `state == HIT`, le système ne touche à rien, pour ne pas écraser la vitesse de recul. Le système de dégâts met `HIT`, applique le recul, puis repasse l'état à `FALLING` après un délai.
- Si la touche de saut reste enfoncée, le joueur re-saute dès qu'il atterrit.

### `gravity_system`

- `v.y += GRAVITY * scale * dt`, puis plafonné par `MAX_FALL_SPEED` (vers le bas uniquement).
- Ne touche jamais à `v.x`.
- La gravité reste active au sol : la collision remet `v.y` à 0 et `grounded` à vrai à chaque tick.
- Constantes : `GRAVITY = 2000` px/s², `MAX_FALL_SPEED = 3000` px/s.

### `position_system`

- `p += v * dt`. Rien d'autre.

### Ordre d'exécution

```txt
input_system -> gravity_system -> position_system -> (collisions, à venir)
```

Le système de collisions déplacera l'axe X puis l'axe Y, résoudra contre les solides à chaque axe, et recalculera `grounded`. Il remplacera ou complétera `position_system`.

## 4. Utilisation

### Enregistrer les composants

```cpp
registry r;
r.register_component<component::position>();
r.register_component<component::velocity>();
r.register_component<component::gravity_scale>();
// ... un appel par composant utilisé
```

Un composant non enregistré lève une `std::out_of_range` au premier accès.

### Enregistrer les systèmes

```cpp
r.add_system<component::input_actions, component::move_stats,
             component::state, component::grounded,
             component::velocity>(input_system);
r.add_system<component::velocity, component::gravity_scale>(gravity_system);
r.add_system<component::position, component::velocity>(position_system);
```

Les types listés dans `add_system<...>` doivent correspondre, dans le même ordre, aux paramètres du système après le `registry &`.

### Créer un joueur

```cpp**Peuvent être modifiées.**
auto e = r.spawn_entity();
r.add_component(e, component::position{vec2{100.f, 100.f}});
r.add_component(e, component::velocity{});
r.add_component(e, component::gravity_scale{1.f});
r.add_component(e, component::grounded{});
r.add_component(e, component::state{});
r.add_component(e, component::move_stats{});
r.add_component(e, component::input_actions{});
```

Une entité n'est traitée par un système que si elle possède **tous** les composants demandés par ce système.

### Boucle principale (exemple)

```cpp
fixed_timestep timer(60.0);
while (running) {
    int steps = timer.advance();
    for (int i = 0; i < steps; ++i)
        r.run_systems(static_cast<float>(timer.dt()));
    r.run_render_systems(static_cast<float>(timer.alpha())); // client seulement
    timer.sleep();
}
```

## 5. Ajouter un composant ou un système

### Nouveau composant

1. L'ajouter dans `components/components.hpp` avec ses unités en commentaire.
2. L'ajouter à ce document.
3. L'enregistrer avec `register_component` là où le registry est créé.

### Nouveau système

1. Déclarer dans `systems.hpp`, définir dans `systems.cpp`.
2. Ne lire que `r.dt()` pour le temps, ne pas utiliser SFML.
3. Écrire un test dans `tests/test_systems.cpp`.
4. L'enregistrer avec `add_system` à la bonne place dans l'ordre d'exécution.
5. L'ajouter à ce document.

## 6. Tests (a venir)
