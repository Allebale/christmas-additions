# Christmas Additions

A mod for the Super Mario Sunshine PC port that brings Christmas to Isle Delfino. Every part can be
switched on or off in the game's Mods menu.

- Piantas wear Santa hats (their own hats and leaf hair come off) and winter colours
- Strollin' Stu stacks become snowmen, with top hats, coal faces and carrot noses
- Falling snow, and white footprints and snow puffs in snowy levels
- Yoshi is Rudolph the red-nosed reindeer, with antlers and a glowing nose
- Mario can dress as Santa or as an elf, with an optional beard and no moustache
- FLUDD comes wrapped for Christmas, and can throw snowballs (off by default)
- Coming back out of a level's door starts Mario beside it

## Install

Download the zip from the latest release and unzip it into the game's `mods/` folder.

The zip brings Christmas Mountain with it (`levels/christmas-mountain.smsworld`, the World editor level file).
SMS Launcher, with the mod installed from its Mods page, builds the level from your own disc when you play: it
shows on the Levels page as the mod's, is put away while the mod is switched off and goes with it. The release
build takes the level from a release of Allebale/Allebale-SMS-Levels (`tools/fetch-levels.sh`, `LEVELS_TAG`);
run that script to have it in a local build too.
A release made by hand, with a zip built elsewhere, gets the level put in its zip when its tag's build
finishes (`tools/release-levels.sh`); a zip that has it already is left as it is.

## Needs

A game with `api->parts`: Super Mario Sunshine Remastered, or its `snowman-enemy` build. Without it the
mod loads but leaves the hats, clothes and snowmen out.

## Build

```
cmake -B build -S .
cmake --build build
```

The SDK it builds against is in `sdk/`.
