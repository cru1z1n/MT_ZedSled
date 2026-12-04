# Zed Sled

A one-seat plastic deck chair on skis with a rope hitch and meat bait. The sled is spawnable as `MT_ZedSled`.

The chair uses worn moulded plastic, laminated skis, reclaimed timber and salvaged metal fittings. The capture variant adds a neck-mounted canister carrier, a weathered harpoon housing, a hand winch and a spring latch. The firing lever has its own stand beside the winding drum.

## Push and ski

With empty hands, face the chair back and hold **F** on **Grip sled handles**. Release the key and your hands stay on the chair. Use **W** to push, **Shift + W** to run, **S** to pull backwards and **A/D** to steer. Hold and release **F** again to let go.

While holding the back of the chair, hold **Space** to hop onto the rubber treads on the two rear skis. Gravity carries the sled downhill. Use **A/D** to steer and **S** to brake. Release **Space** to hop back down and resume pushing.

With an infected hitched and bait fitted, holding **Space** takes over the tow as soon as both boots land on the rear skis. **A/D** swing the bait, **Shift** makes the infected sprint, and **S** brakes. Release **Space** to park the infected and return to pushing with your hands still on the chair.

## Sit and tow

Approach the parked chair from the side with empty hands and use **Sit in sled chair**. To set up a tow, push toward a standing infected until the front rope hitches. Keep pushing or hold and release **F** to let go of the handles and board from the side. Fit vanilla human steak in the **Bait** slot to lead the infected. An unbaited infected stays parked on the tow rope. Use **A/D** to swing the bait, hold **Shift** to sprint and hold **S** to brake.

Tap **Interact** (**F** by default) to park and get out with the infected still attached. If the sled is moving, it brakes before you step off. Sit back down or grip the handles to lift the brake. To free the infected, get out and use **Release parked tow** at the rear. DayZ's action prompt shows your current Interact binding.

The rope-lashed pole stays in its mount when parked. A fitted steak hangs from the tip. The seated rider or rear-ski driver moves their right arm with **A/D** to steer. The grip follows their hand, and the overlapping sticks extend to keep the bait ahead of the infected.

## Capture

Spawn `MT_ZedSledCapture` in COT and fit any working vanilla gas canister in the **Gas Canister** slot. Each shot uses one charge and vents a short puff of smoke from the muzzle, including a miss. Aim the front of the sled at a standing infected within 8 m. With empty hands, use **Fire capture harpoon** from behind the parked sled, or press **R** while gripping the handles with your feet on the ground. You can rebind **Fire capture harpoon** under **Zed Sled** in the controls menu.

A hit stops the sled. Keep hold of the rear handles, or grip them with **F** if you fired from the ground. Hold **Space** to reel the infected toward the nose. Releasing **Space** or letting go of the handles pauses the winch. With the line attached, use **Release capture line** from the right rear to free the infected. An obstruction also pauses the winch.

The padded capture loop rests in an open cradle directly in front of the muzzle. A short metal bolt on the cradle seats into the muzzle. The loop leaves the cradle straight ahead, then clasps around the infected's waist. The tow eye swivels toward the sled as the infected turns. When the infected reaches the tow hitch, the folding arm swings out from the left ski and docks with the same eye as the spring latch closes. The latch hint shows your current Jump/Climb binding (**Space** by default). Release it, then hold it again to step onto the rear skis.

The caught infected stays hitched while the sled is parked. Get out and use **Open tow latch** at the right rear crank to release it. The arm folds back along the ski as the cable brings the loop into line with the muzzle and draws it back into the cradle. A missed shot also reels back into the cradle.

The gas discharge, capture clasp, tow latch and release have distinct positional sounds. The winch rattles while winding, and the runners sound different on hard ground and grass. Completing a construction stage gives a short fitting sound.

The survivor pulls the firing lever with the right hand while standing behind the parked sled or gripping the handles. When firing from the handles or winching, the left hand braces against the handle. The clasp and muzzle puff launch together at the end of the pull. The infected staggers when the clasp reaches it.

## Christmas lights

Fit vanilla **Xmas Lights** and a charged **Car Battery** to either sled. Place the battery in its inventory slot, or hold it in your hands and use **Fit car battery to sled**. Use **Switch Christmas lights on** near the parked chair. The strand wraps around the chair, runs under the seat and follows the ski frame. It stays visible with the lights off and draws power while lit.

## Flashlight and salvage rack

Fit a vanilla **Flashlight** with a charged **9V Battery** in the **Front flashlight** slot. Use **Switch front flashlight on** beside the stationary sled. The beam follows the sled as it turns and uses the flashlight's own battery.

The rear rack has separate mounts for a vanilla drybag backpack, a Small Protector Case and a spare gas canister. Any of the three vanilla canister sizes fits the spare mount. Use the **Gas Canister** slot beside the harpoon to feed the capture gear.

## Craft a sled

1. Put a **Pair of sled skis** in your hands and combine with **four Wooden Planks**. **Lay out sled skis and four planks** seats both skis on clear ground in front of you. Fit **two Metal Pipes**, **one Metal Sheet** and **one Rope**, then hold **Weld sled frame** with a fueled **Blowtorch**. If you fit a stack of metal sheets, the weld uses one and leaves the rest in the slot for you to take back.
2. Fit a **Plastic chair** and a fresh **Rope**. Empty your hands and hold **Lash chair to sled**. You can push, coast and sit in the sled from this stage.
3. Fit a **Sled winch** and hold **Weld sled winch** with the blowtorch.
4. Fit a **Sled capture harpoon** and hold **Weld capture harpoon** with the blowtorch. The capture gear is ready after you fit a canister in the **Gas Canister** slot.

The torch stays in your hands and uses fuel and a little condition per weld. The sled keeps its completed stages through a server restart. The custom parts can be spawned in COT as `MT_ZedSledSkis`, `MT_ZedSledPlasticChair`, `MT_ZedSledWinch` and `MT_ZedSledHarpoon`.

For the **Bait pole**, combine a **Long Wooden Stick** with **one Rope**. Then combine the tied stick with a second **Long Wooden Stick**. Fit the finished pole once the chair is lashed on, then fit a human steak in the **Bait** slot to steer a hitched infected. Spawned complete sleds and older builds with a fitted pole already have it installed.

Copy the included `economy` folder into the active survival mission and add the following entry inside `<economycore>` in `cfgeconomycore.xml`. It adds the four loose parts to the loot pool and gives crafted sleds a 45-day economy lifetime.

```xml
<ce folder="economy">
    <file name="zed_sled_parts.xml" type="types" />
</ce>
```

## Build and play

Install the current Shopping Trolley build on the server and client. In the mod list, put `@MT_ZedSled` after `@MT_ShoppingTrolley`. The sled's player animation graph includes the trolley's original animation commands. Keep both sled PBOs and their signatures together, and copy the included public key to the server's keys directory.

Build the signed sled and player animation PBOs from the workspace root with PowerShell.

```powershell
.\tools\zed-sled-test\Build-ZedSled.ps1 -RequireCustomAnimations
```

The isolated DayZDiag launcher uses its own loopback port, profile and mission storage. Its test survivor has a Santa outfit, and there is a sled with an infected nearby.

```powershell
$sledMod = Join-Path $PWD 'outputs\MT_ZedSled\steadier-push\@MT_ZedSled'
.\tools\zed-sled-test\Start-ZedSledTest.ps1 -Mode Server -Mod $sledMod -WithCOT
.\tools\zed-sled-test\Start-ZedSledTest.ps1 -Mode Client -Mod $sledMod
```

`-Mode ConstructionSmoke` checks the native combine recipe, each build stage, gear mounts and 9V drain with a connected observer. `-Mode CaptureSmoke` checks gas use and lockout, electrical drain and cutoff, moving grip fire, winching, the spring latch, parking with the infected and sprinting after getting back in. `-Mode DriveSmoke` checks forward drive, reverse, downhill coasting and releasing the chair. `-Mode RearTowSmoke` checks the rear-ski handoff and sustained sprinting, steering and braking from both riding positions. `-WithCOT` uses the installed Community Framework and Community Online Tools, and grants admin access to the owner account configured in the local trolley playtest.
