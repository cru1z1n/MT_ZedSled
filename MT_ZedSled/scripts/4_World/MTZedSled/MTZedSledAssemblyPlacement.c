modded class MT_ZedSledAssembly
{
    bool MTZS_PlaceNewAssembly(PlayerBase player)
    {
        vector origin = player.GetPosition();
        vector forward = player.GetDirection();
        forward[1] = 0;
        forward.Normalize();
        vector right = vector.Up.Cross(forward);
        bool onTerrain = MTZS_TerrainAt(origin,0.18);
        array<float> offsets = {0,-1.25,1.25};
        foreach (float offset : offsets)
        {
            vector center = origin + forward * 2.15 + right * offset;
            if (onTerrain) center[1] = GetGame().SurfaceY(center[0],center[2]);
            vector pose[4];
            if (!MTZS_FindPose(center,forward,player,pose)) continue;
            if (!MTZS_CaptureRayClear(origin + "0 0.95 0",pose[3] + "0 0.42 0",player)) continue;
            SetTransform(pose);
            SetSynchDirty();
            return true;
        }
        return false;
    }

    override void AfterStoreLoad()
    {
        super.AfterStoreLoad();
        if (GetGame().IsServer())
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_SettleSavedAssembly,250,false);
    }

    protected void MTZS_SettleSavedAssembly()
    {
        if (IsSetForDeletion() || GetHierarchyParent() || m_MTZS_Occupied || m_MTZS_Pushing || m_MTZS_Hitched || MTZS_HasCaptureLine()) return;
        vector location = GetPosition();
        vector forward = GetDirection();
        for (int step = 0; step <= 5; step++)
        {
            vector probe = location - vector.Up * (step * 0.30);
            vector pose[4];
            if (!MTZS_FindPose(probe,forward,null,pose)) continue;
            float drop = location[1] - pose[3][1];
            if (drop <= 0.06) return;
            SetTransform(pose);
            SetSynchDirty();
            return;
        }
    }
};
