class MT_ZedSled : Container_Base
{
    static const float STEP_SECONDS = 0.075;
    static const float TOW_DISTANCE = 2.0;
    static const vector SEAT_ROOT = "0 0 -0.08";
    static const float POLE_SHAFT_LENGTH = 2.60;
    static const float POLE_EXTENSION_LENGTH = 2.52;
    static const float POLE_MIN_OVERLAP = 0.20;
    static const float POLE_GRIP_OFFSET = 0.105;
    static const vector POLE_ORIGIN = "0.291 0.708 -0.20";
    static const vector TOW_ORIGIN = "0 0.13 0.66";
    static const vector PUSH_ROOT = "0 0 -1.015";
    static const float HOP_SECONDS = 0.60;

    protected ZombieBase m_MTZS_Infected;
    protected PlayerBase m_MTZS_Rider;
    protected bool m_MTZS_Hitched;
    protected bool m_MTZS_Occupied;
    protected int m_MTZS_Steering;
    protected bool m_MTZS_Brake;
    protected float m_MTZS_LastInput;
    protected float m_MTZS_HitchTime;
    protected PlayerBase m_MTZS_VisibleRider;
    protected PlayerBase m_MTZS_Pusher;
    protected PlayerBase m_MTZS_VisiblePusher;
    protected bool m_MTZS_Pushing, m_MTZS_Sprint, m_MTZS_PlatformHeld;
    protected bool m_MTZS_RearTow, m_MTZS_RearBoost;
    protected float m_MTZS_LastTowTick;
    protected bool m_MTZS_SeatBoost, m_MTZS_TowObstructed;
    protected float m_MTZS_Course, m_MTZS_RetryTow;
    protected float m_MTZS_FoulSince;
#ifdef DIAG_DEVELOPER
    protected string m_MTZS_FoulObject;
#endif
    protected int m_MTZS_Drive;
    protected float m_MTZS_Speed, m_MTZS_Platform, m_MTZS_PreviousTick, m_MTZS_NextSnag;
    protected int m_MTZS_HopDirection, m_MTZS_ViewDirection;
    protected float m_MTZS_ViewPhase, m_MTZS_ViewTime;
    protected float m_MTZS_SurfaceTime, m_MTZS_Drag;
    protected ref array<Object> m_MTZS_CaptureIgnore = new array<Object>;
    protected ref array<ref RaycastRVResult> m_MTZS_CaptureHits = new array<ref RaycastRVResult>;
    protected ref RaycastRVParams m_MTZS_CaptureRay;

    protected bool m_MTZS_ParkingBrake, m_MTZS_ExitBraking;
    protected ref RaycastRVParams m_MTZS_GroundRay;
    protected ref array<ref RaycastRVResult> m_MTZS_FloorHits = new array<ref RaycastRVResult>;
    protected ref array<Object> m_MTZS_BoxHits = new array<Object>;
    protected ref array<Object> m_MTZS_SnagHits = new array<Object>;
    protected bool m_MTZS_VisualFrames;
    static const int MTZS_RPC_FIT_CLICK = 7804296;
    protected EffectSound m_MTZS_RunnerSound, m_MTZS_WinchSound;
    protected bool m_MTZS_RunnerSoft;
    protected float m_MTZS_AudioSampleAt, m_MTZS_AudioSurfaceAt, m_MTZS_RunnerGain;
    protected bool m_MTZS_ChildPoseChanged;
    protected ref RaycastRVParams m_MTZS_HitchRay;
    protected ref array<ref RaycastRVResult> m_MTZS_LineHits = new array<ref RaycastRVResult>;
    protected ref array<Object> m_MTZS_LineIgnore = new array<Object>;
    protected vector m_MTZS_PoleMount, m_MTZS_ExtensionMount, m_MTZS_BaitMount;
    protected vector m_MTZS_RopeMount, m_MTZS_RopeTip, m_MTZS_FilteredHead;
    protected Object m_MTZS_Pole, m_MTZS_PoleExtension;
    protected Object m_MTZS_Bait;
    protected Object m_MTZS_Rope;
    protected ZombieBase m_MTZS_LastVisualTarget;
    protected float m_MTZS_VisualTargetGap;
    protected ZombieBase m_MTZS_BaitInfected;
    protected int m_MTZS_BaitHead;
    protected float m_MTZS_BaitSide, m_MTZS_PoleTransfer;
    protected vector m_MTZS_CarriedGrip, m_MTZS_CarriedTip;
    protected vector m_MTZS_ParkedGrip, m_MTZS_ParkedTip;
    protected bool m_MTZS_HasBaitPosition;
    protected ref array<Object> m_MTZS_Exclusions = new array<Object>;

    void MT_ZedSled()
    {
        RegisterNetSyncVariableObject("m_MTZS_Infected");
        RegisterNetSyncVariableObject("m_MTZS_Rider");
        RegisterNetSyncVariableBool("m_MTZS_Hitched");
        RegisterNetSyncVariableBool("m_MTZS_ParkingBrake");
        RegisterNetSyncVariableBool("m_MTZS_Occupied");
        RegisterNetSyncVariableInt("m_MTZS_Steering", -1, 1);
        RegisterNetSyncVariableObject("m_MTZS_Pusher");
        RegisterNetSyncVariableBool("m_MTZS_Pushing");
        RegisterNetSyncVariableBool("m_MTZS_Sprint");
        RegisterNetSyncVariableBool("m_MTZS_RearTow");
        RegisterNetSyncVariableFloat("m_MTZS_Speed",-12,12,2);
        RegisterNetSyncVariableFloat("m_MTZS_Platform",0,1,3);
        RegisterNetSyncVariableInt("m_MTZS_HopDirection",-1,1);
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_Push);
        AddAction(ActionMTZS_Board);
        AddAction(ActionMTZS_ReleaseCapture);
    }

    override bool CanPutIntoHands(EntityAI parent)
    {
        return false;
    }

    override bool CanPutInCargo(EntityAI parent)
    {
        return false;
    }

    int MTZS_GetBuildStage()
    {
        return 4;
    }

    bool MTZS_HasBuiltInPole() { return true; }

    bool MTZS_HasBaitPole()
    {
        if (MTZS_GetBuildStage() < 2) return false;
        if (MTZS_HasBuiltInPole()) return true;
        EntityAI pole = FindAttachmentBySlotName("MT_ZedSledBaitPole");
        return pole && !pole.IsRuined() && !pole.IsSetForDeletion();
    }

    bool MTZS_HasTowBait()
    {
        return MTZS_HasBaitPole() && HumanSteakMeat.Cast(FindAttachmentBySlotName("MT_ZedSledBait")) != null;
    }

    protected PlayerBase MTZS_GetBaitOperator()
    {
        if (m_MTZS_RearTow) return MTZS_GetPusher();
        return MTZS_GetRider();
    }

    bool MTZS_GetBaitSteer(PlayerBase player, out float steer)
    {
        steer = 0;
        ZombieBase infected = MTZS_GetInfected();
        if (!player || player != MTZS_GetBaitOperator() || !infected || !infected.IsAlive() || infected.IsSetForDeletion() || !MTZS_HasTowBait()) return false;
        steer = m_MTZS_Steering;
        return true;
    }

    override void EEInit()
    {
        super.EEInit();
        if (GetGame() && !GetGame().IsDedicatedServer())
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_UpdateVisuals, 1, false);
    }

    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item, slot_name);
        if (slot_name == "MT_ZedSledBait" || slot_name == "MT_ZedSledBaitPole") MTZS_UpdateVisuals();
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item, slot_name);
        if ((slot_name != "MT_ZedSledBait" && slot_name != "MT_ZedSledBaitPole") || !GetGame()) return;
        if (GetGame().IsServer() && m_MTZS_Hitched && m_MTZS_Infected)
            m_MTZS_Infected.MTZS_SetTowTarget(this,m_MTZS_Infected.GetPosition(),0,true);
        MTZS_UpdateVisuals();
    }

    ZombieBase MTZS_GetInfected()
    {
        if (m_MTZS_Hitched)
            return m_MTZS_Infected;
        return null;
    }

    PlayerBase MTZS_GetRider()
    {
        if (m_MTZS_Occupied)
            return m_MTZS_Rider;
        return null;
    }

    PlayerBase MTZS_GetPusher()
    {
        if (m_MTZS_Pushing) return m_MTZS_Pusher;
        return null;
    }

    bool MTZS_IsSprinting() { return m_MTZS_Pushing && m_MTZS_Sprint && m_MTZS_Speed > 0.30 && MTZS_GetPlatformPhase() < 0.20; }
    float MTZS_GetSpeed() { return m_MTZS_Speed; }
    vector MTZS_GetPushOrigin() { return ModelToWorld(PUSH_ROOT); }
    vector MTZS_GetPushRoot() { return PUSH_ROOT; }
    float MTZS_GetPlatformPhase()
    {
        if (GetGame().IsServer()) return m_MTZS_Platform;
        return Math.Clamp(m_MTZS_ViewPhase + m_MTZS_ViewDirection * (GetGame().GetTickTime() - m_MTZS_ViewTime) / HOP_SECONDS,0,1);
    }
    bool MTZS_IsRearTowing() { return m_MTZS_RearTow; }
    bool MTZS_FeetOnGround() { return m_MTZS_Platform <= 0.001 && m_MTZS_HopDirection <= 0; }
    bool MTZS_IsOnPlatform() { return MTZS_GetPlatformPhase() >= 0.999; }

    protected bool MTZS_CanInteract(PlayerBase player)
    {
        if (MTZS_GetBuildStage() < 2 || !player || !player.IsAlive() || player.IsUnconscious() || player.GetParent() || player.GetItemInHands())
            return false;
        return !m_MTZS_Occupied && !m_MTZS_Pushing && !IsRuined() && !IsSetForDeletion() && !GetHierarchyParent();
    }

    bool MTZS_CanPush(PlayerBase player)
    {
        if (!MTZS_CanInteract(player))
            return false;
        if (m_MTZS_ParkingBrake && MTZS_CanReachWinch(player,true)) return false;
        vector pose[4];
        if (!MTZS_FindPose(GetPosition(),GetDirection(),player,pose)) return false;
        vector approach = player.GetPosition().InvMultiply4(pose);
        return approach[2] < -0.65 && approach[2] > -1.95 && Math.AbsFloat(approach[0]) < 0.72 && Math.AbsFloat(approach[1]) < 0.72;
    }

    bool MTZS_CanBoard(PlayerBase player)
    {
        if (!MTZS_CanInteract(player) || vector.DistanceSq(player.GetPosition(),GetPosition()) >= 3.24) return false;
        if (m_MTZS_ParkingBrake && MTZS_CanReachWinch(player,true)) return false;
        vector pose[4];
        if (!MTZS_FindPose(GetPosition(),GetDirection(),player,pose) || !MTZS_SeatHasRoom(pose)) return false;
        vector here = player.GetPosition().InvMultiply4(pose);
        return here[2] >= -0.65 || Math.AbsFloat(here[0]) >= 0.72;
    }

    bool MTZS_StartPush(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanPush(player)) return false;
        vector pose[4];
        if (!MTZS_FindPose(GetPosition(),GetDirection(),player,pose) || !MTZS_PusherHasRoom(pose)) return false;
        SetTransform(pose);
        m_MTZS_Pusher=player;
        m_MTZS_Pushing=true;
        m_MTZS_LastInput=GetGame().GetTickTime();
        m_MTZS_NextSnag=0;
        player.MTZS_AttachPush(this);
        if (player.GetParent()!=this)
        {
            MTZS_StopPush(player);
            return false;
        }
        m_MTZS_ParkingBrake = false;
        MTZS_StartMotion();
        SetSynchDirty();
        MTZS_SendFitClick("0 0.998 -0.646");
        return true;
    }

    void MTZS_StopPush(PlayerBase player)
    {
        if (!GetGame().IsServer() || !m_MTZS_Pushing || (player && player!=m_MTZS_Pusher)) return;
        MTZS_SetRearTow(false);
        PlayerBase old=m_MTZS_Pusher;
        if (m_MTZS_Hitched) m_MTZS_HitchTime = GetGame().GetTickTime();
        m_MTZS_Pusher=null;
        m_MTZS_Pushing=false;
        m_MTZS_Platform=0;
        m_MTZS_HopDirection=0;
        m_MTZS_Drive=0;
        m_MTZS_Steering=0;
        m_MTZS_Speed=0;
        m_MTZS_Sprint=false;
        m_MTZS_RearBoost=false;
        m_MTZS_PlatformHeld=false;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateMotion);
        if (old) old.MTZS_DetachPush(this);
        SetSynchDirty();
    }

    void MTZS_SetPushInput(PlayerBase player,int drive,int steer,bool sprint,bool platform)
    {
        if (!GetGame().IsServer() || !m_MTZS_Pushing || player!=m_MTZS_Pusher || !player) return;
        m_MTZS_LastInput=GetGame().GetTickTime();
        m_MTZS_RearBoost = platform && sprint && drive >= 0;
        sprint = sprint && drive > 0 && player.CanSprint();
        if (m_MTZS_Sprint!=sprint || m_MTZS_Steering!=steer) SetSynchDirty();
        m_MTZS_Drive=Math.Clamp(drive,-1,1);
        m_MTZS_Steering=Math.Clamp(steer,-1,1);
        m_MTZS_Sprint=sprint;
        m_MTZS_PlatformHeld=platform;
        // Stop or brake at the input edge; do not wait for the next tow tick.
        if (m_MTZS_RearTow)
        {
            if (!platform) MTZS_SetRearTow(false);
            else MTZS_CommandRearTow();
        }
    }

    // Retain the short hitch interaction used by existing missions. Normal hand
    // driving also checks the tow loop while actually travelling forward.
    bool MTZS_Push(PlayerBase player)
    {
        if (!GetGame().IsServer() || m_MTZS_Hitched || !MTZS_CanPush(player)) return false;
        if (!MTZS_TravelStep(0.16,2.8125,0,player)) return false;
        return MTZS_CatchAhead(player);
    }

    protected bool MTZS_CatchAhead(PlayerBase player)
    {
        vector next=GetPosition();
        vector forward=GetDirection();
        m_MTZS_SnagHits.Clear();
        GetGame().GetObjectsAtPosition3D(next+forward*1.66,1.26,m_MTZS_SnagHits,null);
        ZombieBase closest;
        float nearest=2.46;
        foreach (Object object:m_MTZS_SnagHits)
        {
            ZombieBase infected=ZombieBase.Cast(object);
            if (!infected || !infected.MTZS_AvailableForTow()) continue;
            vector relative=WorldToModel(infected.GetPosition());
            if (relative[2]<0.83 || relative[2]>=nearest || Math.AbsFloat(relative[0])>0.56 || Math.AbsFloat(relative[1])>0.75) continue;
            vector hit,normal;
            int component;
            if (DayZPhysics.RaycastRV(ModelToWorld("0 0.52 0.74"),infected.GetPosition()+"0 0.52 0",hit,normal,component,null,this,infected,false,false,ObjIntersectGeom)) continue;
            closest=infected;
            nearest=relative[2];
        }
        if (!closest || !closest.MTZS_BeginTow(this)) return false;
        return MTZS_CommitHitch(closest);
    }

    // The caller has already claimed this infected through MTZS_BeginTow.
    protected bool MTZS_CommitHitch(ZombieBase infected)
    {
        if (!GetGame().IsServer() || m_MTZS_Hitched || !infected) return false;
        m_MTZS_Infected=infected;
        m_MTZS_Hitched=true;
        m_MTZS_HitchTime=GetGame().GetTickTime();
        m_MTZS_LastTowTick=m_MTZS_HitchTime;
        m_MTZS_FoulSince=0;
        SetSynchDirty();
        MTZS_UpdateVisuals();
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_UpdateTow,75,true);
        return true;
    }

    bool MTZS_Board(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanBoard(player) || (m_MTZS_Hitched && (!m_MTZS_Infected || !m_MTZS_Infected.IsAlive())))
            return false;

        vector pose[4];
        if (!MTZS_FindPose(GetPosition(),GetDirection(),player,pose) || !MTZS_SeatHasRoom(pose)) return false;
        SetTransform(pose);
        m_MTZS_Rider = player;
        m_MTZS_Occupied = true;
        m_MTZS_Brake = m_MTZS_Hitched;
        m_MTZS_SeatBoost = false;
        MTZS_ResetCourse();
        m_MTZS_LastInput=GetGame().GetTickTime();
        player.MTZS_Attach(this);
        if (player.GetParent()!=this)
        {
            MTZS_Release();
            return false;
        }
        m_MTZS_ParkingBrake = false;
        m_MTZS_ExitBraking = false;
        if (!m_MTZS_Hitched) MTZS_StartMotion();
        SetSynchDirty();
        MTZS_SendFitClick("0 0.47 -0.09");
        if (m_MTZS_Hitched && !MTZS_HasBaitPole()) player.MessageImportant("Fit a bait pole and then a human steak to lead the infected.");
        else if (m_MTZS_Hitched && !MTZS_HasTowBait()) player.MessageImportant("Fit a human steak to the bait slot to lead the infected.");
        else if (m_MTZS_Hitched) player.MessageImportant("A/D steer the infected. Hold Shift to sprint or S to brake.");
        else player.MessageImportant("A/D steer downhill. S brakes. Use Interact to get off.");
        return true;
    }

    void MTZS_Steer(PlayerBase player, int steer, bool brake, bool sprint = false)
    {
        if (!GetGame().IsServer() || !m_MTZS_Occupied || player != m_MTZS_Rider)
            return;

        if (m_MTZS_ExitBraking)
        {
            brake = true;
            steer = 0;
        }
        float now = GetGame().GetTickTime();
        m_MTZS_Brake = brake;
        m_MTZS_SeatBoost = sprint && !brake && m_MTZS_Hitched;
        if (brake && m_MTZS_Infected) m_MTZS_Infected.MTZS_SetTowTarget(this,m_MTZS_Infected.GetPosition(),0,true);
        m_MTZS_LastInput = now;
        steer = Math.Clamp(steer, -1, 1);
        if (m_MTZS_Steering != steer)
        {
            m_MTZS_Steering = steer;
            SetSynchDirty();
        }
    }

    // The right rear corner provides the parked trigger and line release.
    protected bool MTZS_AtWinch(PlayerBase player, bool allowLatchedTow = false)
    {
        if (!MTZS_CanInteract(player) || (m_MTZS_Hitched && !allowLatchedTow) || Math.AbsFloat(m_MTZS_Speed) > 0.06) return false;
        vector here = WorldToModel(player.GetPosition());
        return here[0] > 0.32 && here[0] < 1.70 && here[2] > -1.70 && here[2] < 0.18 && Math.AbsFloat(here[1]) < 0.85 && here.LengthSq() <= 4.41;
    }

    protected bool MTZS_CaptureRayClear(vector start, vector finish, Object ignore)
    {
        if (!m_MTZS_CaptureRay)
        {
            m_MTZS_CaptureRay = new RaycastRVParams(vector.Zero,vector.Zero,this);
            m_MTZS_CaptureRay.type = ObjIntersectGeom;
            m_MTZS_CaptureRay.flags = CollisionFlags.ALLOBJECTS;
        }
        m_MTZS_CaptureRay.begPos = start;
        m_MTZS_CaptureRay.endPos = finish;
        m_MTZS_CaptureIgnore.Clear();
        m_MTZS_CaptureIgnore.Insert(this);
        if (ignore) m_MTZS_CaptureIgnore.Insert(ignore);
        m_MTZS_CaptureHits.Clear();
        if (!DayZPhysics.RaycastRVProxy(m_MTZS_CaptureRay,m_MTZS_CaptureHits,m_MTZS_CaptureIgnore)) return true;
        foreach (RaycastRVResult hit : m_MTZS_CaptureHits)
        {
            if (hit.obj || hit.parent) return false;
        }
        // The engine also reports anonymous hits above flat roads. Distinguish
        // those from a terrain ridge crossing this particular strand.
        vector span = finish - start;
        int samples = Math.Ceil(span.Length() / 0.4);
        for (int i = 1; i < samples; i++)
        {
            float fraction = i;
            vector sample = start + span * (fraction / samples);
            if (GetGame().SurfaceY(sample[0],sample[2]) > sample[1] + 0.04) return false;
        }
        return true;
    }

    protected bool MTZS_CanReachWinch(PlayerBase player, bool allowLatchedTow = false)
    {
        if (!MTZS_AtWinch(player,allowLatchedTow)) return false;
        vector crank = "0.43 0.74 -0.68";
        if (MemoryPointExists("capture_crank")) crank = GetMemoryPointPos("capture_crank");
        return MTZS_CaptureRayClear(player.GetPosition() + "0 1.05 0",ModelToWorld(crank),player);
    }

    bool MTZS_IsParkingBrakeSet() { return m_MTZS_ParkingBrake; }
    bool MTZS_IsSpringLatchClosed() { return false; }

    bool MTZS_CanReleaseCapture(PlayerBase player)
    {
        return m_MTZS_ParkingBrake && MTZS_GetInfected() && MTZS_CanReachWinch(player,true);
    }

    bool MTZS_ReleaseCapture(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanReleaseCapture(player)) return false;
        MTZS_Release();
        return true;
    }

    // Interact requests a safe seat exit. Death, disconnect and forced action
    // interruption use MTZS_Dismount directly and must release the AI lease.
    bool MTZS_RequestSeatExit(PlayerBase player)
    {
        if (!GetGame().IsServer() || !player || player != MTZS_GetRider() || player.GetParent() != this || !player.IsAlive() || player.IsUnconscious()) return false;
        ZombieBase infected = MTZS_GetInfected();
        if (infected && infected.IsAlive() && !infected.IsCrawling() && !infected.IsBeingBackstabbed())
        {
            if (Math.AbsFloat(m_MTZS_Speed) <= 0.06) return MTZS_ParkAndDismount(player);
            m_MTZS_ExitBraking = true;
            MTZS_Steer(player,0,true,false);
            return true;
        }
        vector exitPosition;
        if (!MTZS_FindExit(player,exitPosition))
        {
            player.MessageImportant("There is no room to step off the sled.");
            return false;
        }
        MTZS_Dismount(player);
        if (player.GetActionManager() && ActionMTZS_Board.Cast(player.GetActionManager().GetRunningAction()))
            player.GetActionManager().Interrupt();
        return true;
    }

    bool MTZS_CanParkAndDismount(PlayerBase player)
    {
        if (!player || player != MTZS_GetRider() || player.GetParent() != this) return false;
        if (!player.IsAlive() || player.IsUnconscious() || IsRuined() || IsSetForDeletion() || GetHierarchyParent()) return false;
        ZombieBase infected = MTZS_GetInfected();
        return infected && infected.IsAlive() && !infected.IsCrawling() && !infected.IsBeingBackstabbed() && Math.AbsFloat(MTZS_GetSpeed()) <= 0.06;
    }

    bool MTZS_ParkAndDismount(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanParkAndDismount(player)) return false;
        vector exitPosition;
        if (!MTZS_FindExit(player,exitPosition))
        {
            player.MessageImportant("There is no room to step off the sled.");
            return false;
        }
        ZombieBase infected = MTZS_GetInfected();
        if (!infected.MTZS_SetTowTarget(this,infected.GetPosition(),0,true)) return false;

        m_MTZS_ExitBraking = false;
        // Keep the current tow and its update timer. Ending only the chair claim
        // also tells every renderer to return the bait pole to its rest.
        m_MTZS_ParkingBrake = true;
        m_MTZS_Brake = true;
        m_MTZS_SeatBoost = false;
        m_MTZS_Speed = 0;
        m_MTZS_Steering = 0;
        m_MTZS_Occupied = false;
        m_MTZS_Rider = null;
        player.MTZS_Detach(this);
        SetSynchDirty();
        MTZS_UpdateVisuals();
        if (player.GetActionManager() && ActionMTZS_Board.Cast(player.GetActionManager().GetRunningAction()))
            player.GetActionManager().Interrupt();
        return true;
    }

    void MTZS_Dismount(PlayerBase player)
    {
        if (GetGame().IsServer() && m_MTZS_Occupied && player == m_MTZS_Rider)
            MTZS_Release();
    }

    protected void MTZS_Release()
    {
        m_MTZS_ExitBraking = false;
        m_MTZS_ParkingBrake = false;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateTow);
        if (!m_MTZS_Pushing)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateMotion);
            m_MTZS_Speed=0;
            m_MTZS_Steering=0;
        }
        m_MTZS_NextSnag = GetGame().GetTickTime() + 1.0;
        ZombieBase infected = m_MTZS_Infected;
        PlayerBase rider = m_MTZS_Rider;
        m_MTZS_RearTow = false;
        m_MTZS_SeatBoost = false;
        m_MTZS_TowObstructed = false;
        m_MTZS_Hitched = false;
        m_MTZS_Occupied = false;
        m_MTZS_Infected = null;
        m_MTZS_Rider = null;
        if (infected)
            infected.MTZS_EndTow(this);
        if (rider)
            rider.MTZS_Detach(this);
        SetSynchDirty();
        MTZS_UpdateVisuals();
    }

    protected bool MTZS_CanRearTow(float now)
    {
        return m_MTZS_Hitched && m_MTZS_Pushing && !m_MTZS_Occupied && m_MTZS_PlatformHeld && m_MTZS_Platform >= 1.0 && m_MTZS_HopDirection == 0 && now - m_MTZS_LastInput < 1.10 && m_MTZS_Pusher && m_MTZS_Pusher.IsAlive() && !m_MTZS_Pusher.IsUnconscious() && m_MTZS_Pusher.GetParent() == this;
    }

    protected void MTZS_SetRearTow(bool active)
    {
        if (m_MTZS_RearTow == active) return;
        m_MTZS_RearTow = active;
        if (active)
        {
            MTZS_ResetCourse();
            m_MTZS_Speed = 0;
            MTZS_CommandRearTow();
        }
        else if (m_MTZS_Infected)
            m_MTZS_Infected.MTZS_SetTowTarget(this,m_MTZS_Infected.GetPosition(),0,true);
        SetSynchDirty();
    }

    protected void MTZS_ResetCourse()
    {
        vector ahead = GetDirection();
        m_MTZS_Course = Math.Atan2(ahead[0],ahead[2]);
        m_MTZS_TowObstructed = false;
        m_MTZS_RetryTow = 0;
    }

    protected vector MTZS_CourseDirection()
    {
        return Vector(Math.Sin(m_MTZS_Course),0,Math.Cos(m_MTZS_Course));
    }

    protected bool MTZS_CommandRearTow()
    {
        if (!m_MTZS_Infected) return false;
        if (m_MTZS_Drive < 0 || m_MTZS_TowObstructed || !MTZS_HasTowBait())
            return m_MTZS_Infected.MTZS_SetTowTarget(this,m_MTZS_Infected.GetPosition(),0,true);
        float pace = DayZInfectedConstantsMovement.MOVEMENTSTATE_WALK;
        if (m_MTZS_RearBoost) pace = DayZInfectedConstantsMovement.MOVEMENTSTATE_SPRINT;
        return m_MTZS_Infected.MTZS_SetTowTarget(this,m_MTZS_Infected.GetPosition() + MTZS_CourseDirection() * 4.0,pace);
    }

    protected void MTZS_HoldTow(ZombieBase infected, float now)
    {
        if (!m_MTZS_TowObstructed)
        {
            m_MTZS_TowObstructed = true;
            m_MTZS_RetryTow = now + 0.35;
        }
        infected.MTZS_SetTowTarget(this,infected.GetPosition(),0,true);
        if (m_MTZS_Speed != 0)
        {
            m_MTZS_Speed = 0;
            SetSynchDirty();
        }
    }

    protected void MTZS_DropTow(string reason)
    {
#ifdef DIAG_DEVELOPER
        ZombieBase infected = m_MTZS_Infected;
        if (infected)
        {
            vector rel = WorldToModel(infected.GetPosition());
            Print("[SledHitch] release=" + reason + " rel=" + rel + " hit=" + m_MTZS_FoulObject + " rearTow=" + m_MTZS_RearTow + " pushing=" + m_MTZS_Pushing + " seated=" + m_MTZS_Occupied);
            infected.MTZS_LogTowState(this);
        }
        else Print("[SledHitch] release=" + reason + " infected missing");
#endif
        MTZS_Release();
    }

    protected bool MTZS_ShouldExpireParkedTow(float now)
    {
        return !m_MTZS_ParkingBrake && now - m_MTZS_HitchTime > 30;
    }

    protected void MTZS_UpdateTow()
    {
        float now = GetGame().GetTickTime();
        float elapsed = Math.Clamp(now - m_MTZS_LastTowTick,0.015,0.14);
        m_MTZS_LastTowTick = now;
        ZombieBase infected = MTZS_GetInfected();
        PlayerBase rider = MTZS_GetRider();
        if (!infected || !infected.IsAlive() || IsRuined() || IsSetForDeletion() || (m_MTZS_Occupied && (!rider || !rider.IsAlive() || rider.IsUnconscious() || rider.GetParent() != this)))
        {
            MTZS_DropTow("actor invalid");
            return;
        }
        if (m_MTZS_ExitBraking && rider && Math.AbsFloat(m_MTZS_Speed) <= 0.06)
        {
            m_MTZS_ExitBraking = false;
            if (MTZS_ParkAndDismount(rider)) return;
        }
        if (!rider && !m_MTZS_Pushing && MTZS_ShouldExpireParkedTow(now))
        {
            MTZS_DropTow("park expired");
            return;
        }
        if (m_MTZS_RearTow && !MTZS_CanRearTow(now)) MTZS_SetRearTow(false);
        PlayerBase navigator = rider;
        if (m_MTZS_RearTow) navigator = m_MTZS_Pusher;
        vector offset = infected.GetPosition() - GetPosition();
        vector relative = WorldToModel(infected.GetPosition());
        if (!navigator)
        {
            // A real snag outlasts a single streamed collision proxy. Keep the
            // infected parked while confirming it, and leave the rear F latch alone.
            if (Math.AbsFloat(relative[1]) > 1.18 || offset.LengthSq() > 16 || (m_MTZS_Pushing && (relative[2] < 0.90 || offset.LengthSq() > 11.56)))
                MTZS_DropTow("manual reach");
            else if (m_MTZS_Pushing && !MTZS_RopeIsClear(infected))
            {
                if (m_MTZS_FoulSince == 0) m_MTZS_FoulSince = now;
                if (now - m_MTZS_FoulSince >= 0.4) MTZS_DropTow("manual rope obstruction");
                else if (!infected.MTZS_SetTowTarget(this,infected.GetPosition(),0,true)) MTZS_DropTow("manual foul lease");
            }
            else
            {
                m_MTZS_FoulSince = 0;
                if (!infected.MTZS_SetTowTarget(this,infected.GetPosition(),0,true)) MTZS_DropTow("manual parked lease");
            }
            return;
        }

        // Actual removal, death or a large external relocation can break a rope.
        // An ordinary corner, a skipped update or a temporarily blocked nose cannot.
        if (offset.LengthSq() > 64 || Math.AbsFloat(relative[1]) > 3.0 || infected.IsCrawling() || infected.IsBeingBackstabbed())
        {
            MTZS_DropTow("injury or separation");
            return;
        }
        if (Math.AbsFloat(relative[1]) > 1.18 || !MTZS_RopeIsClear(infected))
        {
            MTZS_HoldTow(infected,now);
            return;
        }
        if (m_MTZS_TowObstructed && now < m_MTZS_RetryTow)
        {
            MTZS_HoldTow(infected,now);
            return;
        }
        m_MTZS_TowObstructed = false;

        bool moving = m_MTZS_RearTow && m_MTZS_Drive >= 0;
        bool boost = m_MTZS_RearTow && m_MTZS_RearBoost;
        if (rider)
        {
            moving = !m_MTZS_Brake && now - m_MTZS_LastInput < 1.10;
            boost = moving && m_MTZS_SeatBoost;
        }
        if (!MTZS_HasTowBait())
        {
            moving = false;
            boost = false;
        }
        // The driver steers a course in world space. Neither a weaving gait nor
        // an infected overtaking the physical meat should reverse that course.
        if (moving)
        {
            float turn = 48.0;
            if (boost) turn = 38.0;
            m_MTZS_Course += m_MTZS_Steering * turn * Math.DEG2RAD * elapsed;
            m_MTZS_Course = Math.Atan2(Math.Sin(m_MTZS_Course),Math.Cos(m_MTZS_Course));
        }
        bool slackNeeded = offset.LengthSq() > 11.56;
        float pace = DayZInfectedConstantsMovement.MOVEMENTSTATE_IDLE;
        if (moving && !slackNeeded)
        {
            pace = DayZInfectedConstantsMovement.MOVEMENTSTATE_WALK;
            if (boost) pace = DayZInfectedConstantsMovement.MOVEMENTSTATE_SPRINT;
        }
        vector course = MTZS_CourseDirection();
        if (!infected.MTZS_SetTowTarget(this,infected.GetPosition() + course * 4.0,pace,pace == 0))
        {
            MTZS_DropTow("navigator lease");
            return;
        }
        float distance = offset.Length();
        offset[1] = 0;
        float towSpeed = 0;
        // Take up real displacement only. The skis must never spin backwards to
        // follow a transient step beside the frame during a turn.
        if (distance > TOW_DISTANCE + 0.03 && relative[2] > 0.50 && offset.LengthSq() > 0.04)
        {
            float maximum = 3.2;
            if (boost || !moving || slackNeeded) maximum = 8.0;
            towSpeed = Math.Min((distance - TOW_DISTANCE) / elapsed,maximum);
            if (!MTZS_TravelStep(elapsed,towSpeed,0,navigator,offset))
            {
                MTZS_HoldTow(infected,now);
                return;
            }
        }
        if (Math.AbsFloat(m_MTZS_Speed - towSpeed) > 0.02)
        {
            m_MTZS_Speed = towSpeed;
            SetSynchDirty();
        }
    }

    protected vector MTZS_TowAnchor()
    {
        if (MemoryPointExists("tow_point")) return ModelToWorld(GetMemoryPointPos("tow_point"));
        return ModelToWorld(TOW_ORIGIN);
    }

    protected bool MTZS_RopeIsClear(ZombieBase infected)
    {
        if (!m_MTZS_HitchRay)
        {
            m_MTZS_HitchRay = new RaycastRVParams(vector.Zero,vector.Zero,this);
            m_MTZS_HitchRay.type = ObjIntersectGeom;
            m_MTZS_HitchRay.flags = CollisionFlags.ALLOBJECTS;
        }
        m_MTZS_HitchRay.begPos = MTZS_TowAnchor();
        m_MTZS_HitchRay.endPos = infected.ModelToWorld("0 0.94 -0.17");
        m_MTZS_LineIgnore.Clear();
        m_MTZS_LineIgnore.Insert(this);
        m_MTZS_LineIgnore.Insert(infected);
        if (m_MTZS_Pusher) m_MTZS_LineIgnore.Insert(m_MTZS_Pusher);
        if (m_MTZS_Rider) m_MTZS_LineIgnore.Insert(m_MTZS_Rider);
        m_MTZS_LineHits.Clear();
        if (!DayZPhysics.RaycastRVProxy(m_MTZS_HitchRay,m_MTZS_LineHits,m_MTZS_LineIgnore)) return true;
        bool terrainHit = false;
        foreach (RaycastRVResult hit : m_MTZS_LineHits)
        {
            if (!hit.obj && !hit.parent)
            {
                terrainHit = true;
                continue;
            }
            if ((!hit.obj || !hit.obj.IsBush()) && (!hit.parent || !hit.parent.IsBush()))
            {
#ifdef DIAG_DEVELOPER
                m_MTZS_FoulObject = "terrain";
                if (hit.obj) m_MTZS_FoulObject = hit.obj.GetType();
                else if (hit.parent) m_MTZS_FoulObject = hit.parent.GetType();
#endif
                return false;
            }
        }
        // DayZ can return an anonymous ray result even over a level road with
        // daylight below the tow line. Check the actual terrain height before
        // calling the rope fouled. Walls, rocks and trees were handled above.
        if (terrainHit)
        {
            vector start = m_MTZS_HitchRay.begPos;
            vector span = m_MTZS_HitchRay.endPos - start;
            for (int i = 1; i <= 4; i++)
            {
                vector sample = start + span * (i * 0.2);
                if (GetGame().SurfaceY(sample[0],sample[2]) > sample[1] + 0.07)
                {
#ifdef DIAG_DEVELOPER
                    m_MTZS_FoulObject = "terrain across rope";
#endif
                    return false;
                }
            }
        }
        return true;
    }

    protected bool MTZS_FindFloor(vector expected, out vector floor, bool requireDeck = false, Object requiredObject = null)
    {
        if (!m_MTZS_GroundRay)
        {
            m_MTZS_GroundRay = new RaycastRVParams(vector.Zero,vector.Zero,this);
            m_MTZS_GroundRay.type = ObjIntersectGeom;
            m_MTZS_GroundRay.flags = CollisionFlags.ALLOBJECTS;
            m_MTZS_GroundRay.sorted = true;
        }
        m_MTZS_GroundRay.begPos = expected + "0 0.49 0";
        m_MTZS_GroundRay.endPos = expected - "0 0.52 0";
        floor = expected;
        floor[1] = GetGame().SurfaceY(expected[0],expected[2]);
        m_MTZS_FloorHits.Clear();
        if (DayZPhysics.RaycastRVProxy(m_MTZS_GroundRay,m_MTZS_FloorHits,m_MTZS_Exclusions))
        {
            foreach (RaycastRVResult hit : m_MTZS_FloorHits)
            {
                if ((hit.obj && hit.obj.IsBush()) || (hit.parent && hit.parent.IsBush())) continue;
                floor = hit.pos;
                if (requiredObject && hit.obj != requiredObject && hit.parent != requiredObject) return false;
                if (requireDeck)
                {
                    Object deck = hit.parent;
                    if (!deck) deck = hit.obj;
                    if (!deck || deck.IsTree() || deck.IsRock() || !(Building.Cast(deck) || deck.IsScenery() || deck.IsPlainObject())) return false;
                    return Math.AbsFloat(floor[1] - expected[1]) <= 0.065;
                }
                return Math.AbsFloat(floor[1] - expected[1]) <= 0.47;
            }
        }
        return !requiredObject && !requireDeck && Math.AbsFloat(floor[1] - expected[1]) <= 0.47;
    }

    protected bool MTZS_DeckBank(vector spot, vector across, out vector floor)
    {
        if (!MTZS_FindFloor(spot,floor,true)) return false;
        // On stock concrete, RaycastRVResult.dir is the ray's penetration vector.
        // Sample a surface patch to distinguish a deck from the edge of a wall.
        vector left, right;
        if (!MTZS_FindFloor(spot - across,left,true) || !MTZS_FindFloor(spot + across,right,true)) return false;
        return Math.AbsFloat(left[1] + across[1] - floor[1]) < 0.025 && Math.AbsFloat(right[1] - across[1] - floor[1]) < 0.025;
    }

    // A runner can straddle a narrow joint if real deck faces support both sides.
    // Search the entire length of one short span, shared between the two banks.
    protected bool MTZS_BridgeDeckJoint(vector deckPoint, vector axis, vector across, float increment, out vector floor)
    {
        vector nearBank, farBank;
        int nearSteps = 1;
        while (nearSteps < 6 && !MTZS_DeckBank(deckPoint - axis * (increment * nearSteps),across,nearBank))
            nearSteps++;
        if (nearSteps >= 6) return false;
        for (int farSteps = 1; farSteps <= 6 - nearSteps; farSteps++)
        {
            if (!MTZS_DeckBank(deckPoint + axis * (increment * farSteps),across,farBank)) continue;
            float riseError = farBank[1] - nearBank[1] - axis[1] * increment * (nearSteps + farSteps);
            if (Math.AbsFloat(riseError) > 0.075) return false;
            float fraction = nearSteps / (nearSteps + farSteps * 1.0);
            floor = deckPoint;
            floor[1] = Math.Lerp(nearBank[1],farBank[1],fraction);
            return true;
        }
        return false;
    }

    protected bool MTZS_SupportedFloor(vector expected, vector deckPoint, vector forward, vector up, out vector floor)
    {
        bool found = MTZS_FindFloor(expected,floor);
        if (up[1] <= 0.65 || (found && floor[1] >= deckPoint[1] - 0.045)) return found;

        forward[1] = 0;
        forward.Normalize();
        vector across = vector.Up.Cross(forward);
        float riseAlong = vector.Dot(up,forward);
        forward[1] = (0.0 - riseAlong) / up[1];
        float riseAcross = vector.Dot(up,across);
        across[1] = (0.0 - riseAcross) / up[1];
        vector supported;
        // Limit the span to 36 cm along the ski and 9 cm across its width.
        vector widthWitness = across * 0.025;
        vector lengthWitness = forward * 0.025;
        if (MTZS_BridgeDeckJoint(deckPoint,forward,widthWitness,0.06,supported) || MTZS_BridgeDeckJoint(deckPoint,across,lengthWitness,0.015,supported))
        {
            floor = supported;
            return true;
        }
        return found;
    }

    protected bool MTZS_RunnerFloor(vector center, vector offset, vector forward, vector up, bool onTerrain, out vector floor)
    {
        vector deckPoint = center + offset;
        deckPoint[1] = deckPoint[1] - 0.015;
        if (up[1] > 0.65)
            deckPoint[1] = deckPoint[1] - vector.Dot(up,offset) / up[1];
        vector expected = deckPoint;
        expected[1] = expected[1] + 0.015;
        if (onTerrain)
            expected[1] = GetGame().SurfaceY(expected[0],expected[2]);
        return MTZS_SupportedFloor(expected,deckPoint,forward,up,floor);
    }

    protected bool MTZS_TerrainAt(vector point, float tolerance)
    {
        return Math.AbsFloat(point[1] - GetGame().SurfaceY(point[0],point[2])) < tolerance;
    }

    protected bool MTZS_BoxClear(vector center,vector orientation,vector size)
    {
        while (true)
        {
            m_MTZS_BoxHits.Clear();
            if (!GetGame().IsBoxCollidingGeometry(center,orientation,size,ObjIntersectGeom,ObjIntersectView,m_MTZS_Exclusions,m_MTZS_BoxHits)) return true;
            bool added = false;
            foreach (Object hit : m_MTZS_BoxHits)
            {
                if (!hit || !hit.IsBush()) return false;
                if (m_MTZS_Exclusions.Find(hit) < 0)
                {
                    m_MTZS_Exclusions.Insert(hit);
                    added = true;
                }
            }
            if (!added) return false;
        }
        return false;
    }

    protected bool MTZS_SeatHasRoom(vector pose[4])
    {
        vector chest = "0 1.26 -0.08";
        return MTZS_BoxClear(chest.Multiply4(pose),Math3D.MatrixToAngles(pose),"0.60 0.65 0.68");
    }

    protected bool MTZS_LevelContact(vector expected, Object support = null)
    {
        vector contact;
        return MTZS_FindFloor(expected,contact,false,support) && Math.AbsFloat(contact[1] - expected[1]) <= 0.035;
    }

    // Find a real shallow riser with a broad top on the blocking object and
    // supported ground on its other side. A vertical face or a void is insufficient.
    protected bool MTZS_HasCurbLanding(vector foot, vector heading, int stations, Object blocker)
    {
        heading[1] = 0;
        heading.Normalize();
        vector width = vector.Up.Cross(heading) * 0.20;
        bool priorSupported;
        vector prior, current;
        for (int i = -stations; i <= stations; i++)
        {
            vector point = foot + heading * (0.16 * i);
            bool supported = MTZS_FindFloor(point,current);
            if (supported && priorSupported)
            {
                float rise = current[1] - prior[1];
                if (Math.AbsFloat(rise) > 0.035 && Math.AbsFloat(rise) <= 0.185)
                {
                    vector inward = heading;
                    vector upper = current;
                    vector lower = prior;
                    if (rise < 0)
                    {
                        inward = heading * -1.0;
                        upper = prior;
                        lower = current;
                    }
                    vector landing = upper + inward * 0.24;
                    if (MTZS_LevelContact(upper,blocker) && MTZS_LevelContact(landing - width,blocker) && MTZS_LevelContact(landing + width,blocker) && MTZS_LevelContact(lower - inward * 0.12))
                        return true;
                }
            }
            prior = current;
            priorSupported = supported;
        }
        return false;
    }

    // Only called after a normal clearance box actually hits. Keep its top
    // envelope and full footprint when ruling out walls. Then lift that entire
    // box just enough to clear the verified curb, including its upper corners.
    protected float MTZS_CurbLift(vector center, vector orientation, vector size, vector up, vector foot, vector heading, int stations)
    {
        Object blocker;
        foreach (Object contact : m_MTZS_BoxHits)
        {
            if (!contact || contact.IsBush()) continue;
            if (contact.IsTree() || contact.IsRock() || !(Building.Cast(contact) || contact.IsScenery() || contact.IsPlainObject())) return 0;
            blocker = contact;
        }
        if (!blocker) return 0;
        vector upperSize = size;
        upperSize[1] = upperSize[1] - 0.20;
        if (!MTZS_BoxClear(center + up * 0.10,orientation,upperSize)) return 0;
        if (!MTZS_HasCurbLanding(foot,heading,stations,blocker)) return 0;

        float low = 0;
        for (int k = 1; k <= 8; k++)
        {
            float high = k * 0.024;
            if (MTZS_BoxClear(center + vector.Up * high,orientation,size))
            {
                for (int refine = 0; refine < 2; refine++)
                {
                    float mid = (low + high) * 0.5;
                    if (MTZS_BoxClear(center + vector.Up * mid,orientation,size)) high = mid;
                    else low = mid;
                }
                return high;
            }
            low = high;
        }
        return 0;
    }

    protected bool MTZS_PusherHasRoom(vector pose[4], bool travelling = false)
    {
        vector stance = PUSH_ROOT.Multiply4(pose);
        vector floor;
        vector deckPoint = stance;
        deckPoint[1] = deckPoint[1] - 0.015;
        if (!MTZS_SupportedFloor(stance,deckPoint,pose[2],pose[1],floor)) return false;
        vector body = floor + "0 1.0 0";
        vector size = "0.48 1.74 0.48";
        if (MTZS_BoxClear(body,vector.Zero,size)) return true;
        return travelling && MTZS_CurbLift(body,vector.Zero,size,vector.Up,floor,pose[2],4) > 0;
    }

    protected bool MTZS_FindPose(vector center, vector forward, PlayerBase actor, out vector pose[4], bool travelling = false)
    {
        m_MTZS_Exclusions.Clear();
        m_MTZS_Exclusions.Insert(this);
        if (actor) m_MTZS_Exclusions.Insert(actor);
        if (m_MTZS_Infected) m_MTZS_Exclusions.Insert(m_MTZS_Infected);
        forward[1] = 0;
        forward.Normalize();
        vector across = vector.Up.Cross(forward) * 0.257;
        vector up = GetTransformAxis(1);
        bool terrain = MTZS_TerrainAt(center,0.15);
        vector fl,fr,rl,rr;
        if (!MTZS_RunnerFloor(center,forward * 0.69 - across,forward,up,terrain,fl) || !MTZS_RunnerFloor(center,forward * 0.69 + across,forward,up,terrain,fr)) return false;
        if (!MTZS_RunnerFloor(center,forward * -0.60 - across,forward,up,terrain,rl) || !MTZS_RunnerFloor(center,forward * -0.60 + across,forward,up,terrain,rr)) return false;
        vector along = (fl + fr - rl - rr).Normalized();
        vector side = (fr + rr - fl - rl).Normalized();
        vector normal = along.Cross(side).Normalized();
        if (normal[1] < 0.69466 || Math.AbsFloat(side[1]) > 0.58779 || Math.AbsFloat(fl[1] + rr[1] - fr[1] - rl[1]) > 0.18) return false;
        if (normal[1] < 0.809 || Math.AbsFloat(side[1]) > 0.47)
        {
            if (!MTZS_TerrainAt(fl,0.045) || !MTZS_TerrainAt(fr,0.045) || !MTZS_TerrainAt(rl,0.045) || !MTZS_TerrainAt(rr,0.045)) return false;
            if (!MTZS_TerrainAt((fl + rl) * 0.5,0.075) || !MTZS_TerrainAt((fr + rr) * 0.5,0.075) || !MTZS_TerrainAt((fl + rr) * 0.5,0.075)) return false;
        }
        // The two ends of the actual contact strip are not equidistant from origin.
        float height = ((fl[1] + fr[1]) * 0.60 + (rl[1] + rr[1]) * 0.69) / 2.58 + 0.015;
        if (Math.AbsFloat(height - center[1]) > 0.24) return false;
        center[1] = height;
        if (GetGame().GetWaterDepth(center) > 0.14) return false;
        Math3D.DirectionAndUpMatrix(along,normal,pose);
        pose[3] = center;
        vector hull = "0 0.54 0.035";
        vector hullCenter = hull.Multiply4(pose);
        vector orientation = Math3D.MatrixToAngles(pose);
        vector hullSize = "0.71 0.93 1.89";
        if (!MTZS_BoxClear(hullCenter,orientation,hullSize))
        {
            if (!travelling) return false;
            float lift = MTZS_CurbLift(hullCenter,orientation,hullSize,pose[1],center,forward,9);
            if (lift <= 0) return false;
            pose[3] = center + vector.Up * lift;
        }
        if (m_MTZS_Occupied && !MTZS_SeatHasRoom(pose)) return false;
        return !m_MTZS_Pushing || MTZS_PusherHasRoom(pose,travelling);
    }

    protected bool MTZS_TravelStep(float dt,float speed,int steer,PlayerBase actor,vector towDirection=vector.Zero)
    {
        float length = dt * speed;
        if (Math.AbsFloat(length) < 0.0001) return true;
        int count = Math.Ceil(Math.AbsFloat(length) / 0.10);
        float slice = dt / count;
        float yaw = GetOrientation()[0];
        if (towDirection != vector.Zero) yaw = Math.Atan2(towDirection[0],towDirection[2]) * Math.RAD2DEG;
        float turn = steer * 62.0 * slice;
        if (speed < 0) turn = -turn;
        vector center = GetPosition();
        vector track = GetDirection();
        vector pose[4];
        vector last[4];
        for (int i=0;i<count;i++)
        {
            yaw += turn;
            float radians = yaw * Math.DEG2RAD;
            vector heading = Vector(Math.Sin(radians),0,Math.Cos(radians));
            float planar = Math.Sqrt(Math.Max(0.0,1.0 - track[1] * track[1]));
            vector next = center + heading * (speed * slice * planar);
            if (!MTZS_FindPose(next,heading,actor,pose,true))
            {
                if (i > 0) MoveInTime(last,dt);
                return false;
            }
            for (int axis=0;axis<4;axis++) last[axis] = pose[axis];
            center = pose[3];
            track = pose[2];
        }
        MoveInTime(last,dt);
        return true;
    }

    protected void MTZS_StartMotion()
    {
        m_MTZS_PreviousTick = GetGame().GetTickTime();
        m_MTZS_SurfaceTime = 0;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateMotion);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_UpdateMotion,50,true);
    }

    protected float MTZS_Resistance(float now)
    {
        if (now < m_MTZS_SurfaceTime) return m_MTZS_Drag;
        m_MTZS_SurfaceTime = now + 0.30;
        m_MTZS_Drag = MTZS_SurfaceResistanceAt(GetPosition());
        return m_MTZS_Drag;
    }

    protected float MTZS_SurfaceResistanceAt(vector p)
    {
        string surface;
        GetGame().SurfaceGetType3D(p[0],p[1] + 0.14,p[2],surface);
        if (surface == "") GetGame().SurfaceGetType(p[0],p[2],surface);
        string env;
        GetGame().ConfigGetText("CfgSurfaces " + surface + " soundEnviron",env);
        surface.ToLower();
        env.ToLower();
        if (surface.Contains("snow") || surface.Contains("ice")) return 0.30;
        if (env == "grass" || env == "forest" || env == "sand" || surface.Contains("mud") || surface.Contains("grass")) return 1.25;
        return 0.66;
    }

    protected float MTZS_Approach(float value,float target,float change)
    {
        return Math.Clamp(target,value - change,value + change);
    }

    protected void MTZS_UpdateMotion()
    {
        float now = GetGame().GetTickTime();
        float dt = Math.Clamp(now - m_MTZS_PreviousTick,0.001,0.12);
        m_MTZS_PreviousTick = now;
        PlayerBase actor = MTZS_GetPusher();
        if (!m_MTZS_Pushing) actor = MTZS_GetRider();
        if (!actor || !actor.IsAlive() || actor.IsUnconscious() || actor.GetParent()!=this || actor.GetItemInHands() || IsRuined() || IsSetForDeletion() || GetHierarchyParent())
        {
            if (m_MTZS_Pushing) MTZS_StopPush(null);
            else MTZS_Release();
            return;
        }
        bool fresh = now - m_MTZS_LastInput < 1.10;
        bool board = fresh && m_MTZS_Pushing && m_MTZS_PlatformHeld;
        float lastPhase = m_MTZS_Platform;
        int lastDirection = m_MTZS_HopDirection;
        m_MTZS_HopDirection = 0;
        if (board && lastPhase < 1)
        {
            m_MTZS_Platform = Math.Min(1.0,lastPhase + dt / HOP_SECONDS);
            if (m_MTZS_Platform < 1) m_MTZS_HopDirection = 1;
        }
        else if (!board && lastPhase > 0)
        {
            m_MTZS_Platform = Math.Max(0.0,lastPhase - dt / HOP_SECONDS);
            if (m_MTZS_Platform > 0) m_MTZS_HopDirection = -1;
        }
        MTZS_SetRearTow(MTZS_CanRearTow(now));
        if (m_MTZS_RearTow)
        {
            // Advance the hop clock above, but let only the infected pull the skis.
            if (lastPhase != m_MTZS_Platform || lastDirection != m_MTZS_HopDirection) SetSynchDirty();
            return;
        }
        float oldSpeed = m_MTZS_Speed;
        vector track = GetDirection();
        float grade = track[1];
        bool glide = !m_MTZS_Pushing || m_MTZS_Platform > 0.18;
        float drag = MTZS_Resistance(now);
        bool braking = !fresh || (!m_MTZS_Pushing && m_MTZS_Brake) || (m_MTZS_Pushing && glide && m_MTZS_Drive < 0);
        if (glide)
        {
            if (braking) m_MTZS_Speed = MTZS_Approach(oldSpeed,0,10.0 * dt);
            else
            {
                float downhill = oldSpeed - 12.0 * grade * dt;
                m_MTZS_Speed = Math.Clamp(MTZS_Approach(downhill,0,(drag + 0.022 * oldSpeed * oldSpeed) * dt),-6.0,12.0);
            }
        }
        else
        {
            float target = 0;
            if (fresh && m_MTZS_Drive > 0)
            {
                target = 2.45 - 0.52 * drag;
                if (m_MTZS_Sprint && actor.CanSprint()) target = 5.4 - 0.94 * drag;
                target *= Math.Clamp(1.0 - 0.99 * grade,0.36,1.2);
            }
            if (fresh && m_MTZS_Drive < 0) target = -1.18;
            float change = Math.Clamp(target - oldSpeed,-8.0 * dt,6.0 * dt);
            // Plant the feet to brake before driving in the opposite direction.
            if (oldSpeed != 0 && oldSpeed * target <= 0)
                change = Math.Clamp(-oldSpeed,-24.0 * dt,24.0 * dt);
            m_MTZS_Speed = oldSpeed + change;
        }
        int steering = 0;
        if (fresh) steering = m_MTZS_Steering;
        if (!MTZS_TravelStep(dt,(oldSpeed + m_MTZS_Speed) * 0.5,steering,actor)) m_MTZS_Speed = 0;
        if (!m_MTZS_Hitched && m_MTZS_Pushing && !glide && fresh && m_MTZS_Drive > 0 && now >= m_MTZS_NextSnag)
        {
            m_MTZS_NextSnag = now + 0.13;
            if (MTZS_CatchAhead(actor)) return;
        }
        if (Math.AbsFloat(oldSpeed - m_MTZS_Speed) > 0.0001 || lastPhase != m_MTZS_Platform || lastDirection != m_MTZS_HopDirection) SetSynchDirty();
    }

    bool MTZS_FindExit(PlayerBase player, out vector exitPosition)
    {
        vector offsets[3] = {"-0.90 0 -0.08", "0.90 0 -0.08", "0 0 -1.34"};
        array<Object> excludes = {this, player};
        for (int i = 0; i < 3; i++)
        {
            vector start = ModelToWorld(offsets[i]);
            vector hit, normal;
            int component;
            if (!DayZPhysics.RaycastRV(start + "0 0.5 0", start - "0 1.1 0", hit, normal, component, null, this, player, false, false, ObjIntersectGeom))
                hit = Vector(start[0], GetGame().SurfaceY(start[0], start[2]), start[2]);
            if (Math.AbsFloat(hit[1] - start[1]) < 0.7 && !GetGame().IsBoxCollidingGeometry(hit + "0 0.94 0", vector.Zero, "0.56 1.65 0.56", ObjIntersectGeom, ObjIntersectView, excludes))
            {
                exitPosition = hit + "0 0.03 0";
                return true;
            }
        }
        return false;
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        float phase = m_MTZS_Platform;
        if (m_MTZS_ViewDirection == m_MTZS_HopDirection)
        {
            if (m_MTZS_HopDirection > 0) phase = Math.Max(phase,MTZS_GetPlatformPhase());
            if (m_MTZS_HopDirection < 0) phase = Math.Min(phase,MTZS_GetPlatformPhase());
        }
        m_MTZS_ViewTime = GetGame().GetTickTime();
        m_MTZS_ViewPhase = phase;
        m_MTZS_ViewDirection = m_MTZS_HopDirection;
        PlayerBase pusher = MTZS_GetPusher();
        if (pusher != m_MTZS_VisiblePusher)
        {
            if (m_MTZS_VisiblePusher) m_MTZS_VisiblePusher.MTZS_DetachPush(this);
            m_MTZS_VisiblePusher = pusher;
            if (pusher) pusher.MTZS_AttachPush(this);
        }
        PlayerBase rider = MTZS_GetRider();
        if (rider != m_MTZS_VisibleRider)
        {
            if (m_MTZS_VisibleRider)
                m_MTZS_VisibleRider.MTZS_Detach(this);
            m_MTZS_VisibleRider = rider;
            if (rider)
                rider.MTZS_Attach(this);
        }
        MTZS_UpdateVisuals();
    }

    protected bool MTZS_HasTetherVisual() { return m_MTZS_Hitched; }
    protected ZombieBase MTZS_GetTetherVisualTarget() { return MTZS_GetInfected(); }
    protected vector MTZS_GetTetherVisualAnchor() { return MTZS_TowAnchor(); }

    protected void MTZS_UpdateVisuals()
    {
        if (!GetGame() || GetGame().IsDedicatedServer() || IsSetForDeletion() || m_MTZS_VisualFrames) return;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateVisuals);
        m_MTZS_VisualFrames = true;
        GetGame().GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(MTZS_VisualFrame);
    }

    protected bool MTZS_MountedArtNeedsFrames() { return false; }
    protected void MTZS_UpdateMountedArt(float dt, vector chassis[4]) {}

    protected void MTZS_PlayAudioCue(string soundSet, vector socket)
    {
        if (!GetGame() || GetGame().IsDedicatedServer() || IsSetForDeletion()) return;
        EffectSound cue = SEffectManager.PlaySoundCachedParams(soundSet,ModelToWorld(socket));
        if (cue) cue.SetAutodestroy(true);
    }

    protected void MTZS_SendFitClick(vector socket)
    {
        // This contact occurs only after the server has committed the action.
        // A player streaming this sled later has no past click to replay.
        if (!GetGame().IsDedicatedServer()) MTZS_PlayAudioCue("MTZS_FitClick_SoundSet",socket);
        if (GetGame().IsMultiplayer())
        {
            ScriptRPC rpc = new ScriptRPC;
            rpc.Write(socket);
            rpc.Send(this,MTZS_RPC_FIT_CLICK,true,null);
        }
    }

    override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
    {
        if (rpc_type != MTZS_RPC_FIT_CLICK)
        {
            super.OnRPC(sender,rpc_type,ctx);
            return;
        }
        vector socket;
        if (!GetGame().IsServer() && ctx.Read(socket)) MTZS_PlayAudioCue("MTZS_FitClick_SoundSet",socket);
    }

    protected EffectSound MTZS_StartAudioLoop(string soundSet, vector socket, float fade)
    {
        EffectSound loopSound = SEffectManager.PlaySoundOnObject(soundSet,this,fade,fade,true);
        if (loopSound)
        {
            loopSound.SetCurrentLocalPosition(socket);
            loopSound.SetAutodestroy(true);
        }
        return loopSound;
    }

    protected bool MTZS_WinchAudible(float now) { return false; }

    protected void MTZS_UpdateAudio()
    {
        float now = GetGame().GetTickTime();
        if (now < m_MTZS_AudioSampleAt) return;
        m_MTZS_AudioSampleAt = now + 0.09;
        bool nearby = vector.DistanceSq(GetGame().GetCurrentCameraPosition(),GetPosition()) < 4900;
        bool winding = nearby && MTZS_WinchAudible(now);
        if (winding && !m_MTZS_WinchSound)
            m_MTZS_WinchSound = MTZS_StartAudioLoop("MTZS_WinchLoop_SoundSet","0.24 0.74 -0.68",0.08);
        else if (!winding && m_MTZS_WinchSound)
            StopSoundSet(m_MTZS_WinchSound);

        // Motion authority advances only over four supported runner contacts.
        // Start and stop thresholds differ to keep gentle starts and reverses quiet.
        float speed = Math.AbsFloat(MTZS_GetSpeed());
        if (!nearby || (!m_MTZS_Pushing && !m_MTZS_Occupied) || speed < 0.10)
        {
            if (m_MTZS_RunnerSound) StopSoundSet(m_MTZS_RunnerSound);
            return;
        }
        if (!m_MTZS_RunnerSound && speed < 0.22) return;
        if (!m_MTZS_RunnerSound || now >= m_MTZS_AudioSurfaceAt)
        {
            m_MTZS_AudioSurfaceAt = now + 0.32;
            bool soft = MTZS_SurfaceResistanceAt(GetPosition()) > 1;
            if (m_MTZS_RunnerSound && soft != m_MTZS_RunnerSoft)
                StopSoundSet(m_MTZS_RunnerSound);
            m_MTZS_RunnerSoft = soft;
        }
        float gain = Math.Clamp(0.29 + speed * 0.105,0.29,1);
        if (!m_MTZS_RunnerSound)
        {
            string runnerSet = "MTZS_SkiHardLoop_SoundSet";
            if (m_MTZS_RunnerSoft) runnerSet = "MTZS_SkiGrassLoop_SoundSet";
            m_MTZS_RunnerSound = MTZS_StartAudioLoop(runnerSet,"0 0.055 -0.04",0.16);
            m_MTZS_RunnerGain = -1;
        }
        if (m_MTZS_RunnerSound && Math.AbsFloat(gain - m_MTZS_RunnerGain) > 0.035)
        {
            m_MTZS_RunnerSound.SetSoundMaxVolume(gain);
            m_MTZS_RunnerSound.SetSoundVolume(gain);
            m_MTZS_RunnerGain = gain;
        }
    }

    protected void MTZS_VisualFrame(float dt)
    {
        if (IsSetForDeletion()) return;
        m_MTZS_ChildPoseChanged = false;
        vector chassis[4];
        GetRenderTransform(chassis);
        ZombieBase infected = MTZS_GetTetherVisualTarget();
        if (infected)
        {
            m_MTZS_LastVisualTarget = infected;
            m_MTZS_VisualTargetGap = 0;
        }
        else
        {
            // Claims and object references may arrive a snapshot apart. While
            // the line still exists, keep fitting to this actor's current pose.
            m_MTZS_VisualTargetGap += dt;
            if (MTZS_HasTetherVisual() && m_MTZS_VisualTargetGap < 0.18 && m_MTZS_LastVisualTarget && !m_MTZS_LastVisualTarget.IsSetForDeletion())
                infected = m_MTZS_LastVisualTarget;
            else
                m_MTZS_LastVisualTarget = null;
        }
        vector target[4];
        if (infected)
            infected.GetRenderTransform(target);
        MTZS_UpdateTetherArt(dt,infected,chassis,target);
        ZombieBase baitTarget;
        if (m_MTZS_Hitched) baitTarget = infected;
        if (MTZS_HasBaitPole()) MTZS_AnimateBait(baitTarget,chassis,target,dt);
        else if (m_MTZS_Pole || m_MTZS_PoleExtension || m_MTZS_Bait) MTZS_ClearBait();
        MTZS_UpdateMountedArt(dt,chassis);
        MTZS_UpdateAudio();
        if (m_MTZS_ChildPoseChanged) Update();
        if (!MTZS_HasTetherVisual() && !m_MTZS_Pushing && !m_MTZS_Occupied && m_MTZS_PoleTransfer <= 0 && !MTZS_MountedArtNeedsFrames())
        {
            // Inventory and replication wake the frame immediately. Poll a parked
            // object occasionally for editor/admin repositioning without a net event.
            m_MTZS_VisualFrames = false;
            GetGame().GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_VisualFrame);
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_UpdateVisuals,350,false);
        }
    }

    protected void MTZS_UpdateTetherArt(float dt, ZombieBase infected, vector chassis[4], vector target[4])
    {
        if (infected) MTZS_AnimateRope(chassis,target);
        else if (m_MTZS_Rope)
        {
            MTZS_DeleteVisualPart(m_MTZS_Rope);
            m_MTZS_Rope = null;
        }
    }

    protected void MTZS_AnimateRope(vector chassis[4], vector target[4])
    {
        // The capture subtype selects a different memory socket. Reuse its
        // local coordinate on this frame's rendered chassis, including pitch.
        vector socket = WorldToModel(MTZS_GetTetherVisualAnchor());
        vector anchor = socket.Multiply4(chassis);
        vector torsoOffset = "0 0.94 -0.17";
        vector torso = torsoOffset.Multiply4(target);
        if (!m_MTZS_Hitched)
        {
            torsoOffset = "0 0.94 0";
            torso = torsoOffset.Multiply4(target);
            vector towardSled = anchor - torso;
            towardSled[1] = 0;
            if (towardSled.LengthSq() > 0.04)
                torso += towardSled.Normalized() * 0.16;
        }
        if (!m_MTZS_Rope)
        {
            m_MTZS_Rope = GetGame().CreateObjectEx("MT_ZedSledTowVisual",anchor,ECE_LOCAL | ECE_NOSURFACEALIGN);
            if (m_MTZS_Rope) MTZS_ReadVisualEnds(m_MTZS_Rope,1.0,m_MTZS_RopeMount,m_MTZS_RopeTip);
        }
        if (m_MTZS_Rope)
            MTZS_FitVisual(m_MTZS_Rope,m_MTZS_RopeMount,m_MTZS_RopeTip,anchor,torso,chassis,!m_MTZS_Hitched);

    }

    protected vector MTZS_GetVisualMount(Object part)
    {
        if (part.MemoryPointExists("mount"))
            return part.GetMemoryPointPos("mount");
        return vector.Zero - part.GetBoundingCenter();
    }

    protected vector MTZS_GetBaitAim(ZombieBase infected, vector target[4], float dt, out vector forward)
    {
        forward = target[2];
        forward[1] = 0;
        if (forward.LengthSq() < 0.01)
        {
            forward = GetDirection();
            forward[1] = 0;
        }
        if (forward.LengthSq() < 0.01) forward = "0 0 1";
        forward.Normalize();
        if (m_MTZS_BaitInfected != infected)
        {
            m_MTZS_BaitInfected = infected;
            m_MTZS_BaitHead = infected.GetBoneIndexByName("head");
            m_MTZS_HasBaitPosition = false;
        }

        vector neutral = "0 1.62 0.10";
        if (!m_MTZS_HasBaitPosition)
        {
            m_MTZS_FilteredHead = neutral;
            m_MTZS_BaitSide = m_MTZS_Steering * 0.36;
            m_MTZS_HasBaitPosition = true;
        }
        // Filter the animation in the infected's own frame. Its world travel
        // and turns stay on the exact same render sample as the tether.
        float weight = 1 - Math.Pow(0.5,Math.Clamp(dt,0,0.12) / 0.04);
        if (m_MTZS_BaitHead != -1)
        {
            vector animatedHead = infected.GetBonePositionMS(m_MTZS_BaitHead);
            // Keep the last sound sample during a skeleton LOD change.
            if (vector.DistanceSq(neutral,animatedHead) < 0.65)
                m_MTZS_FilteredHead += (animatedHead - m_MTZS_FilteredHead) * weight;
        }
        m_MTZS_BaitSide += (m_MTZS_Steering * 0.36 - m_MTZS_BaitSide) * weight;
        vector head = m_MTZS_FilteredHead.Multiply4(target);
        vector right = Vector(forward[2],0,-forward[0]);
        return head + forward * 0.55 + right * m_MTZS_BaitSide + "0 0.27 0";
    }

    protected void MTZS_AnimateBait(ZombieBase infected, vector chassis[4], vector target[4], float dt)
    {
        bool baited = MTZS_HasTowBait();
        vector parkedBase = POLE_ORIGIN + "0 0.03 0";
        vector parkedGrip = parkedBase.Multiply4(chassis);
        vector parkedEnd = parkedBase + "0 0.24 2.50";
        vector parkedTip = parkedEnd.Multiply4(chassis);
        PlayerBase navigator = MTZS_GetBaitOperator();
        vector hand;
        vector forward = chassis[2];
        bool held = infected && baited && navigator && navigator.MTZS_GetBaitHandOnFrame(this,chassis,hand);
        float transfer = Math.Clamp(dt,0,0.05) / 0.22;
        if (held)
        {
            m_MTZS_PoleTransfer = Math.Min(1,m_MTZS_PoleTransfer + transfer);
            m_MTZS_CarriedGrip = hand.InvMultiply4(chassis);
            vector aim = MTZS_GetBaitAim(infected,target,dt,forward);
            m_MTZS_CarriedTip = aim.InvMultiply4(chassis);
        }
        else
        {
            m_MTZS_PoleTransfer = Math.Max(0,m_MTZS_PoleTransfer - transfer);
            m_MTZS_HasBaitPosition = false;
            m_MTZS_BaitInfected = null;
        }
        bool docked = m_MTZS_PoleTransfer == 0;
        if (docked && m_MTZS_Pole && m_MTZS_PoleExtension && baited == (m_MTZS_Bait != null) && vector.DistanceSq(parkedGrip,m_MTZS_ParkedGrip) < 0.000001 && vector.DistanceSq(parkedTip,m_MTZS_ParkedTip) < 0.000001)
            return;
        vector grip = parkedGrip;
        vector goal = parkedTip;
        if (!docked)
        {
            float blend = m_MTZS_PoleTransfer * m_MTZS_PoleTransfer * (3 - 2 * m_MTZS_PoleTransfer);
            grip += (m_MTZS_CarriedGrip.Multiply4(chassis) - grip) * blend;
            goal += (m_MTZS_CarriedTip.Multiply4(chassis) - goal) * blend;
        }
        vector axis = (goal - grip).Normalized();
        if (axis.LengthSq() < 0.5 || Math.AbsFloat(vector.Dot(axis,vector.Up)) > 0.98)
            axis = (parkedTip - parkedGrip).Normalized();
        // Put the wrapped handgrip in the palm; the stick butt sits behind it.
        vector mount = grip - axis * POLE_GRIP_OFFSET;
        float length = vector.Distance(goal,mount);
        float reach = Math.Clamp(length, POLE_SHAFT_LENGTH + 0.06, POLE_SHAFT_LENGTH + POLE_EXTENSION_LENGTH - POLE_MIN_OVERLAP);
        vector tip = mount + axis * reach;
        MTZS_DrawPole(mount,axis,tip,forward,chassis,baited);
        m_MTZS_ParkedGrip = vector.Zero;
        if (docked && m_MTZS_Pole && m_MTZS_Pole.GetParent() == this && m_MTZS_PoleExtension && m_MTZS_PoleExtension.GetParent() == this && (!baited || (m_MTZS_Bait && m_MTZS_Bait.GetParent() == this)))
        {
            m_MTZS_ParkedGrip = parkedGrip;
            m_MTZS_ParkedTip = parkedTip;
        }
    }

    protected void MTZS_DrawPole(vector mount, vector axis, vector tip, vector forward, vector chassis[4], bool baited)
    {
        if (!m_MTZS_Pole)
        {
            m_MTZS_Pole = GetGame().CreateObjectEx("MT_ZedSledBaitVisual",mount,ECE_LOCAL | ECE_NOSURFACEALIGN);
            if (m_MTZS_Pole) m_MTZS_PoleMount = MTZS_GetVisualMount(m_MTZS_Pole);
        }
        if (!m_MTZS_PoleExtension)
        {
            m_MTZS_PoleExtension = GetGame().CreateObjectEx("MT_ZedSledBaitExtensionVisual",mount,ECE_LOCAL | ECE_NOSURFACEALIGN);
            if (m_MTZS_PoleExtension) m_MTZS_ExtensionMount = MTZS_GetVisualMount(m_MTZS_PoleExtension);
        }
        if (baited && !m_MTZS_Bait)
        {
            m_MTZS_Bait = GetGame().CreateObjectEx("MT_ZedSledBaitMeatVisual",tip,ECE_LOCAL | ECE_NOSURFACEALIGN);
            if (m_MTZS_Bait) m_MTZS_BaitMount = MTZS_GetVisualMount(m_MTZS_Bait);
        }
        else if (!baited && m_MTZS_Bait)
        {
            MTZS_DeleteVisualPart(m_MTZS_Bait);
            m_MTZS_Bait = null;
        }
        if (m_MTZS_Pole) MTZS_AlignVisual(m_MTZS_Pole,m_MTZS_PoleMount,mount,axis,chassis[1],chassis,1);
        if (m_MTZS_PoleExtension)
            MTZS_AlignVisual(m_MTZS_PoleExtension,m_MTZS_ExtensionMount,tip - axis * POLE_EXTENSION_LENGTH,axis,chassis[1],chassis,1);
        if (m_MTZS_Bait)
            MTZS_AlignVisual(m_MTZS_Bait,m_MTZS_BaitMount,tip,forward,vector.Up,chassis,1);
    }

    protected void MTZS_ReadVisualEnds(Object visual, float length, out vector mount, out vector tip)
    {
        if (visual.MemoryPointExists("mount") && visual.MemoryPointExists("tip"))
        {
            mount = visual.GetMemoryPointPos("mount");
            tip = visual.GetMemoryPointPos("tip");
            if (vector.DistanceSq(tip,mount) > 0.01) return;
        }
        // Visual-only, unmarked legacy models are centered on their bounds.
        mount = vector.Zero - visual.GetBoundingCenter();
        tip = mount + Vector(0,0,length);
    }

    protected void MTZS_FitVisual(Object visual, vector mount, vector tip, vector start, vector finish, vector chassis[4], bool lengthOnly)
    {
        vector segment = finish - start;
        float length = segment.Length();
        if (length < 0.02) return;
        vector axis = tip - mount;
        float scale = length / axis.Length();
        vector direction = segment.Normalized();
        if (axis[2] < 0) direction = direction * -1.0;
        float width = scale;
        if (lengthOnly) width = 1;
        MTZS_AlignVisual(visual,mount,start,direction,vector.Up,chassis,width,scale);
    }

    protected void MTZS_AlignVisual(Object visual, vector mount, vector start, vector direction, vector up, vector chassis[4], float width, float length = 1)
    {
        vector rotation[4];
        vector orthogonal = direction.Cross(up).Cross(direction).Normalized();
        Math3D.DirectionAndUpMatrix(direction,orthogonal,rotation);
        rotation[0] = rotation[0] * width;
        rotation[1] = rotation[1] * width;
        rotation[2] = rotation[2] * length;
        rotation[3] = start - rotation[0] * mount[0] - rotation[1] * mount[1] - rotation[2] * mount[2];
        vector childPose[4];
        Math3D.MatrixInvMultiply4(chassis,rotation,childPose);
        if (visual.GetParent() == this)
        {
            vector previous[4];
            visual.GetLocalTransform(previous);
            if (vector.DistanceSq(previous[3],childPose[3]) < 0.00000001 && vector.DistanceSq(previous[2],childPose[2]) < 0.00000001 && vector.DistanceSq(previous[1],childPose[1]) < 0.00000001 && vector.DistanceSq(previous[0],childPose[0]) < 0.00000001)
                return;
            RemoveChild(visual,false);
        }
        visual.SetTransform(childPose);
        if (!AddChild(visual,-1))
            visual.SetTransform(rotation);
        m_MTZS_ChildPoseChanged = true;
    }

    protected void MTZS_DeleteVisualPart(Object part)
    {
        if (!part) return;
        if (part.GetParent() == this) RemoveChild(part,false);
        GetGame().ObjectDelete(part);
        m_MTZS_ChildPoseChanged = true;
    }

    protected void MTZS_ClearBait()
    {
        MTZS_DeleteVisualPart(m_MTZS_Pole);
        MTZS_DeleteVisualPart(m_MTZS_PoleExtension);
        MTZS_DeleteVisualPart(m_MTZS_Bait);
        m_MTZS_Pole = null;
        m_MTZS_PoleExtension = null;
        m_MTZS_Bait = null;
        m_MTZS_BaitInfected = null;
        m_MTZS_HasBaitPosition = false;
        m_MTZS_PoleTransfer = 0;
    }

    protected void MTZS_ClearVisuals()
    {
        MTZS_ClearBait();
        MTZS_DeleteVisualPart(m_MTZS_Rope);
        m_MTZS_Rope = null;
    }

    override void EEDelete(EntityAI parent)
    {
        if (m_MTZS_WinchSound) StopSoundSet(m_MTZS_WinchSound);
        if (m_MTZS_RunnerSound) StopSoundSet(m_MTZS_RunnerSound);
        if (GetGame())
        {
            if (GetGame().IsServer() && m_MTZS_Pushing) MTZS_StopPush(null);
            if (m_MTZS_VisiblePusher) m_MTZS_VisiblePusher.MTZS_DetachPush(this);
            if (GetGame().IsServer() && (m_MTZS_Hitched || m_MTZS_Occupied))
                MTZS_Release();
            if (m_MTZS_VisibleRider)
                m_MTZS_VisibleRider.MTZS_Detach(this);
            GetGame().GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_VisualFrame);
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_UpdateVisuals);
            MTZS_ClearVisuals();
        }
        super.EEDelete(parent);
    }
};
