# Halo 3 - Topher's Mod

[![Buy me a coffee](https://img.shields.io/badge/Buy%20me%20a%20coffee-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/xtopher)

An **Android** mod of [summers-aaron's Halo 3 port](https://github.com/summers-aaron/halo-3), made to be played with a **controller**. It adds aiming down sights, gyro aiming, controller rumble, device vibration, sprint, recoil, louder and more realistic gunfire, a better flashlight, and more control over how the game feels. Nearly all of it can be changed or turned off in the in-game settings.

It is built on the official Android v0.13.5 app, and installs next to it. The mod is for Android only. No game files are included: you need your own Halo 3 disc, as with the original.

This is an unofficial fan project. All credit for the port itself goes to the [original project](https://github.com/summers-aaron/halo-3). Its page covers everything about the port itself.

![Raising the Assault Rifle to aim down its sights, and firing a burst](port/packaging/android/custom/images/aim-down-sights.gif)

## Download

Get the APK from the [releases page](https://github.com/xTopher1049/Halo3-TophersMod/releases/latest) and install it on your Android device. That is all you need besides your own Halo 3 disc; the setup screen imports it. When there is a newer version, the main menu asks whether to install it; the launcher can too.

## What the mod adds

### Aiming down sights
- **Hold LT to aim.** All ten guns without a scope come up to your eye, with the sights on the crosshair.
- **Zoom:** 1.7x for pistols and 2x for the other guns without a scope.
- **While aiming:** you walk 50% slower, the gun is held steadier and the edges of the screen blur.
- **Truer shots:** 30% less spread and 30% more range with guns that have no scope. The reticle gets smaller to show it.
- **Aim assist reaches 30% farther too,** with every gun, and the reticle turns red from that much farther away. With an Assault Rifle that is about 30 m instead of 23 m.
- **Scoped guns** use LT too. On the Sniper Rifle and Beam Rifle, a light pull gives 5x and a full pull 10x. On triggers that are only on or off, click the right stick to switch.
- **Moved buttons:** right stick click is the helmet's 2x zoom, and grenades are on LB. Dual wielding is off while this setting is on.
- **Recoil:** your aim climbs with each shot, half as much from the hip. Not for guns with a scope.

### Gyro aiming
Hold LT to bring up the sights, get close with the stick, then tilt the device that last little bit onto a helmet.

- **Aiming, Always or Off:** by default, moving the device does nothing until you hold LT. Always keeps it on all the time, in vehicles too. The stick works either way.
- **Steady:** it slows down as scopes zoom in and ignores small hand shake.
- **Your own feel:** Gyro Horizontal and Gyro Vertical are separate, up to 300%, and Invert Gyro flips either one or both.
- **Calibrate Zero Point:** if your aim slowly drifts by itself, this finds out by how much and takes it out. Put the device down on a stable surface and it does the rest in a few seconds.

The setting is Gyro Aiming, under Game Controls. With it off, the other gyro settings are hidden.

### Rumble and vibration
Halo sends out rumble as you play, but on Android it went nowhere. The mod passes it on.

- **USB controllers:** rumble goes straight to your controller, with no root and no extra apps, up to 200%. It works with USB controllers in Xbox mode, and was tested with the GameSir G8+ MFi. On that one, hold the 3-line and 3-dot buttons until the light turns green, then allow USB access.
- **Bluetooth controllers:** they rumble too, if Android supports it for that controller. Tested with an Xbox One controller on the AYN Odin 3.
- **Split screen:** each player's own controller rumbles.
- **Device:** your phone, tablet or handheld vibrates too. It needs a vibration motor.

**Each gun feels different.** 16 guns have a rumble of their own: a Needler ticks, a Magnum snaps, a Shotgun thumps and a Rocket Launcher shakes. Turrets, vehicles, melee and hits you take feel as before.

One setting under Game Controls, Vibration, picks Device, Controller, Both or Off. It is on Both by default. Each has its own strength below it, and you feel a short buzz when you change them. On Both, the device stays still while Player 1 plays on a Bluetooth controller that rumbles. If one says Not Found, the mod can't find that controller or motor.

### Magnum
- **Faster:** up to 5 shots a second, up from about 2. It still fires one bullet per trigger pull.
- **Less accurate the faster you fire:** each quick shot strays a little more, and the reticle grows to show it. Pause for half a second and it is fully accurate again. At the old pace it is as accurate as ever.
- **Animation:** it speeds up to keep pace with your shots.

This one is always on, and only for players. Enemies and marines fire their Magnums as before.

### Reticle
- **Reticle Growth:** the reticle grows as your gun gets less accurate and shrinks back as it recovers. **This isn't a made-up animation.** Halo 3's own code already tracks how far each gun's shots can stray, moment to moment, and uses it for every bullet you fire. The original just never showed you. The mod reads that same live value and sizes the reticle to match, on the same scale for every gun: holding the trigger on an Assault Rifle nearly doubles it, while a Battle Rifle's barely moves. It only changes what you see. On by default.
- **Reticle Size:** 50 to 200%. Scopes stay as they are.
- **Centered Crosshair:** Halo 3 has the crosshair below the middle of the screen. This puts it in the exact middle, with your gun and scopes lined up to match. On foot only, and off by default.

All three are under Display. They only change what you see, so players in one game can choose differently.

### Bots
- **Eight difficulty levels** instead of five: Recruit, Easy, Casual, Normal, Heroic, Legendary, Mythic and Nightmare.
- **They miss more:** the original bots hit almost every shot, even on Normal. Now each level is a real step, from about 1 in 20 shots at 25 m on Recruit to nearly all on Legendary. Nightmare still has the original aim.
- **Normal is the default,** and the game remembers the level you choose.
- **More than two teams:** put bots on any team the map and game type allow, up to eight.
- **Different armor:** each bot wears one of 12 matching sets, instead of all looking the same.

The setting is Bot Difficulty, under Bots in a custom game's options. You can also give each bot its own level. Only the host's choice counts. These are the multiplayer bots; the campaign's enemies are as before.

### Armor
**Unlock All Armor** lets you wear every piece in multiplayer, earned or not. It doesn't touch your achievements or progress. It is on by default, under General.

### Button layouts
**CUSTOM 1 and CUSTOM 2** are layouts you make yourself. They come after the game's own six, under Game Controls, Button Layout. Each starts as a copy of the layout you use now.

- **On foot and vehicles are separate,** so one button can do different things in each.
- **Two buttons for one action:** press A on an action and then the button you want. Do it again to add a second one. X clears an action, and Y resets them all.
- **Aim and Sprint** can have buttons of their own while those settings are on. An action without a button shows in red.
- **The picture is right:** on every layout, it shows what each button does with your aiming and sprint settings. X switches it between on foot and vehicles.
- **Back buttons:** they work if your controller sends them to Android, such as M1 and M2 on the AYN Odin. They are for the first player, and only in CUSTOM 1 and 2.

Some controllers' back buttons can only copy another button, such as those on the GameSir G8+ MFi. Set them to copy one the game doesn't use, like D-pad Down, then add that to an action in CUSTOM 1 or 2.

### Movement and controls

![Sprinting through the jungle with the gun lowered](port/packaging/android/custom/images/sprint.gif)

- **Sprint:** click the left stick while running for 35% more speed. The gun drops, the view widens and moves with each step, footsteps get louder, and your gear rattles: loose ammo, a holstered pistol or a bit of metal, at random.
- **Stick dead zones:** left and right, 0 to 50% in steps of 1%.
- **Aim style:** Halo 3, or one that turns, sticks and bends bullets the way Halo CE does.
- **Assault Rifle single shots:** a short pause after the first bullet makes it easier to fire just one.

### Flashlight

![The rifle's spotlight coming on in the dark](port/packaging/android/custom/images/flashlight.gif)

The original flashlight is one plain light. The realistic one is two, on the same button:

- **Helmet light:** tap for a soft, wide light that covers what is right around you.
- **Weapon Spotlight:** hold for a narrow, bright high-intensity beam mounted on the Assault Rifle or Shotgun. It points where the barrel points, so it swings away when you reload.

You can use either one or both. They also behave more like real lights:

- **Color:** the spotlight is a warm 3700 K, like an older flashlight bulb. The helmet light keeps the game's own cooler color.
- **Distance:** the beam is strongest up close and fades the farther it reaches.
- **Daylight:** the Gun Spotlight barely shows in bright places and stands out in the dark.

It is on by default. To go back to the original, set Flashlight to Original under Graphics. If you have changed any setting in an older version, yours may still be on Original.

### Frame timing and VSync
A steady 60 on the FPS counter can still stutter, if some frames stay on screen longer than others. The mod reworks how the game times its frames, so each one is shown for as long as the next.

- **One clock:** the game keeps time with a simulated Xbox signal that knew nothing of your screen. Now the game, the drawing and the screen all go by the same beat.
- **Less input delay:** each frame starts as late as it safely can, so it shows your latest input. 60 Hz screens gain the most.
- **Below your FPS cap as well:** when your device can't reach the cap, frames no longer wait in line for the GPU. In my tests with a simulated GPU, that cut the delay by about half at 30 to 45 FPS, at nearly the same frame rate.
- **The right refresh rate:** it asks your screen for a rate that your FPS cap fits into evenly. On Android 13 and newer it also uses Android's exact frame times.

VSync, under Display, has three settings:

- **Auto:** in step with the screen while your device keeps up, and free when it can't. This is the default, and best with an FPS cap of 60.
- **On:** always even. If your device can't keep up, it drops to the next steady rate, such as 60 or 40 on a 120 Hz screen.
- **Off:** never waits for the screen. With an FPS cap, frames still come at an even pace.

### Graphics
- **Field of view:** 60 to 120. The default is 85; the original is 70.
- **Weapon size:** scales with the field of view by default, or stays at one size, from 50 to 150%.
- **FPS meter:** shows the frame rate in the corner of the screen, alone or with a graph of how long each frame took over the last 3 seconds. It is off by default, under Display.

### Sound
Other people's guns change with distance, the way real ones do:

- **Tone:** close shots are sharp. Farther away the high end fades and you mostly hear a low thump.
- **Delay:** sound travels at its real speed, so you see a distant muzzle flash before you hear the shot.
- **Echo:** distant shots leave a rolling echo that takes about two seconds to fade.
- **Walls:** guns behind cover sound more muffled.
- **Range:** gunfire can be heard from about 335 m, up from 213 m.

The effect starts at 15 m. The setting is called Enhanced Weapon Effects. You can turn it up to 10x, or off.

**Louder Weapons** goes from 1x to 10x, for everyone's guns and for your own reloading and handling. Your guns stay 40% louder than other people's. The Spiker gets an extra 30%, since it was quieter than the rest.

**Music, dialogue and footsteps** each have their own volume, 0 to 200%.

### Profiles and the Guide
The port has its own version of the Xbox Guide, but it needed a button most Android devices don't have. Now **Y opens it**: in the main menu, in lobbies, and in the Start menu while you play. It has your profiles, friends, lobby codes and SlopBox Live.

- **Change Name:** in the Guide, open Profiles, pick a player and choose Change Name. It is the name other players see, and your saves and progress stay as they are. The first time you are in a multiplayer lobby, the game asks for it.
- **Four player spots:** Profiles shows all four players, so you can see who is signed in where and choose a profile for each.
- **Last profile:** the game starts with the profile you used last.

### Menus and launcher
- LB and RB switch tabs in the Start menu, in the main menu and while you play.
- What's New shows what changed, once after each update. Press X in Settings to see it again.
- Start and Resume Solo Game are only for the player who presses A, even with other profiles signed in. Co-op starts from Campaign.
- Leaving a campaign level fades to black and back in under half a second, down from about four.
- Exit Game in the main menu, and "Really exit?" on B or Back.
- Yes is highlighted first for End Game and Save and Quit.
- Settings pages show 10 rows instead of 7.
- The settings are in the launcher too, and its page shrinks so that most of it fits on one screen.
- Updates come from this repository.
- Skip the intro videos, or go straight into the game past the launcher.

### Playing together
Everyone should run this same version and use the same Aim Style.

- **Split screen:** aiming down sights, sprint, rumble and the realistic flashlight work for each player on their own.
- **Notifications:** pulling them down in a multiplayer game no longer freezes it for everyone.

## Support

Like my work? [Buy me a coffee!](https://buymeacoffee.com/xtopher) ☕ Got an idea to make it better? I'm open to suggestions.

Tips go to me for the mod, not to the original project.

## Building it yourself

Only for those who want to change the mod; to play, use the download above. The source and the steps are in [`port/packaging/android/custom`](port/packaging/android/custom/README.md).
