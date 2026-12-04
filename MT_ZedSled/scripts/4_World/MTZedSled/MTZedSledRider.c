modded class PlayerBase
{
    static const int MTZS_RIDE_INPUT = 7804261;
    static const int MTZS_PUSH_INPUT = 7804262;
    static const int MTZS_CAPTURE_FIRE_INPUT = 7804263;
    protected MT_ZedSled m_MTZS_Sled;
    protected MT_ZedSled m_MTZS_LocalHandle;
    protected bool m_MTZS_Pushing;
    protected bool m_MTZS_LetGo;
    protected bool m_MTZS_HopKeyDown;
    protected bool m_MTZS_WinchSpaceConsumed;
    protected int m_MTZS_WinchBlendVar = -1, m_MTZS_WinchPhaseVar = -1;
    protected int m_MTZS_TriggerReachVar = -1, m_MTZS_TriggerPullVar = -1;
    protected float m_MTZS_WinchBlend;
    protected bool m_MTZS_CaptureFireArmed, m_MTZS_CaptureFirePending;
    protected float m_MTZS_HopPressed, m_MTZS_HopReleased;
    protected dBlock m_MTZS_Collision;
    protected float m_MTZS_NextInput;
    protected int m_MTZS_LastDrive, m_MTZS_LastSteer;
    protected bool m_MTZS_LastSprint, m_MTZS_LastPlatform, m_MTZS_LastBrake;
    protected float m_MTZS_Stride, m_MTZS_GaitSpeed, m_MTZS_SprintBlend;
    protected vector m_MTZS_Pelvis, m_MTZS_PoseTranslation;
    protected int m_MTZS_PelvisBone;
    protected int m_MTZS_BaitWrist;
    protected bool m_MTZS_HasPalmSample;
    protected vector m_MTZS_PalmSample;
    protected int m_MTZS_BaitBlendVar = -1, m_MTZS_BaitTurnVar = -1;
    protected float m_MTZS_BaitBlend, m_MTZS_BaitSteer;

    MT_ZedSled MTZS_GetLinkedSled()
    {
        if (m_MTZS_Sled && GetParent() == m_MTZS_Sled)
            return m_MTZS_Sled;
        return null;
    }

    void MTZS_SetLocalHandleAction(MT_ZedSled sled)
    {
        m_MTZS_LocalHandle = sled;
        if (sled)
        {
            m_MTZS_LetGo = false;
            m_MTZS_NextInput = 0;
        }
    }

    bool MTZS_RequestHandleRelease(MT_ZedSled sled)
    {
        if (!sled || sled != m_MTZS_Sled || !m_MTZS_Pushing)
            return true;
        m_MTZS_LetGo = true;
        return sled.MTZS_FeetOnGround();
    }

    void MTZS_Attach(MT_ZedSled sled)
    {
        if (sled && sled.MTZS_GetRider() == this)
            MTZS_Link(sled, false);
    }

    void MTZS_AttachPush(MT_ZedSled sled)
    {
        if (sled && sled.MTZS_GetPusher() == this)
            MTZS_Link(sled, true);
    }

    protected void MTZS_Link(MT_ZedSled sled, bool pushing)
    {
        if (m_MTZS_Sled == sled && m_MTZS_Pushing == pushing && GetParent() == sled)
            return;
        if (GetParent() && GetParent() != m_MTZS_Sled && GetParent() != sled)
            return;
        if (m_MTZS_Sled && m_MTZS_Sled != sled)
            MTZS_Unlink(m_MTZS_Sled);

        m_MTZS_Sled = sled;
        m_MTZS_Pushing = pushing;
        m_MTZS_HasPalmSample = false;
        m_MTZS_LetGo = false;
        m_MTZS_NextInput = 0;
        m_MTZS_LastPlatform = false;
        m_MTZS_HopKeyDown = false;
        m_MTZS_WinchSpaceConsumed = false;
        m_MTZS_WinchBlend = 0;
        m_MTZS_CaptureFireArmed = false;
        m_MTZS_CaptureFirePending = false;
        m_MTZS_HopPressed = 0;
        m_MTZS_HopReleased = 0;
        m_MTZS_Stride = 0.03;
        m_MTZS_GaitSpeed = 0;
        m_MTZS_SprintBlend = 0;
        m_MTZS_Pelvis = "0 0.949 0.028";
        if (!pushing)
            m_MTZS_Pelvis = "0 0.680 -0.190";
        m_MTZS_PoseTranslation = vector.Zero;
        if (!GetGame().IsDedicatedServer())
        {
            m_MTZS_PelvisBone = GetBoneIndexByName("Pelvis");
            m_MTZS_BaitWrist = GetBoneIndexByName("RightHand");
            if (!m_MT_GraphBound)
                MT_BindPushGraph();
            HumanAnimInterface graph = GetAnimInterface();
            m_MTZS_WinchBlendVar = graph.BindVariableFloat("MTZS_WinchBlend");
            m_MTZS_WinchPhaseVar = graph.BindVariableFloat("MTZS_WinchPhase");
            m_MTZS_TriggerReachVar = graph.BindVariableFloat("MTZS_TriggerReach");
            m_MTZS_TriggerPullVar = graph.BindVariableFloat("MTZS_TriggerPull");
            m_MTZS_BaitBlendVar = graph.BindVariableFloat("MTZS_BaitBlend");
            m_MTZS_BaitTurnVar = graph.BindVariableFloat("MTZS_BaitTurn");
            MTZS_ClearPose();
        }
        if (!m_MTZS_Collision)
            m_MTZS_Collision = dBodyCollisionBlock(this, sled);
        if (GetParent() != sled)
        {
            vector frame[4];
            MTZS_LinkFrame(sled, frame);
            LinkToLocalSpaceOf(sled, frame);
        }
    }

    void MTZS_Detach(MT_ZedSled sled)
    {
        if (!sled || sled != m_MTZS_Sled || m_MTZS_Pushing)
            return;
        MTZS_Unlink(sled);
        if (GetGame().IsServer() || IsControlledPlayer())
        {
            vector exitPosition;
            if (!sled.MTZS_FindExit(this, exitPosition))
                exitPosition = sled.ModelToWorld("0 1.05 -0.08");
            SetPosition(exitPosition);
        }
    }

    void MTZS_DetachPush(MT_ZedSled sled)
    {
        if (sled && sled == m_MTZS_Sled && m_MTZS_Pushing)
            MTZS_Unlink(sled);
    }

    protected void MTZS_Unlink(MT_ZedSled sled)
    {
        if (GetParent() == sled)
            UnlinkFromLocalSpace();
        if (m_MTZS_Collision)
        {
            dBodyRemoveBlock(this, m_MTZS_Collision);
            m_MTZS_Collision = null;
        }
        if (!GetGame().IsDedicatedServer() && m_MT_GraphBound)
            MTZS_ClearPose();
        m_MTZS_Sled = null;
        if (m_MTZS_LocalHandle == sled)
            m_MTZS_LocalHandle = null;
        m_MTZS_Pushing = false;
        m_MTZS_WinchSpaceConsumed = false;
        m_MTZS_WinchBlend = 0;
        m_MTZS_LetGo = false;
        m_MTZS_CaptureFireArmed = false;
        m_MTZS_CaptureFirePending = false;
        m_MTZS_PoseTranslation = vector.Zero;
    }

    protected void MTZS_ClearPose()
    {
        // Both mods use the same compiled survivor graph. Clear its previous
        // hand/boot corrections before the new action takes ownership.
        AnimSetFloat(m_MT_LeftX, 0);
        AnimSetFloat(m_MT_LeftY, 0);
        AnimSetFloat(m_MT_LeftZ, 0);
        AnimSetFloat(m_MT_RightX, 0);
        AnimSetFloat(m_MT_RightY, 0);
        AnimSetFloat(m_MT_RightZ, 0);
        AnimSetFloat(m_MT_LBootX, 0);
        AnimSetFloat(m_MT_LBootY, 0);
        AnimSetFloat(m_MT_LBootZ, 0);
        AnimSetFloat(m_MT_RBootX, 0);
        AnimSetFloat(m_MT_RBootY, 0);
        AnimSetFloat(m_MT_RBootZ, 0);
        AnimSetFloat(m_MT_LPlantX, 0);
        AnimSetFloat(m_MT_LPlantZ, 0);
        AnimSetFloat(m_MT_RPlantX, 0);
        AnimSetFloat(m_MT_RPlantZ, 0);
        AnimSetFloat(m_MT_DeckBlend, 0);
        AnimSetFloat(m_MT_DeckVar, 0);
        AnimSetFloat(m_MT_DeckPitch, 0);
        AnimSetFloat(m_MT_DeckRoll, 0);
        AnimSetFloat(m_MT_DeckYaw, 0);
        AnimSetFloat(m_MT_DeckBodyX, 0);
        AnimSetFloat(m_MT_DeckBodyY, 0);
        AnimSetFloat(m_MT_DeckBodyZ, 0);
        AnimSetFloat(m_MT_SprintVar, 0);
        AnimSetFloat(m_MT_SpeedVar, 0);
        AnimSetFloat(m_MT_PhaseVar, 0.03);
        if (m_MTZS_WinchBlendVar >= 0) AnimSetFloat(m_MTZS_WinchBlendVar, 0);
        if (m_MTZS_WinchPhaseVar >= 0) AnimSetFloat(m_MTZS_WinchPhaseVar, 0);
        if (m_MTZS_TriggerReachVar >= 0) AnimSetFloat(m_MTZS_TriggerReachVar, 0);
        if (m_MTZS_TriggerPullVar >= 0) AnimSetFloat(m_MTZS_TriggerPullVar, 0);
        m_MTZS_BaitBlend = 0;
        m_MTZS_BaitSteer = 0;
        if (m_MTZS_BaitBlendVar >= 0) AnimSetFloat(m_MTZS_BaitBlendVar, 0);
        if (m_MTZS_BaitTurnVar >= 0) AnimSetFloat(m_MTZS_BaitTurnVar, 0.5);
    }

    protected vector MTZS_PoseOrigin(MT_ZedSled sled)
    {
        if (m_MTZS_Pushing)
            return sled.MTZS_GetPushRoot();
        return MT_ZedSled.SEAT_ROOT;
    }

    bool MTZS_GetBaitHand(MT_ZedSled sled, out vector hand)
    {
        if (!sled) return false;
        vector chassis[4];
        sled.GetRenderTransform(chassis);
        return MTZS_GetBaitHandOnFrame(sled,chassis,hand);
    }

    bool MTZS_GetBaitHandOnFrame(MT_ZedSled sled, vector chassis[4], out vector hand)
    {
        if (!sled || sled != MTZS_GetLinkedSled() || !IsAlive() || IsUnconscious())
            return false;
        // Use the neutral grip of each authored pose until the bones stream in.
        vector socket = "0.310 0.875 0.070";
        if (m_MTZS_Pushing)
            socket = "0.247 1.045 -0.637";
        hand = socket.Multiply4(chassis);
        if (m_MTZS_BaitWrist != -1 && m_MT_GraphBound && m_MT_RightKnuckle != -1)
        {
            vector actor[4];
            GetRenderTransform(actor);
            vector wrist = GetBonePositionMS(m_MTZS_BaitWrist);
            vector knuckle = GetBonePositionMS(m_MT_RightKnuckle);
            vector palm = wrist + (knuckle - wrist) * 0.68;
            // A remote survivor may stream before its first skeletal pose.
            float spanSq = vector.DistanceSq(wrist,knuckle);
            if (spanSq > 0.0012 && spanSq < 0.045 && vector.DistanceSq(palm.Multiply4(actor),hand) < 0.56)
            {
                m_MTZS_PalmSample = palm;
                m_MTZS_HasPalmSample = true;
            }
            if (m_MTZS_HasPalmSample)
                hand = m_MTZS_PalmSample.Multiply4(actor);
        }
        return true;
    }

    protected void MTZS_LinkFrame(MT_ZedSled sled, out vector localFrame[4])
    {
        // Keep DayZ's character controller upright. Pitch and bank are
        // reconstructed once in the visual graph about the authored origin.
        vector parentFrame[4], upright[4];
        sled.GetTransform(parentFrame);
        vector heading = parentFrame[2];
        heading[1] = 0;
        heading.Normalize();
        Math3D.DirectionAndUpMatrix(heading, vector.Up, upright);
        upright[3] = sled.ModelToWorld(MTZS_PoseOrigin(sled));
        Math3D.MatrixInvMultiply4(parentFrame, upright, localFrame);
    }

    override bool CanJump()
    {
        return !m_MTZS_LocalHandle && !m_MTZS_Sled && super.CanJump();
    }

    override bool CanClimb(int climbType, SHumanCommandClimbResult climbRes)
    {
        return !m_MTZS_LocalHandle && !m_MTZS_Sled && super.CanClimb(climbType, climbRes);
    }

    override bool HeadingModel(float pDt, SDayZPlayerHeadingModel pModel)
    {
        if (MTZS_GetLinkedSled())
            return false;
        return super.HeadingModel(pDt, pModel);
    }

    override void OnPhysMove(float dt, vector transform[4])
    {
        super.OnPhysMove(dt, transform);
        MT_ZedSled sled = MTZS_GetLinkedSled();
        if (sled)
            MTZS_LinkFrame(sled, transform);
    }

    protected void MTZS_UpdatePose(MT_ZedSled sled, float dt)
    {
        // Both action columns tilt about Pelvis. Move this pivot by (R-I)*p
        // so the complete actor rotates about the ski frame, including boots.
        vector zero = WorldToModel(sled.GetPosition());
        vector across = WorldToModel(sled.ModelToWorld("1 0 0")) - zero;
        vector up = WorldToModel(sled.ModelToWorld("0 1 0")) - zero;
        vector forward = WorldToModel(sled.ModelToWorld("0 0 1")) - zero;
        vector origin = WorldToModel(sled.ModelToWorld(MTZS_PoseOrigin(sled)));
        if (origin.LengthSq() > 0.36)
            return;
        if (m_MTZS_PelvisBone != -1)
        {
            vector pivot = WorldToModel(GetBonePositionWS(m_MTZS_PelvisBone)) - m_MTZS_PoseTranslation;
            if (pivot.LengthSq() < 2.56 && pivot[1] > 0.35 && pivot[1] < 1.35)
                m_MTZS_Pelvis = pivot;
        }
        m_MTZS_PoseTranslation = origin + across * m_MTZS_Pelvis[0] + up * m_MTZS_Pelvis[1] + forward * m_MTZS_Pelvis[2] - m_MTZS_Pelvis;
        AnimSetFloat(m_MT_DeckPitch, Math.Atan2(forward[1], up[1]));
        AnimSetFloat(m_MT_DeckRoll, -Math.Asin(Math.Clamp(across[1], -1, 1)));
        AnimSetFloat(m_MT_DeckYaw, Math.Atan2(across[2], across[0]));
        AnimSetFloat(m_MT_DeckBodyX, m_MTZS_PoseTranslation[0]);
        AnimSetFloat(m_MT_DeckBodyY, m_MTZS_PoseTranslation[1]);
        AnimSetFloat(m_MT_DeckBodyZ, m_MTZS_PoseTranslation[2]);
        MTZS_UpdateBaitArm(sled,dt);
        if (!m_MTZS_Pushing)
            return;

        MT_ZedSledCapture capture = MT_ZedSledCapture.Cast(sled);
        if (capture && m_MTZS_TriggerReachVar >= 0 && m_MTZS_TriggerPullVar >= 0)
        {
            AnimSetFloat(m_MTZS_TriggerReachVar, capture.MTZS_GetTriggerReach());
            AnimSetFloat(m_MTZS_TriggerPullVar, capture.MTZS_GetCaptureLeverVisualPhase());
        }
        if (capture && m_MTZS_WinchBlendVar >= 0 && m_MTZS_WinchPhaseVar >= 0)
        {
            bool winding = capture.MTZS_IsCaptureReeling() && capture.MTZS_GetPusher() == this;
            if (winding)
                m_MTZS_WinchBlend = Math.Min(1, m_MTZS_WinchBlend + dt / 0.30);
            else
                m_MTZS_WinchBlend = Math.Max(0, m_MTZS_WinchBlend - dt / 0.24);
            float handWeight = m_MTZS_WinchBlend * m_MTZS_WinchBlend * (3 - 2 * m_MTZS_WinchBlend);
            AnimSetFloat(m_MTZS_WinchPhaseVar, capture.MTZS_GetCaptureDrumVisualPhase());
            AnimSetFloat(m_MTZS_WinchBlendVar, handWeight);
        }
        float rolling = sled.MTZS_GetSpeed();
        m_MTZS_GaitSpeed = Math.Lerp(m_MTZS_GaitSpeed, rolling, Math.Clamp(dt * 12, 0, 1));
        float pace = Math.AbsFloat(m_MTZS_GaitSpeed);
        float jog = Math.Clamp((pace - 0.90) / 1.20, 0, 1);
        float sprint = 0;
        if (sled.MTZS_IsSprinting())
            sprint = 1;
        m_MTZS_SprintBlend += Math.Clamp(sprint - m_MTZS_SprintBlend, -dt * 6.0, dt * 4.8);
        float stride = Math.Lerp(1.02, 1.68, jog);
        stride = Math.Lerp(stride, 2.0832, m_MTZS_SprintBlend);
        if (Math.AbsFloat(rolling) > 0.04)
            m_MTZS_Stride += dt * m_MTZS_GaitSpeed / stride;
        else
        {
            float planted = 0.03 + 0.5 * Math.Round((m_MTZS_Stride - 0.03) * 2);
            m_MTZS_Stride += Math.Clamp(planted - m_MTZS_Stride, -dt * 1.5, dt * 1.5);
        }
        m_MTZS_Stride -= Math.Floor(m_MTZS_Stride);
        float hop;
        if (!m_MTZS_WinchSpaceConsumed && (!capture || !capture.MTZS_WinchOwnsSpace()))
            hop = MTZS_VisualHop(sled);
        float gather = Math.Clamp(hop * 6, 0, 1);
        AnimSetFloat(m_MT_SpeedVar, Math.Min(pace, 7));
        AnimSetFloat(m_MT_PhaseVar, m_MTZS_Stride);
        AnimSetFloat(m_MT_SprintVar, m_MTZS_SprintBlend);
        AnimSetFloat(m_MT_DeckVar, hop);
        AnimSetFloat(m_MT_DeckBlend, gather * gather * (3 - 2 * gather));
    }

    protected void MTZS_UpdateBaitArm(MT_ZedSled sled, float dt)
    {
        if (m_MTZS_BaitBlendVar < 0 || m_MTZS_BaitTurnVar < 0) return;
        float steer;
        bool holding = IsAlive() && !IsUnconscious() && sled.MTZS_GetBaitSteer(this,steer);
        float frame = Math.Clamp(dt,0,0.05);
        float change = frame / 0.22;
        if (!holding) change = -change;
        m_MTZS_BaitBlend = Math.Clamp(m_MTZS_BaitBlend + change,0,1);
        float weight = 1 - Math.Pow(0.5,frame / 0.04);
        m_MTZS_BaitSteer = Math.Lerp(m_MTZS_BaitSteer, steer, weight);
        float eased = m_MTZS_BaitBlend * m_MTZS_BaitBlend * (3 - 2 * m_MTZS_BaitBlend);
        AnimSetFloat(m_MTZS_BaitTurnVar, 0.5 + m_MTZS_BaitSteer * 0.5);
        AnimSetFloat(m_MTZS_BaitBlendVar, eased);
    }

    protected void MTZS_PreviewHopEdge(MT_ZedSled sled, bool down)
    {
        if (GetGame().IsServer() || down == m_MTZS_HopKeyDown)
            return;
        m_MTZS_HopKeyDown = down;
        if (!down)
        {
            m_MTZS_HopReleased = GetGame().GetTickTime();
            return;
        }
        if (sled.MTZS_GetPusher() == this && sled.MTZS_FeetOnGround())
        {
            m_MTZS_HopPressed = GetGame().GetTickTime();
            m_MTZS_HopReleased = 0;
        }
    }

    protected float MTZS_VisualHop(MT_ZedSled sled)
    {
        float phase = Math.Clamp(sled.MTZS_GetPlatformPhase(), 0, 1);
        if (m_MTZS_HopPressed <= 0)
            return phase;
        // Like the trolley, show the initial weight shift on the local Space
        // edge. A denied or tapped request settles back to the ground.
        float now = GetGame().GetTickTime();
        float limit = m_MTZS_HopPressed + 0.16;
        if (m_MTZS_HopReleased > 0)
            limit = Math.Min(limit, m_MTZS_HopReleased);
        float preview = Math.Clamp(Math.Min(now, limit) - m_MTZS_HopPressed, 0, 0.08);
        preview = Math.Max(0, preview - Math.Max(0, now - limit));
        if (phase * MT_ZedSled.HOP_SECONDS >= 0.08 || now > limit + 0.08)
            m_MTZS_HopPressed = 0;
        return Math.Max(phase, preview / MT_ZedSled.HOP_SECONDS);
    }

    override void CommandHandler(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
    {
        MT_ZedSled sled = MTZS_GetLinkedSled();
        if (sled && GetInputController())
            GetInputController().OverrideMovementSpeed(HumanInputControllerOverrideType.ONE_FRAME, 0.0);
        super.CommandHandler(pDt, pCurrentCommandID, pCurrentCommandFinished);
        if (GetGame().IsDedicatedServer())
            return;
        if (this == PlayerBase.Cast(GetGame().GetPlayer()))
        {
            // The owner can already be pressing W when the action starts.
            // Sample on that edge and send again once the server claim arrives.
            if (m_MTZS_LocalHandle)
                MTZS_SendControls(m_MTZS_LocalHandle, true);
            else if (sled)
                MTZS_SendControls(sled, m_MTZS_Pushing);
            MTZS_UpdateCaptureFire(sled);
        }
        if (sled)
            MTZS_UpdatePose(sled, pDt);
    }

    protected MT_ZedSledCapture MTZS_GetGrippedCapture(MT_ZedSled sled)
    {
        if (!sled || sled != m_MTZS_Sled || !m_MTZS_Pushing || m_MTZS_LetGo || GetParent() != sled || sled.MTZS_GetPusher() != this)
            return null;
        return MT_ZedSledCapture.Cast(sled);
    }

    protected void MTZS_UpdateCaptureFire(MT_ZedSled sled)
    {
        MT_ZedSledCapture capture = MTZS_GetGrippedCapture(sled);
        if (!capture || GetGame().GetUIManager().GetMenu())
        {
            m_MTZS_CaptureFireArmed = false;
            m_MTZS_CaptureFirePending = false;
            return;
        }
        UAInput key = GetUApi().GetInputByName("UAMTZedSledCaptureFire");
        if (!key)
            return;
        bool pressed = key.LocalPress();
        if (m_MTZS_CaptureFireArmed && pressed)
            m_MTZS_CaptureFirePending = true;
        // Require a neutral sample after grabbing. Repeating a held key or
        // arriving at the handle with R already down cannot produce a shot.
        m_MTZS_CaptureFireArmed = !pressed && key.LocalValue() < 0.5;
        if (!m_MTZS_CaptureFirePending)
            return;
        if (GetGame().IsServer())
        {
            capture.MTZS_TryFireFromGrip(this);
        }
        else
        {
            // Movement may already occupy this tick's input slot.
            if (!ScriptInputUserData.CanStoreInputUserData())
                return;
            ScriptInputUserData input = new ScriptInputUserData;
            input.Write(MTZS_CAPTURE_FIRE_INPUT);
            input.Write(capture);
            input.Send();
        }
        m_MTZS_CaptureFirePending = false;
    }

    protected void MTZS_SendControls(MT_ZedSled sled, bool pushing)
    {
        int drive, steer;
        bool brake, sprint, platform;
        if (MT_PushKeyDown(UAMoveRight))
            steer++;
        if (MT_PushKeyDown(UAMoveLeft))
            steer--;
        if (pushing)
        {
            bool reverse = MT_PushKeyDown(UAMoveBack);
            if (MT_PushKeyDown(UAMoveForward))
                drive++;
            if (reverse)
                drive--;
            // The last field on the existing movement packet is the held Space
            // input. The authoritative sled chooses the winch or the rear skis.
            platform = MT_PushKeyDown(UAGetOver);
            MT_ZedSledCapture capture = MT_ZedSledCapture.Cast(sled);
            bool winchSpace = capture && capture.MTZS_WinchOwnsSpace();
            if (!platform)
                m_MTZS_WinchSpaceConsumed = false;
            else if (winchSpace)
                m_MTZS_WinchSpaceConsumed = true;
            if (winchSpace || m_MTZS_WinchSpaceConsumed)
            {
                m_MTZS_HopPressed = 0;
                m_MTZS_HopReleased = 0;
                m_MTZS_HopKeyDown = false;
            }
            else
            {
                // Normal F dismount still steps down even if Space stays held.
                if (m_MTZS_LetGo) platform = false;
                MTZS_PreviewHopEdge(sled, platform);
            }
            if (platform && reverse)
                drive = -1;
            // Send held Shift through the hop so a hitched infected can
            // sprint as soon as both boots land. S keeps brake priority.
            sprint = !reverse && (drive > 0 || platform) && MT_PushKeyDown(UATurbo);
        }
        else
        {
            brake = MT_PushKeyDown(UAMoveBack);
            sprint = !brake && MT_PushKeyDown(UATurbo);
        }
        float now = GetGame().GetTickTime();
        if (now < m_MTZS_NextInput && drive == m_MTZS_LastDrive && steer == m_MTZS_LastSteer && sprint == m_MTZS_LastSprint && platform == m_MTZS_LastPlatform && brake == m_MTZS_LastBrake)
            return;
        if (GetGame().IsServer())
        {
            if (pushing)
                sled.MTZS_SetPushInput(this, drive, steer, sprint, platform);
            else
                sled.MTZS_Steer(this, steer, brake, sprint);
        }
        else
        {
            if (!ScriptInputUserData.CanStoreInputUserData())
                return;
            ScriptInputUserData input = new ScriptInputUserData;
            if (pushing)
            {
                input.Write(MTZS_PUSH_INPUT);
                input.Write(sled);
                input.Write(drive);
                input.Write(steer);
                input.Write(sprint);
                input.Write(platform);
            }
            else
            {
                input.Write(MTZS_RIDE_INPUT);
                input.Write(sled);
                input.Write(steer);
                input.Write(brake);
                input.Write(sprint);
            }
            input.Send();
        }
        m_MTZS_NextInput = now + 0.35;
        m_MTZS_LastDrive = drive;
        m_MTZS_LastSteer = steer;
        m_MTZS_LastSprint = sprint;
        m_MTZS_LastPlatform = platform;
        m_MTZS_LastBrake = brake;
    }

    override bool OnInputUserDataProcess(int userDataType, ParamsReadContext ctx)
    {
        if (userDataType != MTZS_RIDE_INPUT && userDataType != MTZS_PUSH_INPUT && userDataType != MTZS_CAPTURE_FIRE_INPUT)
            return super.OnInputUserDataProcess(userDataType, ctx);
        MT_ZedSled sled;
        if (!ctx.Read(sled) || !sled || !GetGame().IsServer() || sled != m_MTZS_Sled)
            return true;
        if (userDataType == MTZS_CAPTURE_FIRE_INPUT)
        {
            MT_ZedSledCapture capture = MTZS_GetGrippedCapture(sled);
            if (capture)
                capture.MTZS_TryFireFromGrip(this);
            return true;
        }
        int steer;
        bool sprint = false;
        if (userDataType == MTZS_PUSH_INPUT)
        {
            int drive;
            bool platform;
            if (m_MTZS_Pushing && sled.MTZS_GetPusher() == this && ctx.Read(drive) && ctx.Read(steer) && ctx.Read(sprint) && ctx.Read(platform))
                sled.MTZS_SetPushInput(this, drive, steer, sprint, platform);
        }
        else
        {
            bool brake;
            if (!m_MTZS_Pushing && sled.MTZS_GetRider() == this && ctx.Read(steer) && ctx.Read(brake))
            {
                // Older chair packets end after brake and request a walking tow.
                ctx.Read(sprint);
                sled.MTZS_Steer(this, steer, brake, sprint);
            }
        }
        return true;
    }

    protected void MTZS_LeaveSled()
    {
        if (m_MTZS_Sled && GetGame().IsServer())
        {
            if (m_MTZS_Pushing)
                m_MTZS_Sled.MTZS_StopPush(this);
            else
                m_MTZS_Sled.MTZS_Dismount(this);
        }
    }

    override void OnDisconnect()
    {
        MTZS_LeaveSled();
        super.OnDisconnect();
    }

    override void EEKilled(Object killer)
    {
        MTZS_LeaveSled();
        super.EEKilled(killer);
    }
};
