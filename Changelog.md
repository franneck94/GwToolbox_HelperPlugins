# Changelog

Refer to the [documentation](https://franneck94.github.io/GwToolbox_HelperPlugins/).

## Features are

- Smart Chat Commands (better useskill e.g. for dhuum fight)
- UW Helper: Ranger, Mesmer, Emo and DB
- Hero Window, Hero Smart Skills

## 2.0.0

- New plugin Smart Dagger: Blocks key presses of dagger attacks that cannot follow the last attack on your target (#22)
- Hero Window: Scatters the heroes in fights, can be turned off in the settings (#21)
- Smart SoS: The hero walks close enough to the enemies, such that the spirits reach the center of the group (#20)
- Smart ST: The hero walks close enough to you, such that the party is inside the spirit range (#15)
- Smart Splinter: Heroes do not cast it twice at the same time anymore (#10)
- Smart Splinter: While you have splinter weapon and at least 15% health, the weapon spells of your heroes are disabled, can be turned off in the settings (#10)
- Smart SoS and Smart ST: Dead enemies are not counted anymore
- Works with GWToolbox 8.34 (GWCA 4.8.10). The plugins only work with the GWToolbox release they were built for
- Fixed game freeze when closing GWToolbox (`/tb close`) or unloading a plugin
- Fixed that unloading one plugin stopped GWToolbox and all other plugins
- Fixed crashes due to callbacks that were still active after a plugin was unloaded
- Fixed crash when using `/tb` without arguments
- Hero Window: Does not send the unflag command every frame anymore while an enemy is targeted
- Smart Chat Commands: `/use` and `/dhuum` are working again
- Settings are now stored as JSON, old ini settings are still loaded
- Dont run the Update function of the hero helpers, if no heros are in the party

## 1.1.0 - 1.0.0

- Hero Window:
  - Heros will follow the player with smart flagging and a maximal fall-back uptime, when following activated or player pings distant target
  - Set all heros behaviour with one click
  - Spike players target with one click
  - Scatter the heros in fights: BiP, SoS, ST and monks in the backline, mesmers in the middle, player in front
- Smart BiP
  - The player regardless of the weapon when low energy (see the doc for the logic)
- Smart ST
  - Use Shelter and Union when in fight if not already present
  - The hero walks close enough to you, such that everyone within spellcast range + 500 of you is protected
- Smart SoS:
  - Use SoS when in fight if not all three spirits are already present
  - The hero walks close enough to the enemies, such that the spirits reach the center of the enemy group
- Smart splinter
  - Use splinter weapon on the player if melee attacker and is attacking multiple enemies
  - Ritualist heroes do not replace it with another weapon spell, except you are below 15% health
- Smart vigorous spirit
  - Use vigorous spirit on the player if melee attacker and is attacking
- Smart honor
  - IMPORTANT: Disable the skill in the hero window
- Smart condition and hex removal
  - Immediatly shatter important hexes on the player
  - Immediatly remove important conditions on the player
- Smart hero rupting
  - Mesmer heros will rupt important enemy skills
- Smart dagger
  - Blocks dagger attacks that cannot follow the last attack on your target, e.g. a dual attack without an off-hand attack

Note: For a full list of hexes, conditions and skills to rupt look into the documentation
