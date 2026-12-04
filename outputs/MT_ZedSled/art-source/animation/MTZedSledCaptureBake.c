[WorkbenchPluginAttribute("Build Zed Sled capture controls", "", "", "", {"ResourceManager"})]
class MTZedSledCaptureBake : WorkbenchPlugin
{
    override void RunCommandline()
    {
        ResourceManager manager = Workbench.GetModule(ResourceManager);
        manager.RebuildResourceFiles({
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_capture_fire.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_capture_reel_in.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_capture_reel_loop.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_capture_reel_out.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_grip_winch.txa",
            "AMTMods/MT_ZedSled/anims/clips/mt_zedsled_grip_fire.txa"
        }, "PC");
        Print("[MTZS] capture animation imports finished");
        manager.Close();
    }
}
