# AutoSortingFrameworkNG (SKSE)

Source code of **Auto Sorting Framework NG**, an SKSE framework for Skyrim Special Edition (1.5.97)
and Anniversary Edition (1.6.x). It sorts the player inventory into placed containers by INI rules,
when a Papyrus script asks for it. Nothing runs in the background.

Download the ready-to-use mod on Nexus Mods:
https://www.nexusmods.com/skyrimspecialedition/mods/172982

## Papyrus

```papyrus
AutoSortingFrameworkNG.SortAll("MyProfile")                        ; all subprofiles of config.ini
AutoSortingFrameworkNG.SortProfile("MyProfile", "Weapons")         ; one subprofile
AutoSortingFrameworkNG.SortSubProfiles("MyProfile", "Armor,Food")  ; several, in order
```

The script is in `papyrus/AutoSortingFrameworkNG.psc`.

## Profiles

`Data\SKSE\Plugins\AutoSortingFrameworkNG\Profiles\<profile>\`

- `config.ini`: `[General] SubProfiles = A,B,C` (run left to right)
- one INI per subprofile:

```ini
[Target]
Plugin = MyHouse.esp
ChestFormID = 0x000801  ; local FormID of the container reference
[Rules]
MaxItems = -1           ; -1 = no limit
Enchanted = -1          ; -1 any, 0 not enchanted, 1 enchanted only
SkipEquipped = 1
SkipHotkey = 1
IncludeFormTypes = Armor
IncludeKeywords = ...   ExcludeKeywords = ...   AddKeywords = ...
IncludeForms = 0x12EB7~Skyrim.esm   ExcludeForms = ...   AddForms = ...
IncludeNameContains = ...   ExcludeNameContains = ...   AddNameContains = ...
```

Exclude wins over everything. All Include conditions must match. An Add match lets an item through
even if Include failed. Quest items never move. Items that were equipped before sorting are equipped
again afterwards. Example profile: `data/SKSE/Plugins/AutoSortingFrameworkNG/Profiles/Example`.

Debug logging: `Data\SKSE\Plugins\AutoSortingFrameworkNG.ini`, `[Debug]`, log in
`Documents\My Games\Skyrim Special Edition\SKSE\AutoSortingFrameworkNG.log`.

## Building

Requirements: [xmake](https://xmake.io) 3.x, Visual Studio 2022 (MSVC, C++23).

```bat
git clone -b ng https://github.com/alandtse/CommonLibVR.git lib/commonlibsse-ng
git clone https://github.com/powerof3/ClibUtil.git ClibUtil
git clone https://github.com/herumi/xbyak.git xbyak
xmake f -p windows -a x64 -m release --skyrim_se=y --skyrim_ae=y --skyrim_vr=n
xmake
```

The DLL is in `build/windows/x64/release/AutoSortingFrameworkNG.dll` and runs on SE 1.5.97 and AE 1.6.x.
For VR use `--skyrim_se=n --skyrim_ae=n --skyrim_vr=y`.

## Credits

CommonLibSSE-NG contributors (CharmedBaryon, alandtse and others), SKSE team, meh321 (Address Library),
powerof3 (ClibUtil), herumi (xbyak).

## License

GNU General Public License v3.0, see `LICENSE`. The plugin is built with CommonLibSSE-NG (GPL-3.0).
Copyright (C) 2026 lencevioX.
