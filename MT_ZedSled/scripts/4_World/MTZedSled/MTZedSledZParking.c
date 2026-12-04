modded class MT_ZedSledCapture
{
    protected Object m_MTZS_ParkingShoe;
    protected vector m_MTZS_BrakeMount;
    protected vector m_MTZS_BrakePivot = "0.310 0.115 -0.425";
    protected float m_MTZS_BrakeTravel, m_MTZS_BrakeApplied = -1;

    float MTZS_GetParkingBrakePhase() { return m_MTZS_BrakeTravel; }
    Object MTZS_GetParkingBrakeVisual() { return m_MTZS_ParkingShoe; }

    override protected bool MTZS_MountedArtNeedsFrames()
    {
        if (MTZS_GetBuildStage() >= 4 && (m_MTZS_BrakeTravel > 0 && !m_MTZS_ParkingBrake || m_MTZS_BrakeTravel < 1 && m_MTZS_ParkingBrake)) return true;
        return super.MTZS_MountedArtNeedsFrames();
    }

    override protected void MTZS_UpdateMountedArt(float dt, vector chassis[4])
    {
        super.MTZS_UpdateMountedArt(dt,chassis);
        if (MTZS_GetBuildStage() < 4) return;
        float goal = 0;
        if (m_MTZS_ParkingBrake) goal = 1;
        if (!m_MTZS_ParkingShoe)
        {
            if (MemoryPointExists("sled_brake_pivot")) m_MTZS_BrakePivot = GetMemoryPointPos("sled_brake_pivot");
            m_MTZS_ParkingShoe = MTZS_NewCapturePart("MT_ZedSledParkingBrakeVisual",m_MTZS_BrakeMount);
            if (!m_MTZS_ParkingShoe) return;
            m_MTZS_BrakeTravel = goal;
        }
        m_MTZS_BrakeTravel = MTZS_Approach(m_MTZS_BrakeTravel,goal,dt / 0.28);
        if (m_MTZS_BrakeTravel == m_MTZS_BrakeApplied && m_MTZS_ParkingShoe.GetParent() == this) return;
        float eased = m_MTZS_BrakeTravel * m_MTZS_BrakeTravel * (3 - 2 * m_MTZS_BrakeTravel);
        MTZS_RotateCaptureProp(m_MTZS_ParkingShoe,m_MTZS_BrakeMount,m_MTZS_BrakePivot,-60 * Math.DEG2RAD * eased,chassis);
        m_MTZS_BrakeApplied = m_MTZS_BrakeTravel;
        m_MTZS_ChildPoseChanged = true;
    }

    override void EEDelete(EntityAI parent)
    {
        if (GetGame() && !GetGame().IsDedicatedServer())
        {
            MTZS_RemoveCapturePart(m_MTZS_ParkingShoe);
            m_MTZS_ParkingShoe = null;
        }
        super.EEDelete(parent);
    }
};

modded class PlayerBase
{
    static const int MTZS_SEAT_EXIT_INPUT = 7804264;
    protected MT_ZedSled m_MTZS_ParkingSeat;
    protected bool m_MTZS_ParkHintShown;
    protected float m_MTZS_ParkHintEligibleSince;
    protected MT_ZedSled m_MTZS_ActionHintSled;
    protected bool m_MTZS_ActionHintLatch, m_MTZS_ActionHintSawLatch;
    protected float m_MTZS_ActionHintUntil;

    string MTZS_HintBinding(string inputName, string fallbackLabel)
    {
        UAInput action = GetUApi().GetInputByName(inputName);
        if (!action) return fallbackLabel;

        int selectedAlternative = action.AlternativeIndex();
        int device = EInputDeviceType.MOUSE_AND_KEYBOARD;
        if (GetGame().GetInput().GetCurrentInputDevice() == EInputDeviceType.CONTROLLER)
            device = EInputDeviceType.CONTROLLER;
        map<int,ref TStringArray> alternatives = InputUtils.GetComboButtonNamesFromInput(inputName,device);
        if (selectedAlternative >= 0 && selectedAlternative < action.AlternativeCount())
            action.SelectAlternative(selectedAlternative);
        if (!alternatives || alternatives.Count() == 0) return fallbackLabel;

        TStringArray buttons = alternatives.GetElement(0);
        string binding;
        foreach (string button : buttons)
        {
            if (button == "") continue;
            if (binding != "") binding += " + ";
            binding += button;
        }
        if (binding == "") return fallbackLabel;
        return binding;
    }

    void MTZS_ShowActionHint(MT_ZedSled sled, bool latch)
    {
        if (!sled || GetGame().IsDedicatedServer() || this != PlayerBase.Cast(GetGame().GetPlayer())) return;
        if (GetParent() != sled || !IsAlive() || IsUnconscious() || GetGame().GetUIManager().GetMenu()) return;
        if (latch && sled.MTZS_GetPusher() != this) return;
        if (!latch && !sled.MTZS_CanParkAndDismount(this)) return;
        m_MTZS_ActionHintSled = sled;
        m_MTZS_ActionHintLatch = latch;
        m_MTZS_ActionHintSawLatch = sled.MTZS_IsSpringLatchClosed();
        m_MTZS_ActionHintUntil = GetGame().GetTickTime() + 8.0;
    }

    MT_ZedSled MTZS_GetActionHintSled()
    {
        MT_ZedSled sled = m_MTZS_ActionHintSled;
        if (!sled) return null;
        if (GetParent() == sled && IsAlive() && !IsUnconscious() && !sled.IsSetForDeletion() && !sled.IsRuined() && !GetGame().GetUIManager().GetMenu() && GetGame().GetTickTime() < m_MTZS_ActionHintUntil)
        {
            if (!m_MTZS_ActionHintLatch && sled.MTZS_CanParkAndDismount(this)) return sled;
            if (m_MTZS_ActionHintLatch && sled.MTZS_GetPusher() == this && sled.MTZS_FeetOnGround() && Math.AbsFloat(sled.MTZS_GetSpeed()) <= 0.06)
            {
                if (sled.MTZS_IsSpringLatchClosed())
                {
                    m_MTZS_ActionHintSawLatch = true;
                    return sled;
                }
                // The owner RPC can arrive just before the new latch replicates.
                if (!m_MTZS_ActionHintSawLatch) return null;
            }
        }
        m_MTZS_ActionHintSled = null;
        return null;
    }

    bool MTZS_IsLatchActionHint()
    {
        return m_MTZS_ActionHintLatch;
    }

    override void CommandHandler(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
    {
        super.CommandHandler(pDt,pCurrentCommandID,pCurrentCommandFinished);
        if (GetGame().IsDedicatedServer() || this != PlayerBase.Cast(GetGame().GetPlayer())) return;
        if (m_MTZS_ActionHintSled) MTZS_GetActionHintSled();
        MT_ZedSled seat = MT_ZedSled.Cast(GetParent());
        if (seat && (seat.MTZS_GetRider() != this || !seat.MTZS_GetInfected())) seat = null;
        if (seat != m_MTZS_ParkingSeat)
        {
            m_MTZS_ParkingSeat = seat;
            m_MTZS_ParkHintShown = false;
            m_MTZS_ParkHintEligibleSince = 0;
        }
        if (!seat) return;
        if (GetGame().GetUIManager().GetMenu())
        {
            m_MTZS_ParkHintEligibleSince = 0;
            return;
        }
        if (!m_MTZS_ParkHintShown)
        {
            // Let the seat and tow settle before spending the one hint for this ride.
            if (!seat.MTZS_CanParkAndDismount(this)) m_MTZS_ParkHintEligibleSince = 0;
            else
            {
                float now = GetGame().GetTickTime();
                if (m_MTZS_ParkHintEligibleSince == 0) m_MTZS_ParkHintEligibleSince = now;
                if (now - m_MTZS_ParkHintEligibleSince >= 0.4)
                {
                    m_MTZS_ParkHintShown = true;
                    MTZS_ShowActionHint(seat,false);
                }
            }
        }
    }

    bool MTZS_SendSeatExit(MT_ZedSled seat)
    {
        if (!seat || GetParent() != seat || seat.MTZS_GetRider() != this) return false;
        if (GetGame().IsServer())
        {
            seat.MTZS_RequestSeatExit(this);
            return true;
        }
        if (!ScriptInputUserData.CanStoreInputUserData()) return false;
        ScriptInputUserData input = new ScriptInputUserData;
        input.Write(MTZS_SEAT_EXIT_INPUT);
        input.Write(seat);
        input.Send();
        return true;
    }

    override bool OnInputUserDataProcess(int userDataType, ParamsReadContext ctx)
    {
        if (userDataType != MTZS_SEAT_EXIT_INPUT) return super.OnInputUserDataProcess(userDataType,ctx);
        MT_ZedSled seat;
        if (GetGame().IsServer() && ctx.Read(seat) && seat) seat.MTZS_RequestSeatExit(this);
        return true;
    }
};
