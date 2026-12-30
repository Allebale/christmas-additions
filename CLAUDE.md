# Notes for Claude working on Christmas Additions

- Allebale's mod (house rules: see the fork's CLAUDE.md in Allebale/sms-pc-port-remastered: commit author,
  settings text, no variables named far or near, ask before releases).
- Needs api->parts: the game's `snowman-enemy` branch (Chase's port plus only api->parts, SDK fork branch
  `snowman-enemy`; the old Remastered-based one is `snowman-enemy-fallback`), or Remastered with the SDK `parts` branch.
  The mod finds the table by its magic either way. Everything Christmas lives here, never in the game (Chase's rule).

## Being made, one at a time (Allebale, Nov 19: "start now, one at a time")

Christmas Mountain got a Yoshi egg by the start, with a coconut, papaya, pineapple and banana beside it
(the game picks one of those outside Delfino Plaza; the egg only shows once Yoshi is freed in the Plaza).
Next, in order:

- **Yoshi as Rudolph**: done (1.2.4, Allebale: "looks great now"). Snow on his nose an option, Off. Built (1.2.1): brown via parts->yoshi_color; antlers, ears and a red nose made in
  yoshi_model.bmd's rest pose (Allebale sent yoshi.szs: jnt_head at 0 101 0, its x forward, y down, z left;
  null_nose 0 144 56; snout tip z 63; head top 168) and drawn on jnt_head. Materials: _mat_yo_body, _head,
  _nose (the nostrils), _mouse, _eye_L/R, _foot1_R (feet; (3) is the saddle), _hand1_R.
- **Santa Mario** and **Christmas FLUDD** (1.3.0, first try; Allebale sent mario.szs): tints by material
  (ma_mdl1: _mat_head shirt and overalls (one picture: red shirt, blue overalls), (2) his other, cyan shirt (not worn; Dec 17), (3)/(4) shoes, (5)/(6) gloves, (7) cap, (8) face; one
  atlas, and a tint name matches every name holding it, so all "_mat_head" then "_mat_head(" back), a Santa hat,
  belt, sleeve and trouser fur on jnt_head, jnt_waist, jnt_arm_R2/L2, jnt_leg_R2/L2 (rest frames in the
  source), a beard option (Off). FLUDD (wg_mdl1, on jnt_G_main): _mat_G_main red, froater(2) (the pump) green,
  froater(3) (handles) gold; the tank (_mat_G_main_tank, a drum along x -3..33 round y -40) wrapped in a gold
  ribbon with a bow and holly on its back (-y). The nozzles are models of their own, untouched. 1.3.1: his cap
  off under the Santa hat (player SMS_PLAYER_PART_CAP and parts->hide of _mat_head(7), game 251a788), and a
  no-moustache option. 1.4.0: the moustache really gone with the beard: its 31 vertices (a piece of its own
  in the face) folded to a point inside his head with parts->set_vertex (game 9877918), put back after; a
  skin-coloured cover only left a flesh moustache (Allebale).
- **FLUDD throws snowballs** (1.5.0, first try, option Off): SMS_EV_WATER_EMIT of the spray nozzle cancelled, a
  drop of the mod's own (water->emit, tag "SN", unseen) every 0.16 s, 1.9 times as fast, bigger, drawn as a
  snowball mesh; SMS_EV_WATER_LAND bursts it into snow puffs. Hits as water does, uses the tank (6 drops).
- **Piantas under the Santa hat** (1.7.0): their own hat (worn models "hat..." and "hw...") left off with
  api->parts' hide_worn, and the palm-leaf hair hidden with hide_joint ("yashi_jnt", "leafL_jnt",
  "leafR_jnt"; game 3818444, SDK 80f47b0). Allebale sent bianco0.szs: montemc/momc_model.bmd and
  montew/mow_model.bmd (materials _eye_mat, _fuku_mat (men), _hand_mat, _leafback_mat).

- **Coins as Christmas presents** (Allebale, Nov 25, option On): coins from SMS_EV_ITEM_SETUP drawn as presents
  (draw_triangles, all in one), the game's coin models hidden with parts->hide (shared: one call a kind); the HUD's
  coin and blue coin pictures ("c_ic", "d_ic") through parts->hud_picture (game b9a9a38, SDK 664da12). Markers
  ("Gingerbread N", "Bauble N") left out.

- **Shines as Christmas stars** (Nov 25, option On): SMS_EV_SHINE_SETUP's Shines drawn as a bevelled gold star
  (pale see-through once collected), their model hidden with parts->hide; the HUD's "s_ic" a star.
- **Santa** (Nov 25): an NPC named "Santa" (a Pianta), hidden (set_model_scale, hide_worn), Santa drawn there;
  his lines in the game's balloon (SmsEvTalk.text, game 1b23fca), wrapped by the mod to 20 characters.
- **Reindeer** (Nov 27): NPCs named "Reindeer Dasher" (Dancer, Prancer, Vixen, Comet, Cupid, Donner, Blitzen),
  hidden as Santa is; a reindeer drawn there (body, neck, head, tail: 4 models), facing the object's turn, breathing,
  looking about, grazing every 14 s, tail flicks, head to Mario when close; talked to, a line of what it does.
  Under the "santa" option. Christmas Mountain's stable has 6 (the generator's blocky ones gone).
- **Elves, the sleigh, gnome talk** (Nov 28): NPCs named "Elf N" / "Sitting elf N" (seat at kElfSeat 46) drawn
  as Mario-sized elves (odd green, even red; body and head models), invisible coins "Sleigh" / "Tipped sleigh"
  drawn as Santa's sleigh (tipped: on its side, sack and presents spilled); no collision (the level's hidden ground holds it:
  its unseen() check made 1150 over the foot, Dec 12, as the rays hit that from outside and it was not drawn). While a stage has "Gnome N"
  markers, Santa asks Mario to chase the gnomes off the roof, elves worry, NPCs named "Grumpy Pianta N" complain
  (their lines replaced). All under the "santa" option. Mesh has an optional frame (xf) for turned pieces.
  Christmas Mountain episode 1: tipped sleigh, Santa in the stable, elves and Piantas at the awnings,
  "Home elf N" in every cabin (they miss the castle).

- **The toy factory** (Dec 3, Santa's Workshop, under the "toys" option): markers on the belts "Saw N", "Press N",
  "Hammer N", "Sprayer N" (timed loops that hurt), "Assembly N" (two elves building toys piece by piece), "Magic tree N"
  (grows, felled, its log rolled onto the belt; falls the way it faces) and "Plastic pool N" (hot; a ladle pours blobs
  on the belt). What rides the belts goes Belt N to the belt starting at its end, sawn, stamped, built, painted, and
  falls off the last one into Santa's sack, in three lanes across, at 650 a second, hurting Mario to touch; the line starts full (prefillItems), at most kItemsMax (64). Editor looks
  in mod/editor (tools/editor-models.sh).

- **Julmust** (Dec 3): invisible coins "Julmust N" (any level) drawn as a bottle (no brand); touched, Mario runs faster
  for 60 s (option julmust_speed, percent, 75; a push along his facing in julmustTick) and it is back a minute later.

- **Teleports** (Dec 4): invisible coins "Teleport <id>" (optional reach: "Teleport 1 400") send Mario to "Teleport <id> exit"
  (optional facing: "Teleport 1 exit 90"; "Teleport 1 corner" a box way in, "Teleport 1 look" facing it, found by name, numbers to 999); src/teleports.h, the same file as the new Teleport Markers mod's
  (Allebale/teleport-markers, local only so far), which does them instead when it's loaded (core->is_loaded). Option "teleports", On.

- **Ice Cave hazards** (Dec 3): "Icicle N" (where it hangs from: shakes, drops and shatters on Mario under it, grows
  back in 4 s) and an object named "Freezing water" (that stage's water hurts at once and every second, whatever the
  cold_water setting). Christmas Mountain episode 4 ("The Ice Cave", Shine 6) opens the well down to it.

- **Ice hockey** (Dec 3): markers "Hockey center", "Hockey side", "Hockey end" (the oval rink), "Hockey goal 1/2" (goal
  mouths; 1 Mario's), "Hockey referee" (talk to the NPC there to start), a Shine named "Hockey Shine", NPCs "Goalie 1"/"Goalie 2" (Piantas in goal, moved by the mod, an elf hat and a
  bearskin on them). Mario and 2 elves
  and an elf goalie against 3 toy soldiers and a goalie, all the mod's own (hp), the puck too; 3 periods of 60 s (3 minutes, Allebale); faceoffs by timing (hkFo: a 3-2-1 count, 0.8 s each, then Go! and the drop; B within the soldier centre's 0.35-0.6 s wins it, B too early loses it; touching no longer wins); in a game
  B shoots (held: harder; swallowed in SMS_EV_PAD_READ while a game is on, so B talks before it; X was tried, Allebale wanted B); tackles on X again (Dec 11: a lunge; a soldier hit spins round twice, HPlayer.spin; by where it comes from, hkTackleFrom: from behind never, head on 80%, angled from the front 85%, alongside 80% and shoved toward the boards, pinned there if near; soldiers don't try from behind; NHL 94, Dec 12: X with the puck passes (to the elf most the way he faces), B held as a pass reaches him shoots it first time (one-timer), elves one-time Mario's passes near the goal (90%), soldiers each other's (60%), in their half one elf goes to the far post and one high in the slot; soldiers' lunges as Mario's, 1500 more for 0.25 s; the faceoff count 1.5 s); A held 5% faster for up to 2 s, then a rest (4 s from empty, less if let go early; a bar under the clock; A swallowed in a game, so no jumping); checks (skating into a
  player: as tackles by angle, never from behind, likelier the faster, one try a second) and tackles are NHL 94's big hits since Dec 12: knocked flat (hkKnockDown: over in 0.2 of the time, sliding, up in the last 0.3; 1.1 s + by strength), Mario knocked back (status 0x208B3, no harm); soldiers check Mario whenever near and go at him; NHL 94's pace (Dec 12): elves 1270, soldiers 1060, Mario a fifth faster (a push), wide glides (2.3), the puck slower to stop; stealing by skating into the carrier or the puck (0.35 + speed/2400, max 0.85); goalies slow across (620) and reach less sliding (the deke), soldiers deke too; rebounds off the pads (0.35 + speed/9000); Mario's shot aimed at the goal mouth along his facing (hkAim, a red ring there), the pass's elf marked (a yellow arrow); overtime, sudden death, till a goal; a setting "hockey_difficulty" (Very easy, Easy, Normal, Hard, Very hard; hkD: Very easy as it was when Allebale won 10 - 4, Normal what was Hard, Very hard the default (Allebale, Dec 12), past it the same ratio again each step; in a match Mario is put back on the ice when just outside the boards: the level's white boards were inside out, walked through from the ice, and he was stuck behind them; fixed in the level, 119); an arrow at the screen's edge to the puck when it's off the screen (hkPuckArrow, camera->world_to_canvas); the goals narrower (kHkW 350; the level's frames 0.78 wide) and the rink 600 longer at its far end (level 120, /tmp/sw/rinkgrow.py: its middle z 3600 -> 3900, 3700 to its ends, the goals 300 on with the markings: 950 behind each goal): the soldiers' speed, tackles, stealing and keeping the puck, shots, one-timers, their goalie's reach, speed across and rebounds, the faceoff's window; the elves pass up to Mario when he's 900+ away on the soldiers' half with no soldier in the way; skates on all, Mario glides (the
  ice option's glide on), skate marks on the ice, FLUDD off in such a stage (set_fludd, back on leaving). Christmas Mountain
  episode 5 ("The Big Hockey Game", Shine 8).

- **Level hazards** (Dec 5, for Super Mario Bros in Christmas Mountain, option "level_hazards", On): invisible coins
  "Lift down N" (a column of 4 lifts 398x318, 510 apart, going down and round; the coin at the top lift's top),
  "Jumping fish N" (leaps 1500 the way the coin turns, 650 up), "Fire jet N" (1.5 s of every 4.5, each 0.7 s after the one before), Mario carried down on a lift (set_position: standing still the game leaves him in the air), "Falling bridge N" and
  "... end" (480 wide; once Mario stands on it (bodies->standing): shakes 1 s, falls block by block from its start every 0.25 s, gone 2 s, rebuilds from its start, still 4 s at least before again; with "Falling bridge N axe" it falls only when Mario touches the axe, and "... gate" / "... gate corner" make a solid box (a doorway shut) till then). An object "Lava burns": Hurts ground (0x000b) burns Mario (player->burn, thrown up; he got stuck in it). Lifts and bridge blocks are api->bodies;
  pictures from the level (hazard_pictures.h). The level's own lifts and bridge were cut out of its models.
  "Bowser N" (Dec 9, under level_hazards): a Bowser of the mod's own (2 models, fireballs as glow), on the falling bridge;
  Switch doors: "Door N" + "Door N corner" (a locked door filling the box, an api->bodies box, drawn planks) opened by
  "Switch N" (a blue P switch Mario stands on; the door rises into the roof). A pressed switch is a checkpoint: a life lost
  in that stage, Mario starts beside it (toward its door) with the door open; any other way out clears it.
  only falling into lava beats him; back 2 s after, once no bridge is falling and Mario is 800 from his place (save states too). Brick blocks (option "brick_blocks", On): actor->send breaks one when Mario's head
  nears it from below, and the coins on a broken one go to Mario; jumping at one's side (facing it, feet 15-175 under its top) pulls him up onto it (Allebale: he would not grab their edges). Bodies hidden at each STAGE_LOADED and used again (liftSpare, bridgeSpare): old ones stayed solid after a life
  lost (same collision address), and destroying them crashed the game after a save state was loaded.

- **Lakitu Racer** (Dec 10, under level_hazards; Super Mario Bros' race area): "Lakitu Racer" (start: Mario within 2000),
  "Lakitu path N" (the track, a loop), "Lakitu Shine" (the level's Shine, kept under the arena). Lakitu (mod's own, cloud and
  body models) flies 1500 ahead of Mario round the path (2400 a second, swooping 1800), drops Spinies (one every 1.1 s, max 12, walk at Mario 520, hurt
  once then all rest 5 s, that one backing off 2 s, the rest 1 s; gone in lava or after
  9 s), swoops low (4 s) every 9-12 s: stomped then (falling onto him) 3 times, beaten, the Shine brought to Mario for 3 s.
  Julmust bottles appear 900 ahead every 22 s (20 s each). HUD line "Lakitu Racer  n / 3".
- **Retro coins** (Dec 10): an object named "Retro coins" (Super Mario Bros) draws the stage's plain coins as the level's own coin
  pictures, 3D (9 layers through 18 units; src/retro_coin_pictures.h: overworld, underground in smb-underground music boxes, castle in smb-castle/-arena), turning;
  the coin model hidden, red and blue coins left as they are.
- **Miyamoto photo** (Dec 10): an invisible coin "Miyamoto photo" (Super Mario Bros, on the circle in the room by the water)
  draws the level's photo (src/photo_picture.h, 256x256, its background cut out; taken out of the level's model) standing there,
  turning to face Mario, only while Mario is in the box "Miyamoto photo box" / "... corner" (its room) when there is one.
  Not under an option: it is part of the level.
- **Santa's Workshop, Dec 11** (Allebale): the magic trees' round is 15 s now: sparkles into a stump, a sprout, the crown
  in three tiers popping out (crownTier<0..2>, crownStar), an elf lumberjack (mWorker, the axe at 0.42 size) chops four
  times with chips flying and the tree shaking, it creaks, falls toward the belt, bounces, and is magicked into a log
  floating up onto the (raised) belt; treeLook() draws it for the game and for the export's debug look (argc > 3).
  "Candy machine N" (kind 7, toys option): a pink cabinet (the level's solid box under it, 720 x 1000 x 620) with a dome
  of tumbling sweets, a crank wheel, a chute to the belt it faces; a sweet (item kind 6: cane, lollipop, wrapped, gumdrops)
  every 5 s, harmless, untouched by the machines. Belt turns (Dec 11): the last and first kTurn (600) of two belts meeting
  at an angle are a curve round the turn's inside (turnPoint, as the level's corner pieces are drawn; joints' planks gone);
  a sloping belt is level for kTurn at a turning end (beltPoint, linkBelts), so turns are flat; the slats run round them too.
  "Gnome assembly N": an assembly with gnomes (gnomeWorker) at it, building wicked toys (Item.evil: dark wood, then
  evilOf colours, red eyes, horns, teeth; episode 2; inexperienced: by Item.luck a fifth go past unbuilt,
  a fifth are left half built; finished toys topple onto their sides (Item.tip): a tenth, of the wicked ones near a fifth). "Gnome tree N": a magic tree felled by a gnome (episode 2). Unfinished parts fed
  onto the first belt every 1.4 s (the line starts with one every 800), every fourth a row across all three lanes to jump over, hurting across the whole width (Item.row; prefill: every sixth) (kItemsMax 112,
  10 kept for the trees, pools, candy). The candy machine is drawn when
  seen over its own box (unseen() rays from its foot hit the box), its sweets up a pipe to a spout over the belt's rail.
  Carried down a sloping belt Mario is moved only along (pushed down he fell through). "Door elf N": an elf behind a barricaded door with lines of its own.
  The level's magic floor belts were raised 950 (to 1200 over the floor); episode 2 has the workshop wrecked (pieces
  with episodes). Music: "Music workshop" boxes over the whole sublevel play music/workshop.ogg (Allebale's AI track, a 1930s
  cartoon orchestra like Disney's 1932 Santa's Workshop), looped from its start.
- **Music boxes** (Dec 9): invisible coins "Music <name>" and "... corner" (and "Music <name> 2".. 4) play music/<name>.ogg
  in that box instead of the stage's music. smb-overworld, -underground, -castle, -water, -arena, -kart (the short Winners room and Bob-omb field keep the music before them, Allebale) (no underscores: the editor keeps only letters, digits, spaces and . , - ( ) ' in names):
  original 8-bit loops made with /tmp/chip/chip.py-style synthesis (pulse, triangle, noise), one a Super Mario Bros section.

- **Santa's sled** (Dec 17, 1.12.0, episode 3): setting race_ride (0 sled, 1 snowmobile). sledPose: miniSleigh (kS 0.2) under Mario
  and two galloping deer (deerBare + deerFront/deerHind legs about the hips, kD 0.3) with traces; whip (sledWhip) in place of the engine
  (the reindeer grunts removed in 1.12.1, Allebale: they sounded bad). The Blooper hidden in both (set_model_scale 0.001, hide_worn).
  Sounds since 1.12.3: mod/sounds/sled.ogg (Allebale's sledding recording, his second one since 1.12.6, mono 32000, its end crossfaded into its start), played
  in 0.30 s clips every 0.18 s (sledLoad, sledSound), volume by speed. The whip removed in 1.12.7 (Allebale: high pitched, bad). The 1.12.2 sounds made in the mod (wind,
  runners, hooves) "sounded like ass": use recordings he sends, don't synthesize. 1.12.4: setting sled_volume (percent, 100,
  0..200). The ridden Blooper is Mario's own MActor (MapObjManager's mRedGesso, drawn by Mario) sharing the Snowmobile's model
  data: set_model_scale on the object missed it; parts->hide(sledObj, "", 1) each frame hides the shared shapes.
  1.12.5: sleighBody(m, mini): runners curl up into the front rail, the seat on the floor; the sleigh drawn kSY 0.15 high (Mario
  sits low) at the ground (riding at p.y, not -50: the runners were under the snow). Gates Christmassy (raceGatePole: candy
  cane, wreath, bows, star; raceGarland 900 wide, unscaled: red ribbon, gold lit at the next gate). Level 149 names episode 3
  "The Sled Race".
- **Smooth people and creatures** (Dec 17, 1.12.8, Allebale: "less blocky, most noticeable in their skin"): Mesh::smooth()
  (each corner lit by the normals of the faces meeting there, same colour, under 50 degrees apart) and Detailed / gMeshDetail
  1.5 (spheres, tubes, rings, ellipsoids made finer) for the enemies and NPCs only: make() for smoothLook()'s builders,
  makeSmooth() at the other sites (Santa, deer, elves, evil toys, Bowser, gingerbread and gnome limbs, Bob-ombs).
- **Dec 17, 1.13.0** (Allebale): Santa's NPC turned with the drawn Santa (actor->set_yaw; the game's talk needs the NPC
  facing Mario: no B from his side or back). "Snow horizon" / "... corner" markers: horizonBuild, a ring from the box between
  them out 200,000 (camera far 300,000), rising 2200 with hills, drawn each frame (level 151: corners -18000,3510,-24000 and
  18000,3510,24000, every main episode). "Retro Mario" marker (level 151: Super Mario Bros): costume 3, tints (NES red, brown
  shoes, skin hands), voxel cap (retroCap: dome over the Santa hat's brim, 119; 1.13.1 a pale badge oval on its front, as Allebale drew it) and forearm sleeves (retroSleeve, jnt_arm_R2/L2); 1.13.2 (Allebale's picture): upper-arm sleeves (retroUpper, jnt_arm_R1/L1,
  kMarioUpperArmR/L) and a brown yoke round the chest's top under his chin (retroYoke, jnt_chest, kMarioChest; frames from
  ma_mdl1's joints composed Rz Ry Rx, matching kMarioArmR).
  1.13.3: the cap is his own (ma_mdl1 _mat_head(7) at rest) voxelized by a script into src/retro_cap_cells.h (3.4 blocks,
  '2' the badge). A big Santa (size > 1.3, not lying) is drawn where the level put him (santaHome) and his NPC is set 62 x size
  out in front, the way he faces Mario (actor->set_position): talk from further, the B in front of him.
  1.13.4: his shirt/trousers, bib and shoes are blocks too (src/retro_clothes_cells.h, RetroPiece: one grid a joint the cloth
  hangs on most, in that joint's frame, 3.0 blocks; made by tools/retro/clothes.js + vox.py from mario.szs), his own left out
  (parts->hide all "_mat_head", then (5), (6), (8) back). The old sleeves and yoke gone. The Sprayer's paint harmless (Allebale).
  A true pixel texture on his clothes would need a game API (a model texture swap): not done (Chase's rule; ask).
  Episode 3 no FLUDD: a "No FLUDD" marker in level 151's episode 3 lists (main and workshop).
- **Releases** (Allebale, Dec 17): don't push version bumps to GitHub (the workflow releases them and it takes long).
  Commit locally, send the zip; he pushes and releases later.
- **The snowmobile's sound and race music** (Dec 11, episode 3): while Mario rides it the Blooper's surf sounds
  (MSD_SE_MA_SURF_*) are cancelled in SMS_EV_SOUND; a two-stroke engine is made in the mod (engineSound: 0.30 s clips every
  0.18 s through audio->play_clip, crossfaded, revs by forward_speed, snow hiss), a rev getting on, a crunch landing.
  music/race.ogg (Allebale's AI track) plays while the race is on (raceMusic), the level's music after.
  A Shine got (Dec 11): the game's MSD_BGM_GET_SHINE (0x8001000A) cancelled where the mod plays music, music/shine.ogg
  (6 s, then silence; shine.loop a frame in the silence) through play_music (shineFanfare), the level's music back after 7.5 s.

- **Dec 11, later** (Allebale): sliding on snow (snowSlide: in a Snowy ground or Snowfall level, the belly slide (CATCH) on open
  snow, ground type 0 or 2, goes on, slowing gently (0.55 a second), faster downhill, steered by the stick; CATCH to
  CATCH_LOST cancelled in SMS_EV_PLAYER_STATUS meanwhile; Dec 12: a 2D velocity pulled down the snow's fall (snowFall, heights 50 round him
  looked for from 220 over), so he slides down hills, gets up when held still 0.6 s (he was stuck on a hill). The game's snowy slopes (type 2) use SlipParam45's friction: no
  slide at all). Gnomes posed smoothly (gnomePose: gait eased, waddle, lean, breathing, a wound-up throw). Hockey sounds made
  in the mod (hkMake: whistle on the drop and goals, buzzer at a period's end, goal horn for the elves, organ "charge!" at
  periods' starts, the goalie's pads, a crack as the stick hits the puck; the skates' hiss and scrapes taken out again: "maracas").
  The match's own music, music/hockey.ogg (made by tools/hockey-music.py: rink organ, bass, drums, sleigh bells; vidIQ had no
  credits left), plays while a game is on (gameMusic). The soldiers think: pressed, pass to an open team mate (hkPassTo), skate
  round the one in the way, shoot only with the way clear or close, at the goalie's far side; mark a man each when the elves
  have it; lunge-tackle the carrier (and now and then an elf or Mario near them) (h.lunge, lungeAt). Santa's Workshop's front door shut in episode 2 (its open
  leaves a piece of their own, eps 0,2-5; swung shut, ep 1; /tmp/sw/door.py on the level Allebale sent).

- **Fireplace fire** (Dec 12): invisible coins "Fireplace fire N" (turned as the hearth faces) burn a fire of the mod's own
  (hearthsTick, draw_triangles each frame: embers breathing, 7 flame tongues in two layers swaying and flickering, sparks),
  600 wide, hurting as a campfire. Santa's bedroom and the main hall have one (the level's still flames taken out; the
  fireplaces are solid boxes with their openings painted, so the coins stand just out of their faces).
- **Talk by episode** (Dec 12): invisible coins "Calm ep N" / "Worried ep N" make episode N's NPCs talk as if no gnomes /
  gnomes were about (talkGnomes; game state's episode, 0-based, +1), for a stage list shared by several episodes;
  "Talk hotel/picnic/workshop 2".. 4 are more of the same topic marker. Every mod line fits the balloon (3 lines of 20).
- **Santa's size** (Dec 12): the NPC's scale in the level (object_info's scale y, objectScale) scales the Santa drawn. Level 128 has
  him at [1, 3, 1]: the game's NPC collision is scale x (NpcCollision.cpp), and at 3 Mario could not get within the talk
  distance (200 from its middle), so no B prompt.
- **Dec 12, later** (Allebale): elves only by handle or name (the 60-unit "where it stands" fallback only for an NPC with no
  name; every NPC has one, unnamed ones the scene's Japanese one): walking Piantas by elves talked as elves. talkEpisode():
  in a stage with Calm/Worried ep markers (a sublevel shared by episodes, episode numbers of its own) the episode of the last
  stage without them in the same area (episodeLook each tick, epLooked reset at STAGE_LOADED). markerNow(name): name or
  "name ep N". Topics "Talk hockey" (whole stage, first), "Talk hourglass" (4500); Santa: "Talk hockey" lines, "Santa
  thanks" (kThanks between kLines). Sitting elves: 1 s after found, ground probed 70 round the NPC from 5 over its feet;
  lower on 2+ sides = it stands on a solid seat, the elf drawn kElfSeat lower (perchWait).

- **Red coin Shine, toy train** (Dec 16): SMS_EV_ITEM_COLLECTED of SMS_ITEM_RED_COIN counted a stage (redCoinsGot); the
  eighth moves the Shine named "Red coin Shine" to "Red coin Shine spot" or 250 over Mario (custom levels have no stage
  script for it). "Toy train N" corners: a loop (corners rounded by 600 quadratic curves), sampled every 40 (trainPath,
  trainAt), its track drawn in 600 pieces (rails, sleepers; destroyed at STAGE_LOADED), an engine and 3 wagons at 480 a
  second, 235 apart (trainEngine, trainWagon<K>). Level 130 puts it round the workshop's second floor (y 1800).

- **Dec 17, 1.14.0** (Allebale): the retro suit a setting "retro_look" (0 his own suit's shapes in the 1985 colours, the default:
  src/retro_suit_skin.h, ma_mdl1's clothes and cap with their envelope weights, skinned each frame by parts->joint into
  draw_triangles (classicSuit), coloured by the model's picture: blue overalls red, red shirt brown; 1 the blocks, redder, from the
  same picture's colours (tools/retro: skin.js, clothes.py, vox.py); 2 off). Chimney smoke not cut by the draw distance (the castle's
  were past it). The toy train's track: one shared straight piece model turned into place, curves their own (94 models and 37,000
  triangles a frame had not shown in the workshop); level 153 puts the train in the workshop's episode 2 too.
- **Episode 8, Krampus** (Dec 17, 1.14.0, level 153 "Krampus and the Yule Goat", Shine 27, the plaza before the castle):
  markers "Yule goat", "Krampus", "Krampus perch", Shine "Krampus Shine" (y 30000). Shadow Mario is Mario's own model
  (src/shadow_mario_skin.h, tools/retro/shadow.js + shadow_hdr.py: every shape but the cyan shirt, his skeleton and inverse binds),
  posed by krampusPose (turns per joint, x outermost: arms let down by y, swung by x; legs forward -z, knees +z; chest lean +z),
  shadowFrames, shadowSkin (dark blue, a sheen, glowing eyes, melting); costume models on joints (horns, fur coat and skirt with
  chains and a bell, leg fur, tongue, birch rod, torch). The goat (goatBody/Head/Leg, straw-shaded): states 0 waiting, 1 Krampus
  lights it, 2 rage (eye 1.1 s, charge 1900 up to 2.3 s, every third a buck with a ring 1500 out; 7 fires, FLUDD drops near one
  put it out 0.03 a drop, killed; regrow 0.04/s), 3 it turns on Krampus, 4 he is down (sprayed 14 drops down, 26 up, or stomped:
  3 hits with the goat's butts), 5 he melts, the Shine to Mario.

- **Dec 17, 1.14.1** (Allebale): chimney smoke 30 puffs, 9 s, 4200 up, 180 to 1280 wide, dark at the chimney. Snow sliding: the game's
  SLIP_FORE / SLIP_BACK (0x840452/3) on snow made CATCH (snowSlide's), dir from his velocity; R held (input->pad) sprays (the mod's
  drop from water->nozzle_drop when the game made none in 0.2 s, gameEmitAt from SMS_EV_WATER_EMIT) and pushes 1700/s, no friction,
  top 3000. The goat: "Yule goat" alone draws it (goatFrame 1.25 size); "Krampus" makes episode 8's story. Level 154: the level's goat
  (village & ramps part 14, decorations 1, 7, 23 at x 9400-10750, z 6450-7120) taken out, the marker in every episode (10100, -136,
  6790, turned -90); Krampus 10950,7300, perch 8100,7700. Cabins' hidden walls (/tmp/l154/build154.py): each of 9 Home elf cabins'
  walls (the most face per way out) a rectangle up to the eaves, door open, 60 out facing out and 60 in facing in, in the hidden
  model at 0 and +100000 (the ground was 31,288 of 32,767: no third place for it). Snow on tops: up faces (ny > 0.55) of the
  all-episode models, nothing over them, 4 up in decorations part 8; the plain green trees (decorations 15) flecked like the
  snowy ones (part 24). Not on the rink's tree and bench (an episode model in the stage model: no corners left in episode 7).

- **Wardrobes** (Dec 17, 1.14.2): invisible coins "Wardrobe", "Wardrobe ice", "Wardrobe retro" (wardrobeWood/Ice/Retro, 180 x 100
  x 330, an api->bodies box, its doors along the coin's turn); in front (130 out, within 160, facing it) "B   Change suit", B swallowed in
  SMS_EV_PAD_READ, the "costume" setting cycled 1 Santa, 2 elf, 3 retro 1985, 4 retro blocks, 0 own (saved). Costume 3/4 the retro looks
  anywhere; a Retro Mario stage's look gives way once a wardrobe is used there (wardrobePicked). Level 155: main (middle gingerbread
  house), Workshop (Santa's bedroom), Ice Cave ("ice", by the start), Super Mario Bros ("retro", by the start).

- **Dec 17, 1.14.3** (Allebale): two game APIs (asked first; game 3a738bf + 2a17081, SDK a2f5aaa + 9c2575a, Allebale/sms-mod-sdk-modtesting
  snowman-enemy): player->set_ground_tilt (calcBaseMtx's slide pose, patch ext-33) while snowSlide runs (slideTilt), and
  game->fludd_says (TGCConsole2's balloon with a mod's text, with or without FLUDD; a mod's next text written over at once):
  hkMsg, raceText, lkMsg, kpMsg, wardMsg go there (viaFludd watches each timer; fluddSay wraps 28 x 3), drawn as before on an older
  game. The 1985 suit's two yellow buttons drawn on jnt_chest (rest 14.19 70.59 14.53, the picture's button; per-corner colours
  missed it). Level 156: snow on the Snow piles model's things (per-face colour: white and ice left out; green trees' tiers
  flecked), castle stairs, awnings dusted (their 2 big top faces cut to a grid, noise patches); 154's caps off the plaza tree
  and campfire logs (Not solid 10 by Not solid 9 stones); the rink tree's own part flecked (picture, colours, uv from above).

- **Dec 17, 1.14.4** (Allebale: the track killed the fps): the toy train's track is the level's (level 157, tools/level157.py: the
  same loop and pieces, 4680 triangles in the Workshop decorations' white unlit part 6, vertex colours); the mod only works out
  the path (trainLook) and draws the engine and wagons. A level with "Toy train N" markers must carry its own track now.

- **Dec 17, 1.14.5**: the snow horizon drawn straight with models->draw (draw()'s tooFar/unseen looked at its frame's origin, the
  level's middle, and hid it nearly always). Level 158 (tools/level158.py): cabins' hidden walls by each cabin's 28-face walls
  piece, each rect 90 past the wall's ends so the walls meet round the corners (a gap at each corner 60 out let Mario through);
  snow on Santa statue's pedestal round his feet (its top cut to a grid, the squares under him left bare).

- **Level 159** (Dec 17, tools/level159.py): quads left half capped by the snow pass (one face's middle clear, its twin's
  not) both capped where nothing rests on them (under 8% of 66 points with anything 3 or more over), else both bare (picnic
  tables with food, a board under a crate); the rink bench's seat capped in its own model's white part 6.

- **Dec 17, 1.14.6**: Allebale plays the snowman-enemy-eclipse build (4b0bee5): the game APIs are cherry-picked there too
  (both branches pushed). api->models has room for 1024 models (from 256, game eb3403f/6f3f7a8): the mod's ran out and the
  hockey elves' heads and goalies' hats (made last) were missing; make() warns once when the game has no room; hockey's
  models each made if not yet. Wardrobes: their back to the wall within 220 (game->wall_at), else the marker's turn
  (objectYaw now the nearest object, height too).

- **Dec 17, 1.14.7**: snow sliding on flat ground: player->set_slide_velocity (game a30e489, SDK e00f604) keeps the game's own
  slide (mSlideVel) at the mod's speed, so catching() doesn't stop it, cancel CATCH_LOST, and run the 0x88 motion past its end
  (he tipped over); an older game ends the slide on flat ground. The moustache's vertices are checked on each new Mario (folded
  ones left in the model data from an earlier mod instance), and put back when the mod unloads. Hockey: B by a goalie, facing
  him, without the puck, ends the match ("B   End the match"). Level 160: episode 4 "The Ice Cave (Beta)", 10 more enemies in
  every Ice Cave version (tools/level160.py).

- **Dec 18, 1.14.8**: the goalie's end of a match had needed Mario under 400 a second (he glides): now within 320, facing
  (0.3), no puck. Wardrobes keep the marker's turn; wall_at only squares it to a wall within 60 degrees of it (Super Mario
  Bros' took a 2-wide sliver of a block 200 off). Level 161: the main wardrobe marker turned 180 (as wall_at had it). Setting
  "prompts" (Xbox, PlayStation, Switch, GameCube; btn(), btnLine()) names buttons as Map Teleport does.

- **Dec 18, 1.14.9** (Allebale: "speak with this guy"): a match ends by B at the referee (hkRef, the "Hockey referee"
  marker where the elf who starts it stands: within 350, facing him 0.3), not a goalie. Level 162: Super Mario Bros'
  wardrobe was wedged in the start room's corner (half in its right wall, z 1120): now -47050 11245 1068, turned 180.

- **Dec 18, 1.14.10**: music/icecave.ogg (Allebale's Suno track; since 1.14.11 his second one, 2:54, ends ringing out; looped from
  its start), played by level 163's "Music icecave" box round the whole Ice Cave in every version (tools/level163.py).

- **Level 164** (Dec 18, Allebale's Shine plan, tools/level164.py): each episode's Shine only in its own version (Workshop 5
  ep 2, Ice Cave 6 ep 4, Lakitu 13 ep 7); a 100-coin Shine per level, one number everywhere (main 28, Workshop 15, Ice Cave 29,
  SMB 14); red coin Shines in episode 6 (main 24 = episode 6's own, Workshop 30, Ice Cave 31, SMB 32: 8 coins made red,
  spread); 48 more Ice Cave coins (it had 62). 15 Shines in all.

- **Dec 18, 1.15.0** (Allebale): episode 8 a matador: kpState 2's goat paws (1.3 s, 0.8 s after 3), screams (kpSub 4,
  sounds/goat.ogg, Allebale's "Goat Scream Sound Effect HD2", goatScream) rearing 1 s, then charges straight (kpSub 1, 2400,
  turning 0.22 rad/s till past him, then on straight). 1.15.1 (Allebale: "I never asked for you to remove putting out the
  flames"): putting out the 7 fires with FLUDD is still the way to win; the Ole count (1.15.0) gone. No bucking. 1.15.2: the
  goat stuck far off (Allebale's picture: past 4200 every charge ended at once): the leash only stops a charge running
  outward, and over 3000 from home (or a charge stopped in its first 0.5 s, kpGoHome) it trots home before pawing. Level 167 (from
  Allebale's 166, tools/level167.py): the Ice Cave's Sunshine enemies out, 8 "Gingerbread N" and "Bauble 4".."8" in.

- **Dec 18, 1.16.0** (Allebale): introHud: FLUDD's lines at each episode's start (introLines, by talkEpisode(), in the main stage:
  horizonHere and kpHere), one balloon after another 5.5 s each. Fires 0.012 a drop. Without "Krampus" the goat is the level's
  old one (oldGoatDraw: mod/models/old_goat.bin + old_goat<k>.rgba, taken out of level 153 round 10100 -136 6790, draw_textured,
  turned by the marker). Level 169 (tools/level169.py): the Ice Cave's lake pads solid (moved into the solid crystals' part),
  its out-of-bounds plane water (Freezing water hurts), a floor at -6500; episodes 6 and 7 swapped (6 Super Mario Bros, 7 red coins).

- **Dec 19, 1.17.0** (Allebale): music/goatbattle.ogg (his track) while kpState 2..4 (gameMusic); the goat paws 0.6 s; FLUDD's
  episode 1 lines tell of First Person's L aim and D-pad Down. Level 170 (tools/level170.py): the Workshop's crane out, the 100-coin
  and red coin Shines of the Workshop and Ice Cave by its start / its episode Shine (were at 0 300 20000), the red coin ones named
  "Red coin Shine"; requires Christmas Additions 1.17.0, First Person 1.3.2, FLUDD Weapons 1.4.2.
  1.17.1: goatbattle.ogg made again without the mp3's cover picture (a theora stream first: "could not read"; use ffmpeg -vn).
  Level 171 (tools/level171.py): fly-ins of episode 7 onto a red coin (-6196 3056 -405), episode 8 onto the Yule goat.

- **Dec 19, 1.18.0** (Allebale: the second floor's belts an fps nuke): slats as models (slatMesh, kPhases 16 per belt, made when
  first seen, dropSlats at STAGE_LOADED); machines and items one unseen() look each, then drawRaw; toys past 3000 only their
  biggest piece; toysTick/bombsTick dt 0 while beltRide (Mario carried, 0.4 s after); the hammer 3.6 s a swing.
  Level 172 (episode 2 no FLUDD) dropped: Allebale keeps 171 ("with fludd was better").
  1.18.1: his settings the defaults (music 40, draw 6, npc draw 60, cold water, nozzle presents, nose snow, costume 3, beard,
  julmust 10, ice, enemies once), in the option lines and every read.
  1.18.2 (Dec 23, Allebale): the costume's default Santa (1) again. 1.17.0-1.18.1 were rebuilt from the chat on Dec 23 (never
  pushed); the rebuilt 1.18.1 .so matched the released one byte for byte (.text, .rodata). Push the source with every release.

- **Level 175** (Dec 29, Allebale: the Ice Cave only; tools/level175.py, tools/icetown): the Sunshine buildings and Floor pieces out,
  an own town in their places (kit.py the building kit, houses.py the nine kinds, town.py where they stand and the walkways, textures.py
  every picture); cave_fix.py closes the cave's gaps (round the shaft in the ceiling, the ledges' ends, the walls' foot under the lake),
  the slide one smooth closed trough, ice floes, own water picture, the hard dark shadow plates out; holes.py finds faces seen from behind.
  Only 5 (4 with a river) models get files of their own: big ones first in S['models']. Needs moderngl, shapely, mapbox_earcut.

- **Levels 176 and 177** (Dec 29, Allebale; the same tools/level175.py): things are moved in EVERY list (cave_fix.lists: an episode has an
  'added' of its own, and the Ice Cave's episode plays with it; 176 moved them in the base list only). Crystals solid by a hidden model of
  upright walls (slanting faces don't stop Mario), the two crystal bridges end level with the snow, the floating plates are hanging
  floes, the cave's walls own rock picture (walls()), lights only where nothing of the cave stands (town.py clear()).
- **1.20.0, cave trolls** (Dec 29): invisible coins "Cave troll N" (src/cave_troll.h the looks and trollPose; trollsTick): walk by
  their place, see Mario from 1500, a club blow (0.75 s up); 3 jumps, or 4 of water freezes them 6 s (then 1 jump); shots 3 times a
  gingerbread man's. Setting cave_trolls. tests/troll_test.cpp runs one in a made-up game. Level 177: 6 trolls, 16 toy soldiers.

- **Dec 24, 1.19.0** (Allebale): the mod in 8 languages (src/lang.h, the same as Map Teleport 1.5.0's): T("English") for
  formats and at the sinks (wrap20, fluddSay, the HUD's message lines), N_("...") marks lines translated where they are
  used; lang/<code>.json (fr de es it pl pt sv) made into src/translations.h by tools/lang/make.py (lists what is missing,
  checks %d/%s). Setting "language" (0 the game's: game->language, else SMS_LANGUAGE). Each language's names as its game
  has them (FLUDD: J.E.T., Dreckweg 08/17, ACUAC, SPLAC 3000; Shadow Mario: Antimario, Mario Morgana, Mario Oscuro, Mario
  Ombra, Mario Cień, Mario Sombrio; Piantas: Palma, forestanos, Palmensi, Pianty). Game API (asked: "Yes, change the
  game"): game->language and UTF-8 letters in mods' text (game d04e047 / d78ec41, SDK 7873343). A new line needs T() or
  N_() and a translation in every lang/*.json, then make.py.
  1.19.1: Christmas Mountain's 15 level lines (its plain Piantas', message id & 0xffff mod 15, the launcher's applyMessages)
  replaced in SMS_EV_TALK in the player's language (levelLine, mountainStage(): one of its markers there). Level 173
  (tools/level173.py): names, descriptions, episodes[i].names per language; the launcher (fork 4f22d15) writes name.sv =
  ... into level.ini and the game (f986d96 / 35c415b) shows the one in its language.
  1.21.0 (Dec 29): fi, uk, ru, ko, hi, ar, ja. The last six's letters are the mod's own, as Map Teleport's (src/letters.h, letter_tables.h,
  mod/letters, tools/lang/letters.py: the same files): say() in place of dr->text; viaFludd() is false in them (drawn on the screen); wrap20()
  gives the balloon "..." and talkHud() draws the line in a box low on the screen (talk() is the SMS_EV_TALK handler). The game's
  port_text_for_game has only Latin letters. TM() for the Mods menu's text (English in those six; not in their lang/*.json).
  tests/languages_test.cpp + tools/lang/preview.py make pictures.
  And zh (Dec 29, simplified): names as sms-languages' zh pack has them (tools/world/text/zh.txt); U+200B between words by jieba.
  Level 179 (Dec 29, tools/level179.py): names.fi; packNames.uk, ru, ko, hi, ar, ja, zh (not names: 178 had them there, and an older
  launcher wrote them as name.zh, which an older game shows as ?????). Those seven only in letters their packs' fonts have
  (sms-languages' letters.json; Arabic stored shaped and turned round): the launcher writes them as name_ru, episode0_zh and puts the
  pack's letters.txt in mods/languages/<code> (src/language-letters.js), the game's port_text_in_letters() reads it.
  1.21.1 (Dec 30, Allebale: "why isn't it in his speech bubble"): those seven in the game's own balloons: src/balloon.h +
  balloon_letters.h (tools/lang/balloon.py, pack_letters.json: the letters both packs of a language have, their widths): packLines(),
  258 wide and 30 letters for NPCs (3 lines), 350 for FLUDD. The game answers fludd_says(nullptr, 0) == 1 when it can (its
  port_text_for_game uses the pack's letters.txt); else as in 1.21.0. New lines: only letters in pack_letters.json (make.py lists
  others; "gnome" is badmash in Hindi, Krampus 克兰普斯, the goat an animal of straw in Chinese for that).
  1.19.2 (Dec 26): Danish and Norwegian (lang/da.json, nb.json; lang.h's DA, NB, "no" as nb), as the launcher's new
  Dansk and Norsk (bokmål) packs (Santa Julemanden / Julenissen, elves nisser). Level 174 (tools/level174.py): names.da/nb.

## Later (Allebale, Nov 20: "add later")

- **Ice weapon**: now FLUDD Weapons' own Ice goop weapon (1.4.2), beside its Black goop; this mod no longer
  asks for it (its "FLUDD Weapons' black goop is ice" setting removed, Allebale, Nov 24).
- (Footprints: not lost. The snow footprints and puffs are this mod's own (snow_steps); the Remastered game
  feature missing from snowman-enemy is only the wet prints after puddles, a reflections option.)

## Launcher fork: take out before the pull request (Allebale, Nov 28)

Allebale/sms-launcher-extended-world-editor's main has two fork-only changes that must not go into the pull request to
chasem-dev: Christmas Additions in `mods.json` (commit "Mods: Christmas Additions on the Mods page") and the game
source in `src/game-release.json` set to Allebale/sms-pc-port-remastered, branch snowman-enemy (launcher 1.4.0's
"Launcher 1.2.1: the game from ..." commit), and since 1.4.1 the Mods page reading the fork's own `mods.json`
(`catalogUrl` in `src/native-mods.js` and its test). Also fork-only: Extended HUD Control and Yoshi Unlocked in `mods.json` (Allebale, Nov 28: remind him to take them
out when he makes the pull request). Put all of it back to chasem-dev's before opening it.

## Extended HUD Control and Yoshi Unlocked (Nov 28)

Their source was lost: Allebale/extended-hud-control and Allebale/yoshi-unlocked hold the built mods (mod/, built against
mod API 1.8 beta 3, Windows and Linux), released as they are by a workflow when mod/mod.ini's version is raised. Remake
the source if they need changes (Allebale: "the mods are not advanced").

## Level geometry: sloping floors (Dec 11)

The game's ground check (checkGroundList) takes, in each 1024 cell, the first floor by lowest corner (highest first) holding
the point with its height at most y + 78, not the highest one. A long sloping triangle (belt 4's) lost to the floor under it
and Mario fell through. Solid sloping floors are cut into slabs 40 high (/tmp/sw/tess.py); /tmp/sw/gsim.py checks a level
the way the game does.

## Languages, 1.22.0 (Dec 30)

el, fa, tr, cs, vi, th (letters of their own; tr, cs and vi lines drawn whole in Nunito, Set.latin), id and is (the game's letters).
Icelandic since the evening of Dec 30 (Allebale's picture: "Bianco-hae?ir"): the game's font for mods lacks ð and þ, so is has letters of its
own on the screen (Set.latin); its speech stays in the game's balloons, whose font has them (balloonHasIt()). New ones go last in lang.h's enum: the setting "language" keeps their number. lang::ownLetters() in place of `>= UK`. Thai words by pythainlp, U+200B between.
- **Level 180** (Dec 30, tools/level180.py): the level's and its episodes' names in id, is (names), tr, cs, vi, el, fa, th (packNames, each
  letter checked against the launcher's language-letters.json).
