// The handle trigger and parked controls share the ordinary hitch's AI lease.
class MT_ZedSledCapture : MT_ZedSled
{
    protected const float MTZS_GAS_PER_SHOT = 20.0;
    static const int MTZS_LEVER_CONTACT_MS = 500;
    static const int MTZS_NOSE_TRAVEL_MS = 190;
    static const int MTZS_WAIST_TRAVEL_MS = 260;
    static const float MTZS_WINCH_REACH_SECONDS = 0.30;
    protected static const int MTZS_RPC_WINCH_LATCH_HINT = 7804297;
    protected ZombieBase m_MTZS_CaptureTarget;
    protected PlayerBase m_MTZS_ReelOperator;
    protected bool m_MTZS_LineAttached, m_MTZS_Reeling, m_MTZS_SpringLatchClosed;
    protected float m_MTZS_LineTouched, m_MTZS_LastProgress, m_MTZS_BestGap;
    protected float m_MTZS_WinchDrawAt;
    protected bool m_MTZS_WinchSpaceDown, m_MTZS_WinchNeedsRelease;
    protected float m_MTZS_NextGripShot;
    protected PlayerBase m_MTZS_GripShotOperator;
    protected ref array<Object> m_MTZS_Candidates = new array<Object>;
    void MT_ZedSledCapture()
    {
        RegisterNetSyncVariableObject("m_MTZS_CaptureTarget");
        RegisterNetSyncVariableObject("m_MTZS_ReelOperator");
        RegisterNetSyncVariableBool("m_MTZS_LineAttached");
        RegisterNetSyncVariableBool("m_MTZS_Reeling");
        RegisterNetSyncVariableBool("m_MTZS_WinchNeedsRelease");
        RegisterNetSyncVariableBool("m_MTZS_SpringLatchClosed");
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_FireCapture);
    }

    ZombieBase MTZS_GetCaptureTarget()
    {
        if (m_MTZS_LineAttached) return m_MTZS_CaptureTarget;
        return null;
    }

    bool MTZS_IsCaptureReeling() { return m_MTZS_LineAttached && m_MTZS_Reeling; }
    bool MTZS_HasCaptureLine() { return m_MTZS_LineAttached; }
    bool MTZS_WinchOwnsSpace() { return m_MTZS_LineAttached || m_MTZS_WinchNeedsRelease; }

    override bool MTZS_IsSpringLatchClosed() { return m_MTZS_SpringLatchClosed && m_MTZS_Hitched; }

    protected void MTZS_ShowWinchLatchHint(PlayerBase owner)
    {
        if (owner) owner.MTZS_ShowActionHint(this,true);
    }

    protected void MTZS_NotifyWinchLatch(PlayerBase owner)
    {
        if (!owner) return;
        if (!GetGame().IsDedicatedServer() && owner == PlayerBase.Cast(GetGame().GetPlayer()))
            MTZS_ShowWinchLatchHint(owner);
        else if (owner.GetIdentity())
            GetGame().RPCSingleParam(this,MTZS_RPC_WINCH_LATCH_HINT,null,true,owner.GetIdentity());
    }

    override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
    {
        if (rpc_type != MTZS_RPC_WINCH_LATCH_HINT)
        {
            super.OnRPC(sender,rpc_type,ctx);
            return;
        }
        if (!GetGame().IsServer())
            MTZS_ShowWinchLatchHint(PlayerBase.Cast(GetGame().GetPlayer()));
    }

    // The capture art extension animates the same lever for either trigger.
    void MTZS_BeginFireVisual() {}
    void MTZS_OnCaptureDischarged(bool caught) {}

    vector MTZS_GetCaptureLineOrigin()
    {
        if (MemoryPointExists("capture_muzzle")) return ModelToWorld(GetMemoryPointPos("capture_muzzle"));
        return ModelToWorld("0 0.61 0.92");
    }

    override protected bool MTZS_HasTetherVisual() { return super.MTZS_HasTetherVisual() || m_MTZS_LineAttached; }

    override protected ZombieBase MTZS_GetTetherVisualTarget()
    {
        if (m_MTZS_Hitched) return super.MTZS_GetTetherVisualTarget();
        return MTZS_GetCaptureTarget();
    }

    override protected vector MTZS_GetTetherVisualAnchor()
    {
        if (m_MTZS_Hitched)
        {
            if (MemoryPointExists("capture_tow_exit"))
                return ModelToWorld(GetMemoryPointPos("capture_tow_exit"));
            return super.MTZS_GetTetherVisualAnchor();
        }
        return MTZS_GetCaptureLineOrigin();
    }

    override bool MTZS_CanPush(PlayerBase player)
    {
        if (!m_MTZS_LineAttached && MTZS_AtWinch(player)) return false;
        return super.MTZS_CanPush(player);
    }

    override bool MTZS_Push(PlayerBase player)
    {
        if (m_MTZS_LineAttached) return false;
        return super.MTZS_Push(player);
    }

    override bool MTZS_CanBoard(PlayerBase player)
    {
        if (m_MTZS_LineAttached || MTZS_AtWinch(player)) return false;
        return super.MTZS_CanBoard(player);
    }

    protected bool MTZS_CanReachFireControl(PlayerBase player)
    {
        if (!MTZS_CanInteract(player) || m_MTZS_Hitched || Math.AbsFloat(m_MTZS_Speed) > 0.06) return false;
        vector here = WorldToModel(player.GetPosition());
        bool behindHandle = here[2] < -0.53 && here[2] > -2.30 && Math.AbsFloat(here[0]) < 1.20;
        bool besideCrank = here[0] > 0.32 && here[0] < 1.70 && here[2] > -1.70 && here[2] < 0.18;
        if ((!behindHandle && !besideCrank) || Math.AbsFloat(here[1]) > 0.85) return false;
        vector trigger = "0.36 0.95 -0.68";
        if (MemoryPointExists("capture_trigger")) trigger = GetMemoryPointPos("capture_trigger");
        vector reach = trigger - here;
        reach[1] = 0;
        if (reach.LengthSq() > 2.89) return false;
        return MTZS_CaptureRayClear(player.GetPosition() + "0 1.05 0",ModelToWorld(trigger),player);
    }

    protected ZombieBase MTZS_FindCaptureTarget()
    {
        vector origin = MTZS_GetCaptureLineOrigin();
        vector muzzle = WorldToModel(origin);
        m_MTZS_Candidates.Clear();
        GetGame().GetObjectsAtPosition3D(origin,8.0,m_MTZS_Candidates,null);
        ZombieBase best;
        float bestScore = 100;
        foreach (Object obj : m_MTZS_Candidates)
        {
            ZombieBase infected = ZombieBase.Cast(obj);
            if (!infected || !infected.MTZS_AvailableForTow()) continue;
            vector chest = infected.ModelToWorld("0 0.94 0");
            vector aim = WorldToModel(chest) - muzzle;
            if (aim[2] < 1.20 || aim.LengthSq() > 64 || Math.AbsFloat(aim[0]) > aim[2] * 0.25 || Math.AbsFloat(aim[1]) > 0.65 + aim[2] * 0.23) continue;
            float score = Math.AbsFloat(aim[0]) / aim[2] + 0.006 * aim[2];
            if (score >= bestScore || !MTZS_CaptureRayClear(origin,chest,infected)) continue;
            bestScore = score;
            best = infected;
        }
        return best;
    }

    bool MTZS_CanFireCapture(PlayerBase player)
    {
        return !m_MTZS_GripShotOperator && MTZS_GetBuildStage() >= 4 && !m_MTZS_LineAttached && MTZS_CanReachFireControl(player);
    }

    bool MTZS_FireCapture(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanFireCapture(player)) return false;
        if (!MTZS_CheckCaptureGas(player,true)) return false;
        if (!MTZS_ResolveCaptureShot(player)) return false;
        player.MessageImportant("Infected caught. Grab the rear handle, then hold Space to wind the winch.");
        return true;
    }

    bool MTZS_CanFireFromGrip(PlayerBase player)
    {
        if (MTZS_GetBuildStage() < 4 || !player || !m_MTZS_Pushing || m_MTZS_Pusher != player || player.GetParent() != this) return false;
        return player.IsAlive() && !player.IsUnconscious() && !player.GetItemInHands() && MTZS_FeetOnGround() && !m_MTZS_PlatformHeld && !m_MTZS_Occupied && !m_MTZS_Hitched && !MTZS_WinchOwnsSpace() && !IsRuined() && !IsSetForDeletion() && !GetHierarchyParent();
    }

    bool MTZS_TryFireFromGrip(PlayerBase player)
    {
        if (!GetGame().IsServer() || m_MTZS_GripShotOperator || !MTZS_CanFireFromGrip(player)) return false;
        float now = GetGame().GetTickTime();
        if (now < m_MTZS_NextGripShot) return false;
        m_MTZS_NextGripShot = now + 0.55;
        if (!MTZS_CheckCaptureGas(player,false)) return false;
        // The lever reaches the firing stop at frame 15 of the one-second pull.
        m_MTZS_NextGripShot = now + 1.0;
        m_MTZS_GripShotOperator = player;
        MTZS_BeginFireVisual();
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_DischargeGripShot);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_DischargeGripShot,MTZS_LEVER_CONTACT_MS,false);
        return true;
    }

    protected void MTZS_CancelGripShot()
    {
        m_MTZS_GripShotOperator = null;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_DischargeGripShot);
    }

    protected void MTZS_DischargeGripShot()
    {
        PlayerBase player = m_MTZS_GripShotOperator;
        m_MTZS_GripShotOperator = null;
        if (!MTZS_CanFireFromGrip(player) || !MTZS_CheckCaptureGas(player,true)) return;
        if (!MTZS_ResolveCaptureShot(player)) return;

        super.MTZS_SetPushInput(player,0,0,false,false);
        m_MTZS_Speed = 0;
        // Cancel the remainder of the last interpolated push step at the catch.
        vector stopped[4];
        GetTransform(stopped);
        MoveInTime(stopped,0.001);
        SetSynchDirty();
        player.MessageImportant("Infected caught. Hold Space at the rear handle to wind the winch. Release Space to pause.");
    }

    override void MTZS_SetPushInput(PlayerBase player,int drive,int steer,bool sprint,bool platform)
    {
        if (!GetGame().IsServer() || !player || m_MTZS_Pusher != player || !m_MTZS_Pushing || player.GetParent() != this) return;
        if (platform && m_MTZS_GripShotOperator) MTZS_CancelGripShot();
        if (m_MTZS_LineAttached)
        {
            super.MTZS_SetPushInput(player,0,0,false,false);
            if (platform != m_MTZS_WinchSpaceDown)
            {
                m_MTZS_WinchSpaceDown = platform;
                if (platform) MTZS_StartReelCapture(player);
                else MTZS_StopReelCapture(player);
            }
            return;
        }
        // A single held press may finish the winch rather than starting a hop.
        if (m_MTZS_WinchNeedsRelease)
        {
            if (!platform)
            {
                m_MTZS_WinchNeedsRelease = false;
                SetSynchDirty();
            }
            super.MTZS_SetPushInput(player,0,0,false,false);
            return;
        }
        super.MTZS_SetPushInput(player,drive,steer,sprint,platform);
    }

    override void MTZS_StopPush(PlayerBase player)
    {
        if (GetGame().IsServer() && m_MTZS_Pushing && (!player || player == m_MTZS_Pusher))
        {
            MTZS_StopReelCapture(m_MTZS_Pusher);
            if (m_MTZS_GripShotOperator) MTZS_CancelGripShot();
            m_MTZS_WinchSpaceDown = false;
            m_MTZS_WinchNeedsRelease = false;
        }
        super.MTZS_StopPush(player);
    }

    protected bool MTZS_CheckCaptureGas(PlayerBase player, bool consume)
    {
        EntityAI canister = FindAttachmentBySlotName("GasCanister");
        if (!canister || canister.IsRuined() || !canister.HasEnergyManager())
        {
            player.MessageImportant("Fit a working gas canister to the sled before firing.");
            return false;
        }
        ComponentEnergyManager gas = canister.GetCompEM();
        if (gas.GetEnergy() >= MTZS_GAS_PER_SHOT && (!consume || gas.ConsumeEnergy(MTZS_GAS_PER_SHOT)))
            return true;
        player.MessageImportant("The gas canister is too low to fire the harpoon.");
        return false;
    }

    protected bool MTZS_ResolveCaptureShot(PlayerBase player)
    {
        bool caught = MTZS_CaptureAhead(player);
        MTZS_OnCaptureDischarged(caught);
        return caught;
    }

    protected bool MTZS_CaptureAhead(PlayerBase player)
    {
        ZombieBase infected = MTZS_FindCaptureTarget();
        if (!infected || !infected.MTZS_BeginTow(this))
        {
            player.MessageImportant("No clear infected ahead. Aim the front of the sled at an infected within 8 m.");
            return false;
        }
        if (!infected.MTZS_QueueCaptureStagger(this))
        {
            infected.MTZS_EndTow(this);
            return false;
        }
        m_MTZS_CaptureTarget = infected;
        m_MTZS_LineAttached = true;
        m_MTZS_LineTouched = GetGame().GetTickTime();
        SetSynchDirty();
        MTZS_UpdateVisuals();
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_UpdateCapture,100,true);
        return true;
    }

    bool MTZS_CanReelCapture(PlayerBase player)
    {
        return m_MTZS_LineAttached && player && m_MTZS_Pushing && m_MTZS_Pusher == player && player.GetParent() == this && player.IsAlive() && !player.IsUnconscious() && !player.GetItemInHands() && MTZS_FeetOnGround() && !IsRuined() && !IsSetForDeletion() && !GetHierarchyParent();
    }

    bool MTZS_StartReelCapture(PlayerBase player)
    {
        if (!GetGame().IsServer() || !m_MTZS_WinchSpaceDown || !m_MTZS_CaptureTarget || !MTZS_CanReelCapture(player)) return false;
        if (m_MTZS_Reeling) return true;
        vector goal;
        vector chest = m_MTZS_CaptureTarget.ModelToWorld("0 0.94 0");
        if (!MTZS_CaptureRayClear(MTZS_GetCaptureLineOrigin(),chest,m_MTZS_CaptureTarget) || !MTZS_ReelPathClear(m_MTZS_CaptureTarget,goal))
        {
            player.MessageImportant("The line is snagged. Release Space to retry, or let go of the handle and cut the line at the right rear.");
            return false;
        }
        m_MTZS_ReelOperator = player;
        m_MTZS_Reeling = true;
        m_MTZS_LastProgress = GetGame().GetTickTime();
        m_MTZS_WinchDrawAt = m_MTZS_LastProgress + MTZS_WINCH_REACH_SECONDS;
        m_MTZS_BestGap = vector.Distance(m_MTZS_CaptureTarget.GetPosition(),goal);
        SetSynchDirty();
        return true;
    }

    void MTZS_StopReelCapture(PlayerBase player)
    {
        if (!GetGame().IsServer() || !m_MTZS_Reeling || m_MTZS_ReelOperator != player) return;
        m_MTZS_Reeling = false;
        m_MTZS_ReelOperator = null;
        m_MTZS_LineTouched = GetGame().GetTickTime();
        if (m_MTZS_CaptureTarget) m_MTZS_CaptureTarget.MTZS_SetTowTarget(this,m_MTZS_CaptureTarget.GetPosition(),0,true);
        SetSynchDirty();
    }

    override bool MTZS_CanReleaseCapture(PlayerBase player)
    {
        if (m_MTZS_ParkingBrake) return super.MTZS_CanReleaseCapture(player);
        if (MTZS_GetBuildStage() < 4) return false;
        if (MTZS_IsSpringLatchClosed()) return MTZS_CanReachWinch(player,true);
        return m_MTZS_LineAttached && (!m_MTZS_Reeling || m_MTZS_ReelOperator == player) && MTZS_CanReachWinch(player);
    }

    override bool MTZS_ReleaseCapture(PlayerBase player)
    {
        if (m_MTZS_ParkingBrake) return super.MTZS_ReleaseCapture(player);
        if (!GetGame().IsServer() || !MTZS_CanReleaseCapture(player)) return false;
        if (MTZS_IsSpringLatchClosed()) MTZS_Release();
        else MTZS_ClearCapture(false);
        return true;
    }

    override protected void MTZS_Release()
    {
        m_MTZS_SpringLatchClosed = false;
        super.MTZS_Release();
    }

    override protected bool MTZS_ShouldExpireParkedTow(float now)
    {
        return !MTZS_IsSpringLatchClosed() && super.MTZS_ShouldExpireParkedTow(now);
    }

    protected void MTZS_ClearCapture(bool transferred)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateCapture);
        if (!transferred && m_MTZS_CaptureTarget) m_MTZS_CaptureTarget.MTZS_EndTow(this);
        m_MTZS_WinchNeedsRelease = m_MTZS_Pushing && m_MTZS_WinchSpaceDown;
        m_MTZS_WinchSpaceDown = false;
        m_MTZS_LineAttached = false;
        m_MTZS_Reeling = false;
        m_MTZS_ReelOperator = null;
        m_MTZS_CaptureTarget = null;
        SetSynchDirty();
        MTZS_UpdateVisuals();
    }

    protected void MTZS_PauseBlockedReel()
    {
        PlayerBase player = m_MTZS_ReelOperator;
        MTZS_StopReelCapture(player);
        if (player) player.MessageImportant("The line is snagged. Release Space to retry, or let go of the handle and cut the line at the right rear.");
    }

    protected bool MTZS_ReelPathClear(ZombieBase infected, out vector goal)
    {
        vector start = infected.GetPosition();
        m_MTZS_Exclusions.Clear();
        m_MTZS_Exclusions.Insert(this);
        m_MTZS_Exclusions.Insert(infected);
        vector expected = ModelToWorld("0 0 2");
        if (MTZS_TerrainAt(GetPosition(),0.15)) expected[1] = GetGame().SurfaceY(expected[0],expected[2]);
        if (!MTZS_FindFloor(expected,goal)) return false;
        vector travel = goal - start;
        travel[1] = 0;
        if (travel.LengthSq() < 0.01) return true;
        float reach = Math.Min(travel.Length(),0.55);
        travel.Normalize();
        // A rail or a roof may support the sled. Require the next native step
        // to have reachable flooring even if there is daylight below the line.
        vector support;
        if (!MTZS_FindFloor(start + travel * reach,support) || GetGame().GetWaterDepth(support) > 0.18) return false;
        vector bodyCenter = (start + support) * 0.5 + "0 0.99 0";
        if (GetGame().IsBoxCollidingGeometry(bodyCenter,travel.VectorToAngles(),Vector(0.48,1.54,reach + 0.38),ObjIntersectGeom,ObjIntersectView,m_MTZS_Exclusions)) return false;
        vector side = Vector(travel[2] * 0.22,0,-travel[0] * 0.22);
        start = start + "0 0.46 0";
        vector finish = goal + "0 0.46 0";
        return MTZS_CaptureRayClear(start + side,finish + side,infected) && MTZS_CaptureRayClear(start - side,finish - side,infected);
    }

    protected void MTZS_UpdateCapture()
    {
        ZombieBase infected = MTZS_GetCaptureTarget();
        float now = GetGame().GetTickTime();
        if (!infected || !infected.IsAlive() || infected.IsCrawling() || infected.IsBeingBackstabbed() || IsRuined() || IsSetForDeletion() || GetHierarchyParent() || m_MTZS_Hitched || m_MTZS_Occupied)
        {
            MTZS_ClearCapture(false);
            return;
        }
        vector start = infected.GetPosition();
        vector chest = infected.ModelToWorld("0 0.94 0");
        vector origin = MTZS_GetCaptureLineOrigin();
        if (vector.DistanceSq(origin,chest) > 100)
        {
            MTZS_ClearCapture(false);
            return;
        }
        if (m_MTZS_Reeling && (now - m_MTZS_LastInput >= 1.10 || !MTZS_CanReelCapture(m_MTZS_ReelOperator)))
            MTZS_StopReelCapture(m_MTZS_ReelOperator);
        if (!m_MTZS_Reeling)
        {
            if (m_MTZS_Pushing) m_MTZS_LineTouched = now;
            if (now - m_MTZS_LineTouched > 30 || !infected.MTZS_SetTowTarget(this,start,0,true)) MTZS_ClearCapture(false);
            return;
        }
        if (now < m_MTZS_WinchDrawAt || infected.MTZS_IsCaptureStaggering())
        {
            m_MTZS_LastProgress = now;
            if (!infected.MTZS_SetTowTarget(this,start,0,true)) MTZS_ClearCapture(false);
            return;
        }
        vector goal;
        if (!MTZS_CaptureRayClear(origin,chest,infected) || !MTZS_ReelPathClear(infected,goal))
        {
            MTZS_PauseBlockedReel();
            return;
        }
        vector relative = WorldToModel(start);
        if (relative[2] >= 1.25 && relative[2] <= 2.23 && Math.AbsFloat(relative[0]) <= 0.43 && Math.AbsFloat(relative[1]) < 0.75 && MTZS_RopeIsClear(infected))
        {
            bool transferred = infected.MTZS_SetTowTarget(this,start,0,true) && MTZS_CommitHitch(infected);
            if (transferred)
            {
                m_MTZS_SpringLatchClosed = true;
                MTZS_NotifyWinchLatch(m_MTZS_ReelOperator);
            }
            MTZS_ClearCapture(transferred);
            return;
        }
        float gap = vector.Distance(start,goal);
        if (gap + 0.065 < m_MTZS_BestGap)
        {
            m_MTZS_LastProgress = now;
            m_MTZS_BestGap = gap;
        }
        if (now - m_MTZS_LastProgress > 3.5)
        {
            MTZS_PauseBlockedReel();
            return;
        }
        if (!infected.MTZS_SetTowTarget(this,goal,DayZInfectedConstantsMovement.MOVEMENTSTATE_WALK))
            MTZS_ClearCapture(false);
    }

    override void EEDelete(EntityAI parent)
    {
        if (GetGame() && GetGame().IsServer())
        {
            MTZS_CancelGripShot();
            if (m_MTZS_LineAttached) MTZS_ClearCapture(false);
        }
        super.EEDelete(parent);
    }
};
