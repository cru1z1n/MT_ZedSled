class CfgSoundCurves
{
    class MTZS_MechanicalAttenuation
    {
        points[] = {{0,1},{0.06,0.86},{0.18,0.58},{0.42,0.22},{0.75,0.05},{1,0}};
    };
};

class CfgSoundShaders
{
    class MTZS_GasPop_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\gas_pop",1}};
        volume = 0.82;
        range = 48;
    };
    class MTZS_CatchChatter_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\catch_chatter",1}};
        volume = 0.67;
        range = 25;
    };
    class MTZS_DockLatch_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\dock_latch",1}};
        volume = 0.67;
        range = 19;
    };
    class MTZS_ReleaseSnap_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\line_release",1}};
        volume = 0.52;
        range = 18;
    };
    class MTZS_WinchLoop_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\winch_loop",1}};
        volume = 0.64;
        range = 20;
    };
    class MTZS_SkiHardLoop_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\ski_hard_loop",1}};
        volume = 0.46;
        range = 24;
    };
    class MTZS_SkiGrassLoop_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\ski_grass_loop",1}};
        volume = 0.40;
        range = 20;
    };
    class MTZS_FitClick_SoundShader
    {
        samples[] = {{"AMTMods\MT_ZedSled\data\sounds\fit_click",1}};
        volume = 0.57;
        range = 15;
    };
};

class CfgSoundSets
{
    class MTZS_Mechanical_SoundSet
    {
        volumeCurve = "MTZS_MechanicalAttenuation";
        volumeFactor = 1;
        frequencyFactor = 1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class MTZS_GasPop_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_GasPop_SoundShader"};
    };
    class MTZS_CatchChatter_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_CatchChatter_SoundShader"};
    };
    class MTZS_DockLatch_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_DockLatch_SoundShader"};
    };
    class MTZS_ReleaseSnap_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_ReleaseSnap_SoundShader"};
    };
    class MTZS_WinchLoop_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_WinchLoop_SoundShader"};
        loop = 1;
    };
    class MTZS_SkiHardLoop_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_SkiHardLoop_SoundShader"};
        loop = 1;
    };
    class MTZS_SkiGrassLoop_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_SkiGrassLoop_SoundShader"};
        loop = 1;
    };
    class MTZS_FitClick_SoundSet: MTZS_Mechanical_SoundSet
    {
        soundShaders[] = {"MTZS_FitClick_SoundShader"};
    };
};
