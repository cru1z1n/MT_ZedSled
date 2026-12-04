[WorkbenchPluginAttribute("Build Zed Sled rider clips", "", "", "", {"ResourceManager"})]
class MTZedSledBake : WorkbenchPlugin
{
    override void RunCommandline()
    {
        ResourceManager rm=Workbench.GetModule(ResourceManager);
        rm.RebuildResourceFiles({
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_chair_in.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_chair_loop.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_chair_out.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_push_in.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_push_jog.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_push_out.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_push_sprint.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_push_walk.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_ski_hop.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_bait_seat.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_bait_ski.txa"
        }, "PC");
        Print("[MTZS] finished reimporting sled actions");
        rm.Close();
    }
}
