# Zed Sled

See the [mod guide](MT_ZedSled/README.md) for gameplay, economy setup, and local testing. Install Shopping Trolley and load it before Zed Sled on the server and clients.

## Build locally

Install DayZ Tools and Python 3. Use the player animation workspace from a compatible Shopping Trolley build as the input. The build script packages a local copy of that workspace with Zed Sled's bindings added.

If you have the full AMTMods checkout, point --base at its MT_ShoppingTrolley/anims/player_main folder. If you have only the packaged trolley, use DayZ Tools BankRev to extract MT_ShoppingTrolley_AnimGraph.pbo locally and point --base at the folder with Actions.agf, Master.agf and the three player_main files.

From the repository root, replace the example path and run the generator and build script.

~~~powershell
python .\outputs\MT_ZedSled\art-source\animation\build_sled_graph.py --base 'D:\local\trolley\player_main'
.\tools\zed-sled-test\Build-ZedSled.ps1
~~~

The generated graph is ignored by Git. Pass -DayZTools to the build script if your installation is in a different Steam library. The signing key stays in your Windows local application data. Optional art regeneration uses shared Shopping Trolley art and scripts from the full AMTMods workspace.
