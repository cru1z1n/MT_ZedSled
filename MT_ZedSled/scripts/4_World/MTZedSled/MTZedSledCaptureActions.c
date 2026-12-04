class MTZS_CaptureInteract : ActionInteractBase
{
    void MTZS_CaptureInteract()
    {
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
    }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINotPresent();
        m_ConditionTarget = new CCTObject(2.1);
    }
};

class MTZS_CaptureOperatorData : ActionData
{
    MT_ZedSledCapture m_MTZS_Station;
    vector m_MTZS_StandingPosition;

    bool MTZS_PrepareStation()
    {
        if (!m_Target)
            return false;
        MT_ZedSledCapture sled = MT_ZedSledCapture.Cast(m_Target.GetObject());
        if (!sled || !sled.MTZS_TryCaptureOperatorPose(m_Player, m_MTZS_StandingPosition))
            return false;
        m_MTZS_Station = sled;
        return true;
    }

    void MTZS_AlignAtStation()
    {
        if (!m_Callback)
            return;
        if (!m_MTZS_Station)
        {
            m_Callback.Interrupt();
            return;
        }
        vector direction = m_MTZS_Station.GetDirection();
        direction[1] = 0;
        m_Callback.SetAligning(m_MTZS_StandingPosition, direction.Normalized());
    }
};

class ActionMTZS_FireCapture : MTZS_CaptureInteract
{
    void ActionMTZS_FireCapture()
    {
        m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
        m_Text = "Fire capture harpoon";
    }

    override void CreateConditionComponents()
    {
        super.CreateConditionComponents();
        // CCTObject measures to the sled origin; CanFireCapture checks the rear controls.
        m_ConditionTarget = new CCTObject(3.0);
    }

    override ActionData CreateActionData()
    {
        return new MTZS_CaptureOperatorData();
    }

    protected void MTZS_BeginFire(ActionData action_data)
    {
        MT_ZedSledCapture sled = MT_ZedSledCapture.Cast(action_data.m_Target.GetObject());
        if (sled) sled.MTZS_BeginFireVisual();
    }

    override void OnStartClient(ActionData action_data)
    {
        super.OnStartClient(action_data);
        MTZS_BeginFire(action_data);
    }

    override void OnStartServer(ActionData action_data)
    {
        super.OnStartServer(action_data);
        MTZS_BeginFire(action_data);
    }

    override protected void CreateAndSetupActionCallback(ActionData action_data)
    {
        MTZS_CaptureOperatorData pose = MTZS_CaptureOperatorData.Cast(action_data);
        ActionBaseCB callback;
        if (pose.MTZS_PrepareStation())
        {
            Class.CastTo(callback, action_data.m_Player.StartCommand_Action(47322, GetCallbackClassTypename(), DayZPlayerConstants.STANCEMASK_ERECT));
        }
        if (!callback)
        {
            super.CreateAndSetupActionCallback(action_data);
            return;
        }
        callback.SetActionData(action_data);
        callback.InitActionComponent();
        action_data.m_Callback = callback;
        pose.MTZS_AlignAtStation();
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target)
            return false;
        MT_ZedSledCapture sled = MT_ZedSledCapture.Cast(target.GetObject());
        return sled && sled.MTZS_CanFireCapture(player);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        // Both the authored pull and the stock in-place interaction emit ActionExec.
        MT_ZedSledCapture sled = MT_ZedSledCapture.Cast(action_data.m_Target.GetObject());
        if (sled) sled.MTZS_FireCapture(action_data.m_Player);
    }
};

class ActionMTZS_ReleaseCapture : MTZS_CaptureInteract
{
    void ActionMTZS_ReleaseCapture()
    {
        m_Text = "Release capture line";
    }

    override void OnActionInfoUpdate(PlayerBase player, ActionTarget target, ItemBase item)
    {
        m_Text = "Release capture line";
        if (!target) return;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        if (sled && sled.MTZS_IsSpringLatchClosed()) m_Text = "Open tow latch";
        else if (sled && sled.MTZS_IsParkingBrakeSet()) m_Text = "Release parked tow";
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target)
            return false;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        return sled && sled.MTZS_CanReleaseCapture(player);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        if (!action_data.m_Target)
            return;
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (sled)
            sled.MTZS_ReleaseCapture(action_data.m_Player);
    }
};
