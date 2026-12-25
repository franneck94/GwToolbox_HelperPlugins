# Plugins for GWToolbox v1.1.1

Refer to the [documentation](https://franneck94.github.io/GwToolbox_HelperPlugins/).

## Features are

- Smart Chat Commands (better useskill e.g. for dhuum fight)
- UW Helper: Ranger, Mesmer, Emo and DB
- Hero Window, Hero Smart Skills

## Smart Hero Skills (This is really helpful for GWAMM'ing)

- Hero Window:
  - Heros will follow the player with smart flagging and a maximal fall-back uptime, when following activated or player pings distant target
  - Set all heros behaviour with one click
  - Spike players target with one click
- Smart BiP
  - The player regardless of the weapon when low energy (see the doc for the logic)
- Smart ST
  - Use Shelter and Union when in fight if not already present
- Smart SoS:
  - Use SoS whe in fight if not all three spirits are already present
- Smart splinter
  - Use splinter weapon on the player if melee attacker and is attacking multiple enemies
- Smart vigorous spirit
  - Use vigorous spirit on the player if melee attacker and is attacking
- Smart honor
  - IMPORTANT: Disable the skill in the hero window
- Smart condition and hex removal
  - Immediatly shatter important hexes on the player
  - Immediatly remove important conditions on the player
- Smart hero rupting
  - Mesmer heros will rupt important enemy skills

Note: For a full list of hexes, conditions and skills to rupt look into the documentation

## Changes compared to last release (1.1.0)

- Works with GWToolbox 8.34 (GWCA 4.8.10). The plugins only work with the GWToolbox release they were built for
- Fixed game freeze when closing GWToolbox (`/tb close`) or unloading a plugin
- Fixed that unloading one plugin stopped GWToolbox and all other plugins
- Fixed crashes due to callbacks that were still active after a plugin was unloaded
- Fixed crash when using `/tb` without arguments
- Hero Window: Does not send the unflag command every frame anymore while an enemy is targeted
- Smart Chat Commands: `/use` and `/dhuum` are working again
- Settings are now stored as JSON, old ini settings are still loaded
- Dont run the Update function of the hero helpers, if no heros are in the party
