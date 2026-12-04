# Zed Sled survivor animations

The source clips use the survivor skeleton in Tommy Pockets’ DayZ_Anim_Pipeline.zip at 30 frames per second. The authoring scripts share the trolley’s rig reader and TXA writer. The attached chair’s contact surfaces and rear ski treads are measured in metres, with Y up and +Z forward.

1. Run `python author_sled.py` and `python author_bait_steer.py` with NumPy and SciPy installed. The authoring scripts read the archive from the current user’s Downloads directory. Use `python author_sled.py --gaits-only` to regenerate just the three pushing loops.
2. Stage the eleven TXAs with the matching `.anm.meta` files in the DayZ Workbench project’s `AMTMods/MT_ZedSled/anims/clips` directory. Reimport them with Workbench’s Resource Manager for PC. The supplied `MTZedSledBake.c` Resource Manager plugin performs this batch. Keep the metadata so existing resources retain their identifiers. Copy the resulting native ANMs to the sled’s `anims/clips` directory.
3. Run `python build_sled_graph.py` to apply the sled columns and commands on top of the local trolley player graph. The sled uses full-body command 47320 for pushing and 47321 for the chair. The editable source and packed overlays retain the trolley’s 47210 and 47211 and the base game’s 118.
4. Run the project’s `tools/zed-sled-test/Build-ZedSled.ps1` to package the resources. The sled graph overlays the same DayZ player workspace, so load the trolley first and the sled second.

The two-foot ski hop spans 18 frame intervals. The same sampled pose plays in reverse down to the ground. The chair has a side climb, a breathing loop and a matched exit. The Blender contact sheet can be rendered by opening the standard `DayZPlayerSkeleton1.blend` with the DayzAnimationTools addon available and running `preview_sled.py` headlessly. Pass an output directory after `--`.

The two bait clips sample left, center, and right steering poses across 31 frames. The chair samples its **Action** slot only in the seated loop. The ski pose samples the chair column's **Aim** slot before the push graph locks the hands. The game drives the sample position from the replicated steering value and fits the pole to the resulting right palm.

## Rear capture controls

Run `python author_grip_winch.py` to generate the push-handle cranking loop. The left hand holds the bar while the right palm follows the knob through one full turn. The seated and ski animations use their existing columns. Command 47320 samples the winch clip at the displayed drum angle, including when the drum pauses halfway around.

`python author_capture.py` generates the four standing-operator clips. Run `python author_grip_fire.py` to generate the rear driver's lever poses. Its right palm follows the rubber grip through the throw, while the other hand stays on the chair handle. The standing and rear-driver animations reach the lever at frame 9, pull to frame 15, hold through frame 18 and return it to its stop at frame 24.

Stage the four standing-operator TXAs, `mt_zedsled_grip_winch.txa` and `mt_zedsled_grip_fire.txa` with their matching `.anm.meta` files in the Workbench project. Import them with `MTZedSledCaptureBake.c`, copy the six PC ANMs into the sled clips directory, then run `python build_sled_graph.py`.
