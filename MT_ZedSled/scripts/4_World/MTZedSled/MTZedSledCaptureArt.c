enum MTZS_CaptureRoute
{
    PARKED, LAUNCH, APPROACH_WAIST, ON_WAIST, APPROACH_CRADLE, RESEAT, AT_NOSE
}

modded class MT_ZedSledCapture
{
    protected int m_MTZS_FireEvent, m_MTZS_SeenFireEvent;
    protected int m_MTZS_DischargeCode, m_MTZS_SeenDischarge, m_MTZS_PendingShots;
    protected int m_MTZS_PendingMuzzlePuffs;
    protected bool m_MTZS_LastShotCaught, m_MTZS_TravelCaught, m_MTZS_AdoptStreamedCapture;
    protected int m_MTZS_Route = MTZS_CaptureRoute.PARKED;
    protected float m_MTZS_RouteAge;
    protected float m_MTZS_LeverStarted = -1;
    protected float m_MTZS_DrumSpinAt = -1;
    protected float m_MTZS_DrumTick, m_MTZS_DrumPhase, m_MTZS_LeverPhase;
    protected Object m_MTZS_LeverVisual, m_MTZS_DrumVisual, m_MTZS_LatchVisual;
    protected vector m_MTZS_LeverModelMount, m_MTZS_DrumModelMount, m_MTZS_LatchModelMount;
    protected vector m_MTZS_LeverPivot = "0.325 0.85 -0.71";
    protected float m_MTZS_AppliedLever = -1, m_MTZS_AppliedDrum = -1, m_MTZS_AppliedLatch = -1;
    protected float m_MTZS_LatchPhase, m_MTZS_LatchFrom, m_MTZS_RetryArtAt;
    protected float m_MTZS_LatchStarted = -1;
    protected bool m_MTZS_LatchWantsClosed, m_MTZS_ArtSyncSeen, m_MTZS_ArtInitialized;
    protected bool m_MTZS_DockSoundArmed;
    protected int m_MTZS_MountedArtStage = -1;
    protected Object m_MTZS_Yoke, m_MTZS_WaistEye, m_MTZS_CheekLeft, m_MTZS_CheekRight, m_MTZS_TowArm, m_MTZS_TowArmEnd, m_MTZS_CaptureLead;
    protected vector m_MTZS_YokeMount, m_MTZS_CheekLeftMount, m_MTZS_CheekRightMount, m_MTZS_TowArmMount, m_MTZS_TowArmEndMount;
    protected vector m_MTZS_LeadMount, m_MTZS_LeadTip;
    protected vector m_MTZS_YokePark = "0 0.611 1.245";
    protected vector m_MTZS_YokeClear = "0 0.611 1.745";
    protected vector m_MTZS_LineGuide = "0 0.611 0.925";
    protected vector m_MTZS_ArmPivot = "-0.349 0.166 0.398";
    protected vector m_MTZS_ArmParkTip = "-0.349 0.166 -0.342";
    protected vector m_MTZS_WaistEyeMount, m_MTZS_EyeOffset = "0 0 -0.096";
    protected float m_MTZS_WaistRailX = 0.211, m_MTZS_WaistRailZ = 0.174;
    protected float m_MTZS_WaistX = 1, m_MTZS_WaistZ = 1, m_MTZS_WaistShift, m_MTZS_WaistSide;
    protected float m_MTZS_FitX = 1, m_MTZS_FitZ = 1, m_MTZS_FitFromX = 1, m_MTZS_FitFromZ = 1;
    protected vector m_MTZS_CheekLeftPivot = "-0.114 0 -0.175";
    protected vector m_MTZS_CheekRightPivot = "0.114 0 -0.175";
    protected vector m_MTZS_YokeCenter, m_MTZS_YokeForward, m_MTZS_YokeUp;
    protected vector m_MTZS_TravelFrom, m_MTZS_TravelFromForward, m_MTZS_TravelFromUp;
    protected vector m_MTZS_WaistLocal, m_MTZS_WaistForward, m_MTZS_WaistUp;
    protected ZombieBase m_MTZS_YokeActor;
    protected int m_MTZS_Pelvis = -1, m_MTZS_Spine1 = -1, m_MTZS_Spine2 = -1;
    protected int m_MTZS_LeftHip = -1, m_MTZS_RightHip = -1;
    protected float m_MTZS_TravelPhase, m_MTZS_TravelStartPhase;
    protected float m_MTZS_CheekPhase = 1, m_MTZS_ArmPhase, m_MTZS_RetryRig;
    protected bool m_MTZS_RigPresented, m_MTZS_YokeAttached, m_MTZS_HaveWaist;

    void MT_ZedSledCapture()
    {
        RegisterNetSyncVariableInt("m_MTZS_FireEvent",0,255);
        RegisterNetSyncVariableInt("m_MTZS_DischargeCode",0,256);
        if (GetGame().IsServer())
        {
            // Zero exists only on a client waiting for its first snapshot.
            // Even an unused sled sends the authority's parked baseline.
            m_MTZS_DischargeCode = 1;
            SetSynchDirty();
        }
    }

    float MTZS_GetCaptureLeverVisualPhase() { return m_MTZS_LeverPhase; }
    float MTZS_GetTriggerReach()
    {
        if (m_MTZS_LeverStarted < 0) return 0;
        float elapsed = GetGame().GetTickTime() - m_MTZS_LeverStarted;
        return MTZS_RigEase(Math.Min(elapsed / 0.30,(1.0 - elapsed) / 0.20));
    }
    float MTZS_GetCaptureDrumVisualPhase() { return m_MTZS_DrumPhase; }
    float MTZS_GetSpringLatchVisualPhase() { return m_MTZS_LatchPhase; }
    float MTZS_GetYokeTravelPhase() { return m_MTZS_TravelPhase; }
    int MTZS_GetCaptureShotSerial()
    {
        if (m_MTZS_DischargeCode == 0) return 0;
        return (m_MTZS_DischargeCode - 1) / 2;
    }
    int MTZS_GetCaptureRouteState() { return m_MTZS_Route; }
    float MTZS_GetCaptureCheekPhase() { return m_MTZS_CheekPhase; }
    float MTZS_GetTowArmPhase() { return m_MTZS_ArmPhase; }
    Object MTZS_GetCaptureYokeVisual() { return m_MTZS_Yoke; }
    Object MTZS_GetCaptureWaistEyeVisual() { return m_MTZS_WaistEye; }
    Object MTZS_GetCaptureCheekLeftVisual() { return m_MTZS_CheekLeft; }
    Object MTZS_GetCaptureCheekRightVisual() { return m_MTZS_CheekRight; }
    Object MTZS_GetTowArmVisual() { return m_MTZS_TowArm; }
    Object MTZS_GetTowArmEndVisual() { return m_MTZS_TowArmEnd; }
    Object MTZS_GetCaptureLeadVisual() { return m_MTZS_CaptureLead; }

    vector MTZS_GetCaptureCrankGrip()
    {
        float angle = m_MTZS_DrumPhase * Math.PI2;
        return Vector(0.48,0.74 + 0.08 * Math.Cos(angle),-0.68 + 0.08 * Math.Sin(angle));
    }

    bool MTZS_TryCaptureOperatorPose(PlayerBase player, out vector position)
    {
        if (!MTZS_CanFireCapture(player) || !player.IsPlayerInStance(DayZPlayerConstants.STANCEMASK_ERECT)) return false;
        if (!DayZPlayerUtils.PlayerCanChangeStance(player,DayZPlayerConstants.STANCEIDX_ERECT)) return false;

        vector socket = "0.54 0 -1.075";
        if (MemoryPointExists("capture_operator"))
            socket = GetMemoryPointPos("capture_operator");
        vector expected = ModelToWorld(socket);
        m_MTZS_Exclusions.Clear();
        m_MTZS_Exclusions.Insert(this);
        m_MTZS_Exclusions.Insert(player);
        if (!MTZS_FindFloor(expected,position)) return false;
        if (Math.AbsFloat(position[1] - expected[1]) > 0.24) return false;

        // The authored hand travels to a lever 95 cm above the operator's feet.
        vector lever = ModelToWorld("0.36 0.95 -0.68");
        if (Math.AbsFloat(lever[1] - position[1] - 0.95) > 0.12) return false;
        vector approach = player.GetPosition() - position;
        if (approach.LengthSq() > 1.32) return false;
        vector here = WorldToModel(player.GetPosition());
        if (here[2] > -0.81 && here[0] < 0.47) return false;
        approach[1] = 0;
        float travel = approach.Length();
        if (travel > 0.10)
        {
            vector midpoint = (player.GetPosition() + position) * 0.5 + "0 0.94 0";
            vector sweepSize = Vector(0.46,1.68,travel + 0.42);
            if (GetGame().IsBoxCollidingGeometry(midpoint,approach.VectorToAngles(),sweepSize,ObjIntersectGeom,ObjIntersectView,m_MTZS_Exclusions)) return false;
        }
        vector center = position + "0 0.94 0";
        if (GetGame().IsBoxCollidingGeometry(center,GetDirection().VectorToAngles(),"0.46 1.68 0.42",ObjIntersectGeom,ObjIntersectView,m_MTZS_Exclusions))
            return false;
        return MTZS_CaptureRayClear(player.GetPosition() + "0 0.90 0",center,player);
    }

    override void MTZS_BeginFireVisual()
    {
        if (GetGame().IsServer())
        {
            m_MTZS_FireEvent = (m_MTZS_FireEvent + 1) % 256;
            SetSynchDirty();
        }
        if (GetGame().IsDedicatedServer()) return;
        m_MTZS_LeverStarted = GetGame().GetTickTime();
        MTZS_UpdateVisuals();
    }

    override void MTZS_OnCaptureDischarged(bool caught)
    {
        if (!GetGame().IsServer()) return;
        if (!GetGame().IsDedicatedServer() && !m_MTZS_ArtSyncSeen) MTZS_PrimeCaptureArt();
        m_MTZS_DischargeCode = 1 + ((MTZS_GetCaptureShotSerial() + 1) % 128) * 2;
        if (caught) m_MTZS_DischargeCode++;
        SetSynchDirty();
        if (!GetGame().IsDedicatedServer())
        {
            MTZS_QueueDischarges();
            MTZS_UpdateVisuals();
        }
    }

    protected void MTZS_QueueDischarges()
    {
        // The shot outcome travels with its serial. A trigger pull cancelled
        // before discharge animates the lever but leaves the clasp in its rack.
        int count = (MTZS_GetCaptureShotSerial() - m_MTZS_SeenDischarge + 128) % 128;
        if (count == 0) return;
        // A confirmed grip shot is already at lever contact on the server.
        // If start and discharge arrive together, sample the hand at the stop.
        if (MTZS_GetPusher())
            m_MTZS_LeverStarted = GetGame().GetTickTime() - MTZS_LEVER_CONTACT_MS * 0.001;
        m_MTZS_SeenDischarge = MTZS_GetCaptureShotSerial();
        // The mechanical replay shortens a backlog. Keep one puff for every
        // confirmed discharge, including misses, without spawning them all at once.
        m_MTZS_PendingMuzzlePuffs += count;
        m_MTZS_AdoptStreamedCapture = false;
        m_MTZS_HaveWaist = false;
        m_MTZS_YokeActor = null;
        // Coalesced old shots have already lost their targets. Present one
        // return before the newest shot, even on a very late snapshot.
        m_MTZS_PendingShots = Math.Min(2,m_MTZS_PendingShots + count);
        m_MTZS_LastShotCaught = ((m_MTZS_DischargeCode - 1) % 2) == 1;
    }

    protected void MTZS_PrimeCaptureArt()
    {
        if (m_MTZS_DischargeCode == 0 || m_MTZS_ArtSyncSeen) return;
        // Prime on the first available authority snapshot, including when
        // the render frame runs before its synchronization callback.
        m_MTZS_ArtSyncSeen = true;
        m_MTZS_SeenFireEvent = m_MTZS_FireEvent;
        m_MTZS_SeenDischarge = MTZS_GetCaptureShotSerial();
        m_MTZS_AdoptStreamedCapture = MTZS_HasCaptureLine() || MTZS_IsSpringLatchClosed();
        m_MTZS_LatchWantsClosed = m_MTZS_AdoptStreamedCapture && MTZS_IsSpringLatchClosed() && MTZS_GetTetherVisualTarget();
        m_MTZS_LatchPhase = 0;
        if (m_MTZS_LatchWantsClosed) m_MTZS_LatchPhase = 1;
        m_MTZS_LatchStarted = -1;
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        if (GetGame().IsDedicatedServer()) return;
        float now = GetGame().GetTickTime();
        if (!m_MTZS_ArtSyncSeen)
            MTZS_PrimeCaptureArt();
        else
        {
            if (m_MTZS_FireEvent != m_MTZS_SeenFireEvent)
            {
                m_MTZS_SeenFireEvent = m_MTZS_FireEvent;
                // The operator starts the mechanical action locally with the hand.
                if (m_MTZS_LeverStarted < 0 || now - m_MTZS_LeverStarted > 0.32)
                    m_MTZS_LeverStarted = now;
            }
            MTZS_QueueDischarges();
        }
        MTZS_UpdateVisuals();
    }

    override protected bool MTZS_MountedArtNeedsFrames()
    {
        if (MTZS_GetBuildStage() < 3) return false;
        return !m_MTZS_ArtInitialized || m_MTZS_LeverStarted >= 0 || m_MTZS_DrumSpinAt >= 0 || MTZS_IsCaptureReeling() || m_MTZS_LatchStarted >= 0 || m_MTZS_Route != MTZS_CaptureRoute.PARKED || m_MTZS_PendingShots > 0 || m_MTZS_PendingMuzzlePuffs > 0 || m_MTZS_ArmPhase > 0;
    }

    protected ParticleSource MTZS_PlayMuzzlePuff()
    {
        ParticleManager manager = ParticleManager.GetInstance();
        if (!manager) return null;
        vector chassis[4];
        GetRenderTransform(chassis);
        vector position;
        if (MemoryPointExists("capture_muzzle"))
            position = GetMemoryPointPos("capture_muzzle").Multiply4(chassis);
        else
            position = MTZS_GetCaptureLineOrigin();

        ParticleSource puff = manager.CreateInWorld(ParticleList.GUN_LONG_WINDED_SMOKE_SMALL,position);
        if (!puff) return null;

        // Both vanilla emitters point along their local +X. Aim that axis
        // forward along the sled and let the released smoke drift in world space.
        vector plume[4];
        plume[0] = chassis[2];
        plume[1] = chassis[1];
        plume[2] = chassis[0] * -1;
        plume[3] = position;
        puff.SetTransform(plume);
        puff.PlayParticle();
        return puff;
    }

    protected void MTZS_AdvanceLatch(float now)
    {
        bool closed = MTZS_IsSpringLatchClosed() && m_MTZS_ArmPhase >= 0.68;
        if (closed != m_MTZS_LatchWantsClosed)
        {
            m_MTZS_LatchWantsClosed = closed;
            m_MTZS_DockSoundArmed = closed;
            m_MTZS_LatchFrom = m_MTZS_LatchPhase;
            m_MTZS_LatchStarted = now;
        }
        if (m_MTZS_LatchStarted < 0) return;

        float target = 0;
        float travelTime = 0.25 * m_MTZS_LatchFrom;
        if (closed)
        {
            target = 1;
            travelTime = 0.18 * (1 - m_MTZS_LatchFrom);
        }
        float elapsed = now - m_MTZS_LatchStarted;
        if (elapsed < travelTime)
        {
            float fraction = elapsed / travelTime;
            m_MTZS_LatchPhase = m_MTZS_LatchFrom + (target - m_MTZS_LatchFrom) * fraction * fraction * (3 - 2 * fraction);
            return;
        }
        if (closed && m_MTZS_DockSoundArmed)
        {
            m_MTZS_DockSoundArmed = false;
            MTZS_PlayAudioCue("MTZS_DockLatch_SoundSet","0 0.173 0.682");
        }
        float settle = (elapsed - travelTime) / 0.14;
        if (closed && settle < 1)
        {
            // After contact the gate rebounds up to three degrees into the
            // open space; it never swings through its closed metal stop.
            float rebound = Math.Sin(settle * Math.PI);
            m_MTZS_LatchPhase = 1 - 0.03 * (1 - m_MTZS_LatchFrom) * rebound * rebound;
            return;
        }
        m_MTZS_LatchPhase = target;
        m_MTZS_LatchStarted = -1;
    }

    protected bool MTZS_RigComplete()
    {
        return m_MTZS_Yoke && m_MTZS_WaistEye && m_MTZS_CheekLeft && m_MTZS_CheekRight && m_MTZS_TowArm && m_MTZS_TowArmEnd && m_MTZS_CaptureLead;
    }

    protected void MTZS_PrepareCaptureRig()
    {
        float now = GetGame().GetTickTime();
        if (MTZS_RigComplete() || now < m_MTZS_RetryRig) return;
        m_MTZS_RetryRig = now + 0.5;
        if (MemoryPointExists("capture_yoke_park")) m_MTZS_YokePark = GetMemoryPointPos("capture_yoke_park");
        if (MemoryPointExists("capture_yoke_clear")) m_MTZS_YokeClear = GetMemoryPointPos("capture_yoke_clear");
        if (MemoryPointExists("capture_line_guide")) m_MTZS_LineGuide = GetMemoryPointPos("capture_line_guide");
        if (MemoryPointExists("capture_arm_pivot")) m_MTZS_ArmPivot = GetMemoryPointPos("capture_arm_pivot");
        if (MemoryPointExists("capture_arm_park_tip")) m_MTZS_ArmParkTip = GetMemoryPointPos("capture_arm_park_tip");
        if (!m_MTZS_Yoke)
        {
            m_MTZS_Yoke = MTZS_NewCapturePart("MT_ZedSledCaptureYokeVisual",m_MTZS_YokeMount);
            if (m_MTZS_Yoke)
            {
                if (m_MTZS_Yoke.MemoryPointExists("waist_side")) m_MTZS_WaistRailX = vector.Distance(m_MTZS_Yoke.GetMemoryPointPos("waist_side"),m_MTZS_YokeMount);
                if (m_MTZS_Yoke.MemoryPointExists("waist_back")) m_MTZS_WaistRailZ = vector.Distance(m_MTZS_Yoke.GetMemoryPointPos("waist_back"),m_MTZS_YokeMount);
                if (m_MTZS_Yoke.MemoryPointExists("cheek_left")) m_MTZS_CheekLeftPivot = m_MTZS_Yoke.GetMemoryPointPos("cheek_left") - m_MTZS_YokeMount;
                if (m_MTZS_Yoke.MemoryPointExists("cheek_right")) m_MTZS_CheekRightPivot = m_MTZS_Yoke.GetMemoryPointPos("cheek_right") - m_MTZS_YokeMount;
            }
        }
        if (!m_MTZS_WaistEye)
        {
            m_MTZS_WaistEye = MTZS_NewCapturePart("MT_ZedSledCaptureWaistEyeVisual",m_MTZS_WaistEyeMount);
            if (m_MTZS_WaistEye && m_MTZS_WaistEye.MemoryPointExists("eye"))
                m_MTZS_EyeOffset = m_MTZS_WaistEye.GetMemoryPointPos("eye") - m_MTZS_WaistEyeMount;
        }
        if (!m_MTZS_CheekLeft) m_MTZS_CheekLeft = MTZS_NewCapturePart("MT_ZedSledCaptureCheekLeftVisual",m_MTZS_CheekLeftMount);
        if (!m_MTZS_CheekRight) m_MTZS_CheekRight = MTZS_NewCapturePart("MT_ZedSledCaptureCheekRightVisual",m_MTZS_CheekRightMount);
        if (!m_MTZS_TowArm) m_MTZS_TowArm = MTZS_NewCapturePart("MT_ZedSledCaptureArmVisual",m_MTZS_TowArmMount);
        if (!m_MTZS_TowArmEnd) m_MTZS_TowArmEnd = MTZS_NewCapturePart("MT_ZedSledCaptureArmEndVisual",m_MTZS_TowArmEndMount);
        if (!m_MTZS_CaptureLead)
        {
            m_MTZS_CaptureLead = MTZS_NewCapturePart("MT_ZedSledTowVisual",m_MTZS_LeadMount);
            if (m_MTZS_CaptureLead) MTZS_ReadVisualEnds(m_MTZS_CaptureLead,1,m_MTZS_LeadMount,m_MTZS_LeadTip);
        }
    }

    protected float MTZS_RigEase(float t)
    {
        t = Math.Clamp(t,0,1);
        return t * t * (3 - 2 * t);
    }

    // Model basename includes all color variants and inherited types. Values are
    // clothed waist half-width, half-depth and forward center in actor space.
    protected vector MTZS_WaistFitForModel(string model, out float lateralOffset)
    {
        lateralOffset = 0;
        model.ToLower();
        switch (model)
        {
            case "armyofficer_fat_f":
                lateralOffset = -0.0023;
                return "0.1871 0.1669 0.0110";
            case "armyofficer_fat_m":
            case "policeman_fat_m":
                lateralOffset = -0.0027;
                return "0.2186 0.1814 0.0169";
            case "bluecollar_fat_f":
                lateralOffset = -0.0010;
                return "0.2041 0.1705 0.0042";
            case "citizena_normal_f":
                lateralOffset = 0.0012;
                return "0.1922 0.1446 -0.0001";
            case "citizena_skinny_m":
                lateralOffset = -0.0025;
                return "0.1904 0.1516 -0.0076";
            case "citizenb_fat_m":
                lateralOffset = 0.0060;
                return "0.2046 0.1787 0.0123";
            case "citizenb_skinny_f":
                lateralOffset = -0.0025;
                return "0.1573 0.1266 0.0023";
            case "clerka_normal_f":
                lateralOffset = 0.0003;
                return "0.1694 0.1340 -0.0081";
            case "clerkb_fat_f":
                lateralOffset = -0.0003;
                return "0.1932 0.1661 0.0085";
            case "clerk_fat_m":
                lateralOffset = -0.0021;
                return "0.2047 0.1721 0.0280";
            case "commercialpilot_old_m":
                lateralOffset = 0.0048;
                return "0.1930 0.1728 0.0320";
            case "constructionworker_normal_m":
                lateralOffset = -0.0016;
                return "0.2009 0.1609 -0.0006";
            case "coveralls":
                lateralOffset = -0.0035;
                return "0.2005 0.1590 -0.0108";
            case "doctor_fat_m":
                lateralOffset = 0.0020;
                return "0.2101 0.1805 0.0232";
            case "doctor_skinny_f":
                lateralOffset = 0.0015;
                return "0.2022 0.1564 0.0060";
            case "eastsoldier_normal_navy_f":
                lateralOffset = 0.0001;
                return "0.1859 0.1386 0.0036";
            case "farmer_above0":
            case "santa":
                lateralOffset = 0.0016;
                return "0.1966 0.1651 0.0330";
            case "firefighter_normal_m":
                lateralOffset = -0.0002;
                return "0.2032 0.1579 0.0050";
            case "fisherman_old_m":
                lateralOffset = 0.0066;
                return "0.1892 0.1432 0.0071";
            case "gamedev_m":
                lateralOffset = -0.0045;
                return "0.1922 0.1458 0.0082";
            case "heavyindustryworker_normal_m":
                lateralOffset = 0.0009;
                return "0.1961 0.1563 0.0090";
            case "hermit_above0":
            case "hermit_newbindpose":
                lateralOffset = 0.0004;
                return "0.1684 0.1278 0.0137";
            case "hiker_skinny_f":
                lateralOffset = -0.0026;
                return "0.1787 0.1332 0.0041";
            case "hiker_skinny_m":
                lateralOffset = -0.0000;
                return "0.1896 0.1540 0.0005";
            case "hunter_old_m":
                lateralOffset = 0.0095;
                return "0.1907 0.1635 -0.0031";
            case "jacket_above0":
                lateralOffset = 0.0063;
                return "0.2175 0.1826 -0.0308";
            case "jogger_skinny_f":
                lateralOffset = -0.0016;
                return "0.1635 0.1154 0.0102";
            case "jogger_skinny_m":
                lateralOffset = 0.0015;
                return "0.1841 0.1466 0.0030";
            case "journalist_normal_f":
                lateralOffset = -0.0029;
                return "0.1808 0.1462 -0.0031";
            case "journalist_skinny_m":
                lateralOffset = -0.0018;
                return "0.1868 0.1534 -0.0008";
            case "mechanic_normal_f":
                lateralOffset = -0.0015;
                return "0.1711 0.1303 0.0142";
            case "mechanic_skinny_m":
                lateralOffset = 0.0021;
                return "0.1733 0.1394 -0.0020";
            case "milkmaid_old_f":
                lateralOffset = 0.0023;
                return "0.1865 0.1485 -0.0204";
            case "motobiker_fat_m":
                lateralOffset = -0.0018;
                return "0.2058 0.1864 0.0217";
            case "mummy":
                lateralOffset = 0.0006;
                return "0.1639 0.1238 0.0123";
            case "nbcinfected_grey":
            case "nbcinfected_yellow":
                lateralOffset = 0.0018;
                return "0.1949 0.1553 0.0045";
            case "nurse_fat_f":
                lateralOffset = 0.0000;
                return "0.1834 0.1554 0.0099";
            case "offshoreworker_normal_m":
                lateralOffset = -0.0024;
                return "0.1979 0.1618 0.0210";
            case "paramedic_normal_f":
                lateralOffset = 0.0009;
                return "0.1959 0.1436 0.0026";
            case "paramedic_normal_m":
                lateralOffset = 0.0012;
                return "0.1970 0.1568 0.0085";
            case "patient_old_f":
                lateralOffset = -0.0003;
                return "0.1887 0.1479 0.0060";
            case "patient_skinny_m":
                lateralOffset = -0.0031;
                return "0.1664 0.1429 0.0031";
            case "patrol_normal_m":
            case "patrol_normal_winter_m":
                lateralOffset = 0.0037;
                return "0.1868 0.1608 -0.0008";
            case "policemanspecialforce_normal_m":
                lateralOffset = -0.0021;
                return "0.1847 0.1528 0.0032";
            case "policewoman_normal_f":
                lateralOffset = -0.0016;
                return "0.1864 0.1386 0.0030";
            case "priestpop_skinny_m":
                lateralOffset = 0.0015;
                return "0.1733 0.1421 0.0003";
            case "prisoner_skinny_m":
                lateralOffset = -0.0023;
                return "0.1632 0.1228 0.0034";
            case "shortskirt_above0":
                lateralOffset = 0.0001;
                return "0.1816 0.1343 -0.0092";
            case "skater_young_f":
                lateralOffset = -0.0026;
                return "0.1758 0.1317 0.0074";
            case "skater_young_m":
                lateralOffset = -0.0009;
                return "0.1878 0.1536 0.0098";
            case "soldier_normal_m":
                lateralOffset = 0.0017;
                return "0.1994 0.1530 0.0065";
            case "survivor_normal_f":
                lateralOffset = 0.0001;
                return "0.1796 0.1345 0.0051";
            case "ussoldier_normal_m":
                lateralOffset = -0.0018;
                return "0.1975 0.1572 0.0122";
            case "villager_old_f":
                lateralOffset = -0.0004;
                return "0.1902 0.1466 -0.0230";
            case "villager_old_m":
                lateralOffset = 0.0010;
                return "0.1883 0.1536 0.0063";
            case "zmbf_soldiernormal":
                lateralOffset = 0.0016;
                return "0.1935 0.1511 0.0086";
            case "zmbf_ussoldier_normal":
                lateralOffset = -0.0015;
                return "0.1998 0.1402 0.0073";
        }
        return "0.195 0.158 0.006";
    }

    protected void MTZS_SampleYokeWaist(ZombieBase actor, vector target[4], vector chassis[4])
    {
        if (m_MTZS_YokeActor != actor)
        {
            m_MTZS_YokeActor = actor;
            m_MTZS_Pelvis = actor.GetBoneIndexByName("Pelvis");
            m_MTZS_Spine1 = actor.GetBoneIndexByName("Spine1");
            m_MTZS_Spine2 = actor.GetBoneIndexByName("Spine2");
            m_MTZS_LeftHip = actor.GetBoneIndexByName("LeftUpLeg");
            m_MTZS_RightHip = actor.GetBoneIndexByName("RightUpLeg");
            vector fit = MTZS_WaistFitForModel(actor.GetModelName(),m_MTZS_WaistSide);
            m_MTZS_WaistX = fit[0] / 0.190;
            m_MTZS_WaistZ = fit[1] / 0.155;
            m_MTZS_WaistShift = fit[2] + 0.003;
        }
        vector center = "0 1.055 -0.003";
        vector vertical = vector.Up;
        if (m_MTZS_Spine1 != -1)
        {
            vector middle = actor.GetBonePositionMS(m_MTZS_Spine1);
            if (middle[1] > 0.25 && middle[1] < 1.55) center = middle - "0 0.005 0";
        }
        if (m_MTZS_Pelvis != -1 && m_MTZS_Spine2 != -1)
        {
            vector pelvis = actor.GetBonePositionMS(m_MTZS_Pelvis);
            vector span = actor.GetBonePositionMS(m_MTZS_Spine2) - pelvis;
            if (pelvis[1] > 0.20 && span.LengthSq() > 0.003 && span.LengthSq() < 0.08)
            {
                center = pelvis + span * 0.402;
                vertical = span.Normalized();
            }
        }
        vector lateral = "1 0 0";
        if (m_MTZS_LeftHip != -1 && m_MTZS_RightHip != -1)
        {
            vector hips = actor.GetBonePositionMS(m_MTZS_RightHip) - actor.GetBonePositionMS(m_MTZS_LeftHip);
            if (hips[0] < 0) hips = hips * -1;
            if (hips.LengthSq() > 0.008 && hips.LengthSq() < 0.16) lateral = hips.Normalized();
        }
        vector forward = lateral.Cross(vertical).Normalized();
        lateral = vertical.Cross(forward).Normalized();
        center += forward * m_MTZS_WaistShift + lateral * m_MTZS_WaistSide;
        m_MTZS_WaistLocal = center.Multiply4(target).InvMultiply4(chassis);
        m_MTZS_WaistForward = forward.Multiply3(target).InvMultiply3(chassis);
        m_MTZS_WaistUp = vertical.Multiply3(target).InvMultiply3(chassis);
        m_MTZS_HaveWaist = true;
    }

    protected void MTZS_StartYokeRoute(int route)
    {
        // A streamed, already fitted waist goes directly to ON_WAIST. The
        // arrival cue belongs only to a clasp that actually flew to this actor.
        if (route == MTZS_CaptureRoute.LAUNCH)
            MTZS_PlayAudioCue("MTZS_GasPop_SoundSet",m_MTZS_YokePark);
        else if (route == MTZS_CaptureRoute.ON_WAIST && m_MTZS_Route == MTZS_CaptureRoute.APPROACH_WAIST)
            MTZS_PlayAudioCue("MTZS_CatchChatter_SoundSet",m_MTZS_WaistLocal);
        else if (route == MTZS_CaptureRoute.APPROACH_CRADLE || (route == MTZS_CaptureRoute.RESEAT && m_MTZS_Route == MTZS_CaptureRoute.AT_NOSE && m_MTZS_TravelCaught))
            MTZS_PlayAudioCue("MTZS_ReleaseSnap_SoundSet",m_MTZS_YokeCenter);
        m_MTZS_Route = route;
        m_MTZS_RouteAge = 0;
        m_MTZS_TravelFrom = m_MTZS_YokeCenter;
        m_MTZS_TravelFromForward = m_MTZS_YokeForward;
        m_MTZS_TravelFromUp = m_MTZS_YokeUp;
        m_MTZS_FitFromX = m_MTZS_FitX;
        m_MTZS_FitFromZ = m_MTZS_FitZ;
        m_MTZS_TravelStartPhase = m_MTZS_TravelPhase;
    }

    protected void MTZS_PlaceYoke(vector center, vector facing, vector upright, float sizeX, float sizeZ, float phase)
    {
        m_MTZS_YokeCenter = center;
        m_MTZS_YokeForward = facing;
        m_MTZS_YokeUp = upright;
        m_MTZS_FitX = sizeX;
        m_MTZS_FitZ = sizeZ;
        m_MTZS_TravelPhase = phase;
    }

    protected void MTZS_BlendYoke(vector center, vector facing, vector upright, float sizeX, float sizeZ, float phase, float time)
    {
        float blend = MTZS_RigEase(time);
        vector up = vector.Lerp(m_MTZS_TravelFromUp,upright,blend).Normalized();
        // An infected facing the sled can be a full half-turn from the cradle.
        vector side = up.Cross(m_MTZS_TravelFromForward).Normalized();
        vector initial = side.Cross(up).Normalized();
        float yaw = Math.Atan2(vector.Dot(facing,side),vector.Dot(facing,initial)) * blend;
        vector direction = initial * Math.Cos(yaw) + side * Math.Sin(yaw);
        vector position = vector.Lerp(m_MTZS_TravelFrom,center,blend);
        MTZS_PlaceYoke(position,direction,up,Math.Lerp(m_MTZS_FitFromX,sizeX,blend),Math.Lerp(m_MTZS_FitFromZ,sizeZ,blend),Math.Lerp(m_MTZS_TravelStartPhase,phase,blend));
    }

    protected void MTZS_UpdateYokePose(bool captured, float dt)
    {
        bool canFit = captured && m_MTZS_HaveWaist;
        if (!m_MTZS_RigPresented)
            MTZS_PlaceYoke(m_MTZS_YokePark,"0 0 1",vector.Up,1,1,0);

        if (m_MTZS_AdoptStreamedCapture)
        {
            if (canFit)
            {
                MTZS_StartYokeRoute(MTZS_CaptureRoute.ON_WAIST);
                if (MTZS_IsSpringLatchClosed())
                {
                    m_MTZS_ArmPhase = 1;
                    m_MTZS_LatchWantsClosed = true;
                    m_MTZS_LatchPhase = 1;
                    m_MTZS_LatchStarted = -1;
                }
            }
            if (canFit || !captured) m_MTZS_AdoptStreamedCapture = false;
        }

        if (m_MTZS_Route == MTZS_CaptureRoute.PARKED)
        {
            if (m_MTZS_PendingShots > 0)
            {
                m_MTZS_PendingShots--;
                m_MTZS_TravelCaught = m_MTZS_PendingShots == 0 && m_MTZS_LastShotCaught;
                MTZS_StartYokeRoute(MTZS_CaptureRoute.LAUNCH);
            }
            else if (canFit)
            {
                // A line lease can become visible before its corresponding actor.
                m_MTZS_TravelCaught = true;
                MTZS_StartYokeRoute(MTZS_CaptureRoute.LAUNCH);
            }
        }
        else if (m_MTZS_Route == MTZS_CaptureRoute.AT_NOSE)
        {
            if (m_MTZS_TravelCaught && canFit && m_MTZS_PendingShots == 0)
                MTZS_StartYokeRoute(MTZS_CaptureRoute.APPROACH_WAIST);
            else if (m_MTZS_RouteAge >= 0.06 && (!m_MTZS_TravelCaught || !captured || m_MTZS_PendingShots > 0))
                MTZS_StartYokeRoute(MTZS_CaptureRoute.RESEAT);
        }
        else if (m_MTZS_Route == MTZS_CaptureRoute.APPROACH_WAIST || m_MTZS_Route == MTZS_CaptureRoute.ON_WAIST)
        {
            // Snapshot the visible pose before leaving the actor, including a
            // half-finished acquisition. The same seven props follow the return.
            if (!captured || m_MTZS_PendingShots > 0)
                MTZS_StartYokeRoute(MTZS_CaptureRoute.APPROACH_CRADLE);
        }

        m_MTZS_RouteAge += dt;
        switch (m_MTZS_Route)
        {
            case MTZS_CaptureRoute.LAUNCH:
                // Keep the body, jaws and eye square to the runners through
                // the entire forward stroke; the waist can be off to either side.
                MTZS_BlendYoke(m_MTZS_YokeClear,"0 0 1",vector.Up,1,1,0.26,m_MTZS_RouteAge / (MTZS_NOSE_TRAVEL_MS * 0.001));
                if (m_MTZS_RouteAge >= MTZS_NOSE_TRAVEL_MS * 0.001) MTZS_StartYokeRoute(MTZS_CaptureRoute.AT_NOSE);
                break;
            case MTZS_CaptureRoute.AT_NOSE:
                MTZS_PlaceYoke(m_MTZS_YokeClear,"0 0 1",vector.Up,1,1,0.26);
                break;
            case MTZS_CaptureRoute.APPROACH_WAIST:
                MTZS_BlendYoke(m_MTZS_WaistLocal,m_MTZS_WaistForward,m_MTZS_WaistUp,m_MTZS_WaistX,m_MTZS_WaistZ,1,m_MTZS_RouteAge / (MTZS_WAIST_TRAVEL_MS * 0.001));
                if (m_MTZS_RouteAge >= MTZS_WAIST_TRAVEL_MS * 0.001) MTZS_StartYokeRoute(MTZS_CaptureRoute.ON_WAIST);
                break;
            case MTZS_CaptureRoute.ON_WAIST:
                MTZS_PlaceYoke(m_MTZS_WaistLocal,m_MTZS_WaistForward,m_MTZS_WaistUp,m_MTZS_WaistX,m_MTZS_WaistZ,1);
                break;
            case MTZS_CaptureRoute.APPROACH_CRADLE:
                MTZS_BlendYoke(m_MTZS_YokeClear,"0 0 1",vector.Up,1,1,0.26,(m_MTZS_RouteAge - 0.06) / 0.25);
                if (m_MTZS_RouteAge >= 0.31) MTZS_StartYokeRoute(MTZS_CaptureRoute.RESEAT);
                break;
            case MTZS_CaptureRoute.RESEAT:
                MTZS_BlendYoke(m_MTZS_YokePark,"0 0 1",vector.Up,1,1,0,m_MTZS_RouteAge / 0.22);
                if (m_MTZS_RouteAge >= 0.22) MTZS_StartYokeRoute(MTZS_CaptureRoute.PARKED);
                break;
            default:
                MTZS_PlaceYoke(m_MTZS_YokePark,"0 0 1",vector.Up,1,1,0);
                break;
        }
        m_MTZS_YokeAttached = m_MTZS_Route == MTZS_CaptureRoute.ON_WAIST;
        // Both cheeks stay seated on their guide surfaces through the entire
        // straight stroke. They spread in free space and close again on the waist.
        float spread = MTZS_RigEase((m_MTZS_TravelPhase - 0.26) / 0.15);
        float closing = MTZS_RigEase((1 - m_MTZS_TravelPhase) / 0.26);
        m_MTZS_CheekPhase = 1 - spread * closing;
    }

    protected void MTZS_FitWaistPart(Object prop, vector mount, vector hinge, float angle, vector basis[4], vector chassis[4])
    {
        if (!prop) return;
        // Rotate both cheeks in model coordinates, then fit the entire loop to
        // the wearer. Both hinge axes and clasp tips share the band's scaling.
        vector xAxis = basis[0] * m_MTZS_FitX;
        vector zAxis = basis[2] * m_MTZS_FitZ;
        float sine = Math.Sin(angle);
        float cosine = Math.Cos(angle);
        vector worldMatrix[4];
        worldMatrix[0] = xAxis * cosine - zAxis * sine;
        worldMatrix[1] = basis[1];
        worldMatrix[2] = xAxis * sine + zAxis * cosine;
        vector socket = basis[3] + xAxis * hinge[0] + basis[1] * hinge[1] + zAxis * hinge[2];
        worldMatrix[3] = socket - worldMatrix[0] * mount[0] - worldMatrix[1] * mount[1] - worldMatrix[2] * mount[2];
        vector childPose[4];
        Math3D.MatrixInvMultiply4(chassis,worldMatrix,childPose);
        if (prop.GetParent() == this)
        {
            vector previous[4];
            prop.GetLocalTransform(previous);
            if (vector.DistanceSq(previous[3],childPose[3]) < 0.00000001 && vector.DistanceSq(previous[2],childPose[2]) < 0.00000001 && vector.DistanceSq(previous[1],childPose[1]) < 0.00000001 && vector.DistanceSq(previous[0],childPose[0]) < 0.00000001) return;
            RemoveChild(prop,false);
        }
        prop.SetTransform(childPose);
        if (!AddChild(prop,-1)) prop.SetTransform(worldMatrix);
        m_MTZS_ChildPoseChanged = true;
    }

    protected vector MTZS_DrawWaistEye(vector pose[4], vector chassis[4])
    {
        // The sled-facing traveler slides around the exterior while the
        // closely fitted jaws and padding stay with the animated hips.
        vector toGuide = m_MTZS_LineGuide.Multiply4(chassis) - pose[3];
        vector radial = Vector(vector.Dot(toGuide,pose[0]),0,vector.Dot(toGuide,pose[2]));
        if (radial.LengthSq() < 0.0001) radial = "0 0 -1";
        radial = radial.Normalized();
        float x = Math.AbsFloat(radial[0]) / (m_MTZS_WaistRailX * m_MTZS_FitX);
        float z = Math.AbsFloat(radial[2]) / (m_MTZS_WaistRailZ * m_MTZS_FitZ);
        float reach = 1.0 / Math.Pow(Math.Pow(x,2.5) + Math.Pow(z,2.5),0.4);
        vector outward = pose[0] * radial[0] + pose[2] * radial[2];
        vector traveler[4];
        Math3D.DirectionAndUpMatrix(outward * -1,pose[1],traveler);
        traveler[3] = pose[3] + outward * reach;
        if (m_MTZS_WaistEye) MTZS_AlignVisual(m_MTZS_WaistEye,m_MTZS_WaistEyeMount,traveler[3],traveler[2],traveler[1],chassis,1);
        return m_MTZS_EyeOffset.Multiply4(traveler);
    }

    protected vector MTZS_SwingDirection(vector fromDir, vector toDir, float t)
    {
        fromDir = fromDir.Normalized();
        toDir = toDir.Normalized();
        float angle = Math.Acos(Math.Clamp(vector.Dot(fromDir,toDir),-1,1));
        if (angle < 0.01) return vector.Lerp(fromDir,toDir,t).Normalized();
        float spanSine = Math.Sin(angle);
        return fromDir * (Math.Sin((1-t)*angle)/spanSine) + toDir * (Math.Sin(t*angle)/spanSine);
    }

    protected void MTZS_DrawTowArm(vector eye, float dt, vector chassis[4])
    {
        bool engage = MTZS_IsSpringLatchClosed() && m_MTZS_YokeAttached && m_MTZS_TravelPhase >= 0.99;
        if (engage) m_MTZS_ArmPhase = Math.Min(1,m_MTZS_ArmPhase + dt / 0.54);
        else m_MTZS_ArmPhase = Math.Max(0,m_MTZS_ArmPhase - dt / 0.38);
        float p = m_MTZS_ArmPhase;
        vector span = eye.InvMultiply4(chassis) - m_MTZS_ArmPivot;
        vector folded = (m_MTZS_ArmParkTip - m_MTZS_ArmPivot).Normalized();
        // Swing outboard of the chair and its light strand with the extension
        // fully nested. Extend only once the tip faces beyond the front brace.
        vector outLow = "-0.42 0.35 -0.84";
        vector outHigh = "-0.50 0.86 -0.06";
        vector forwardHigh = "-0.25 0.91 0.36";
        vector direction;
        if (p < 0.25) direction = MTZS_SwingDirection(folded,outLow,p / 0.25);
        else if (p < 0.50) direction = MTZS_SwingDirection(outLow,outHigh,(p - 0.25) / 0.25);
        else if (p < 0.68) direction = MTZS_SwingDirection(outHigh,forwardHigh,(p - 0.50) / 0.18);
        else direction = MTZS_SwingDirection(forwardHigh,span.Normalized(),(p - 0.68) / 0.32);
        direction = direction.Normalized().Multiply3(chassis);
        vector armBase = m_MTZS_ArmPivot.Multiply4(chassis);
        float extend = MTZS_RigEase((p - 0.68) / 0.32);
        float innerStart = Math.Lerp(0.05,0.48,extend);
        float reach = Math.Lerp(0.74,span.Length(),extend);
        if (m_MTZS_TowArm) MTZS_AlignVisual(m_MTZS_TowArm,m_MTZS_TowArmMount,armBase,direction,chassis[1],chassis,1);
        if (m_MTZS_TowArmEnd)
            MTZS_AlignVisual(m_MTZS_TowArmEnd,m_MTZS_TowArmEndMount,armBase + direction * innerStart,direction,chassis[1],chassis,1,(reach - innerStart) / 0.69);
    }

    override protected void MTZS_UpdateTetherArt(float dt, ZombieBase infected, vector chassis[4], vector target[4])
    {
        bool captured = MTZS_HasCaptureLine() || MTZS_IsSpringLatchClosed();
        // A contact hitch has its own ordinary tow rope and leaves the capture
        // head in its cradle. The capture cable never changes models on handoff.
        ZombieBase ordinary;
        if (m_MTZS_Hitched && !captured) ordinary = infected;
        super.MTZS_UpdateTetherArt(dt,ordinary,chassis,target);
        if (MTZS_GetBuildStage() < 4) return;
        if (!m_MTZS_ArtSyncSeen)
        {
            MTZS_PrimeCaptureArt();
            if (!m_MTZS_ArtSyncSeen) return;
        }
        // A streamed lease may precede the actual actor. A first-time viewer
        // sees the correct settled state when the actor resolves.
        if (captured && m_MTZS_AdoptStreamedCapture && !infected && !m_MTZS_HaveWaist) return;
        if (!captured && m_MTZS_RigPresented && m_MTZS_Route == MTZS_CaptureRoute.PARKED && m_MTZS_PendingShots == 0 && m_MTZS_ArmPhase == 0 && MTZS_RigComplete()) return;
        MTZS_PrepareCaptureRig();
        if (captured)
        {
            if (infected && (infected == m_MTZS_YokeActor || infected == MTZS_GetTetherVisualTarget()))
            {
                MTZS_SampleYokeWaist(infected,target,chassis);
            }
            // When the replicated actor is temporarily absent, retain the last
            // local waist frame until its object or explicit release arrives.
        }
        else
        {
            m_MTZS_YokeActor = null;
            m_MTZS_HaveWaist = false;
        }
        dt = Math.Clamp(dt,0,0.10);
        MTZS_UpdateYokePose(captured,dt);
        vector pose[4];
        Math3D.DirectionAndUpMatrix(m_MTZS_YokeForward.Multiply3(chassis),m_MTZS_YokeUp.Multiply3(chassis),pose);
        pose[3] = m_MTZS_YokeCenter.Multiply4(chassis);
        MTZS_FitWaistPart(m_MTZS_Yoke,m_MTZS_YokeMount,vector.Zero,0,pose,chassis);
        float angle = (1-m_MTZS_CheekPhase)*28*Math.DEG2RAD;
        MTZS_FitWaistPart(m_MTZS_CheekLeft,m_MTZS_CheekLeftMount,m_MTZS_CheekLeftPivot,-angle,pose,chassis);
        MTZS_FitWaistPart(m_MTZS_CheekRight,m_MTZS_CheekRightMount,m_MTZS_CheekRightPivot,angle,pose,chassis);
        vector eye = MTZS_DrawWaistEye(pose,chassis);
        if (m_MTZS_CaptureLead) MTZS_FitVisual(m_MTZS_CaptureLead,m_MTZS_LeadMount,m_MTZS_LeadTip,m_MTZS_LineGuide.Multiply4(chassis),eye,chassis,true);
        MTZS_DrawTowArm(eye,dt,chassis);
        if (m_MTZS_Yoke) m_MTZS_RigPresented = true;
    }

    override protected bool MTZS_WinchAudible(float now)
    {
        // The first 0.30 s of reeling is the operator reaching for the crank.
        return MTZS_IsCaptureReeling() && m_MTZS_DrumSpinAt >= 0 && now >= m_MTZS_DrumSpinAt;
    }

    override protected void MTZS_UpdateMountedArt(float dt, vector chassis[4])
    {
        int buildStage = MTZS_GetBuildStage();
        if (buildStage < 3) return;
        if (buildStage != m_MTZS_MountedArtStage)
        {
            m_MTZS_MountedArtStage = buildStage;
            m_MTZS_ArtInitialized = false;
        }
        float now = GetGame().GetTickTime();
        if (m_MTZS_PendingMuzzlePuffs > 0)
        {
            m_MTZS_PendingMuzzlePuffs--;
            MTZS_PlayMuzzlePuff();
        }
        MTZS_AdvanceLatch(now);
        if (m_MTZS_LeverStarted >= 0)
        {
            float elapsed = now - m_MTZS_LeverStarted;
            // Shared with the frame-15 parked action and phase-sampled grip
            // clip: reach 0–9, pull 9–15, hold 15–18, return 18–24.
            m_MTZS_LeverPhase = MTZS_RigEase(Math.Min((elapsed - 0.30) / 0.20,(0.80 - elapsed) / 0.20));
            if (elapsed >= 1) m_MTZS_LeverStarted = -1;
        }

        if (MTZS_IsCaptureReeling())
        {
            if (m_MTZS_DrumSpinAt < 0)
                m_MTZS_DrumSpinAt = now + MTZS_WINCH_REACH_SECONDS;
            float advance = Math.Max(0,now - Math.Max(m_MTZS_DrumSpinAt,m_MTZS_DrumTick));
            m_MTZS_DrumPhase += advance;
            m_MTZS_DrumPhase -= Math.Floor(m_MTZS_DrumPhase);
            m_MTZS_DrumTick = now;
        }
        else
        {
            // The pawl holds the drum at its current angle on pause or release.
            m_MTZS_DrumSpinAt = -1;
        }
        if (!m_MTZS_ArtInitialized || now >= m_MTZS_RetryArtAt)
        {
            m_MTZS_ArtInitialized = true;
            m_MTZS_RetryArtAt = now + 1;
            if (buildStage >= 4 && !m_MTZS_LeverVisual)
            {
                if (MemoryPointExists("capture_lever_pivot"))
                    m_MTZS_LeverPivot = GetMemoryPointPos("capture_lever_pivot");
                m_MTZS_LeverVisual = MTZS_NewCapturePart("MT_ZedSledCaptureLeverVisual",m_MTZS_LeverModelMount);
            }
            if (!m_MTZS_DrumVisual) m_MTZS_DrumVisual = MTZS_NewCapturePart("MT_ZedSledCaptureDrumVisual",m_MTZS_DrumModelMount);
            if (buildStage >= 4 && !m_MTZS_LatchVisual) m_MTZS_LatchVisual = MTZS_NewCapturePart("MT_ZedSledCaptureLatchVisual",m_MTZS_LatchModelMount);
        }
        bool updated;
        if (m_MTZS_LeverVisual && (m_MTZS_LeverVisual.GetParent() != this || m_MTZS_AppliedLever != m_MTZS_LeverPhase))
        {
            MTZS_RotateCaptureProp(m_MTZS_LeverVisual,m_MTZS_LeverModelMount,m_MTZS_LeverPivot,m_MTZS_LeverPhase * -35 * Math.DEG2RAD,chassis);
            m_MTZS_AppliedLever = m_MTZS_LeverPhase;
            updated = true;
        }
        if (m_MTZS_DrumVisual && (m_MTZS_DrumVisual.GetParent() != this || m_MTZS_AppliedDrum != m_MTZS_DrumPhase))
        {
            MTZS_RotateCaptureProp(m_MTZS_DrumVisual,m_MTZS_DrumModelMount,"0.24 0.74 -0.68",m_MTZS_DrumPhase * Math.PI2,chassis);
            m_MTZS_AppliedDrum = m_MTZS_DrumPhase;
            updated = true;
        }
        if (m_MTZS_LatchVisual && (m_MTZS_LatchVisual.GetParent() != this || m_MTZS_AppliedLatch != m_MTZS_LatchPhase))
        {
            float angle = (m_MTZS_LatchPhase - 1) * 100 * Math.DEG2RAD;
            MTZS_RotateCaptureProp(m_MTZS_LatchVisual,m_MTZS_LatchModelMount,"0 0.173 0.682",angle,chassis);
            m_MTZS_AppliedLatch = m_MTZS_LatchPhase;
            updated = true;
        }
        if (updated) m_MTZS_ChildPoseChanged = true;
    }

    protected Object MTZS_NewCapturePart(string type, out vector mount)
    {
        Object part = GetGame().CreateObjectEx(type,GetPosition(),ECE_LOCAL | ECE_NOSURFACEALIGN | ECE_NOLIFETIME);
        if (part) mount = MTZS_GetVisualMount(part);
        return part;
    }

    protected void MTZS_RotateCaptureProp(Object prop, vector mount, vector pivot, float angle, vector chassis[4])
    {
        // As in stock ScriptedLightBase, change the local pose before attaching.
        // At rest the engine moves the rigid child with its parent every frame.
        if (prop.GetParent() == this) RemoveChild(prop,false);
        float sine = Math.Sin(angle);
        float cosine = Math.Cos(angle);
        vector transform[4];
        transform[0] = "1 0 0";
        transform[1] = Vector(0,cosine,sine);
        transform[2] = Vector(0,-sine,cosine);
        transform[3] = pivot - transform[0] * mount[0] - transform[1] * mount[1] - transform[2] * mount[2];
        prop.SetTransform(transform);
        if (!AddChild(prop,-1))
        {
            vector worldPose[4];
            Math3D.MatrixMultiply4(chassis,transform,worldPose);
            prop.SetTransform(worldPose);
        }
    }

    protected void MTZS_RemoveCapturePart(Object part)
    {
        if (!part) return;
        if (part.GetParent() == this) RemoveChild(part,false);
        GetGame().ObjectDelete(part);
    }

    override void EEDelete(EntityAI parent)
    {
        if (GetGame())
        {
            MTZS_RemoveCapturePart(m_MTZS_LeverVisual);
            MTZS_RemoveCapturePart(m_MTZS_DrumVisual);
            MTZS_RemoveCapturePart(m_MTZS_LatchVisual);
            MTZS_RemoveCapturePart(m_MTZS_Yoke);
            MTZS_RemoveCapturePart(m_MTZS_WaistEye);
            MTZS_RemoveCapturePart(m_MTZS_CheekLeft);
            MTZS_RemoveCapturePart(m_MTZS_CheekRight);
            MTZS_RemoveCapturePart(m_MTZS_TowArm);
            MTZS_RemoveCapturePart(m_MTZS_TowArmEnd);
            MTZS_RemoveCapturePart(m_MTZS_CaptureLead);
        }
        super.EEDelete(parent);
    }
};
