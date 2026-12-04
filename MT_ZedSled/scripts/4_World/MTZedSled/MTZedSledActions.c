class MTZS_RideData : ActionData
{
    bool m_MTZS_ReleasedInteract;
    bool m_MTZS_ExitPending;
};

class MTZS_PushData : MT_TrolleyPushData
{
    bool MTZS_ReadyToRelease(PlayerBase player, MT_ZedSled sled)
    {
        bool down, held;
        player.MT_ReadHandleInteract(down, held);
        MT_UpdateHandleInput(down, held);
        if (!m_MT_ReleaseRequested)
            return false;
        return player.MTZS_RequestHandleRelease(sled);
    }
};

modded class ActionManagerClient
{
    override void EndActionInput()
    {
        MTZS_PushData push = MTZS_PushData.Cast(m_CurrentActionData);
        if (push && push.m_Target)
        {
            MT_ZedSled sled = MT_ZedSled.Cast(push.m_Target.GetObject());
            if (!push.MTZS_ReadyToRelease(m_Player, sled))
                return;
        }
        MTZS_RideData ride = MTZS_RideData.Cast(m_CurrentActionData);
        if (ride)
            return;
        super.EndActionInput();
    }
};

class MTZS_ContinuousAction : ActionContinuousBase
{
    void MTZS_ContinuousAction()
    {
        m_CallbackClass = ActionMT_PushShoppingTrolleyCB;
        m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT;
        m_FullBody = true;
    }

    override typename GetInputType()
    {
        return ContinuousInteractActionInput;
    }

    override bool IsCameraLockOnPerform()
    {
        return false;
    }

    override bool IsLockTargetOnUse()
    {
        return false;
    }

    override bool HasAlternativeInterrupt()
    {
        return true;
    }

    override void OnEndInput(ActionData action_data)
    {
        super.OnEndInput(action_data);
        if (action_data.m_State == UA_FINISHED)
            action_data.m_State = UA_CANCEL;
    }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINotPresent();
        m_ConditionTarget = new CCTObject(2.1);
    }

    protected bool MTZS_CanContinue(MT_ZedSled sled, PlayerBase player)
    {
        return sled && !sled.IsRuined() && !sled.IsSetForDeletion() && player && player.IsAlive() && !player.IsUnconscious() && !player.GetItemInHands();
    }
};

class ActionMTZS_Push : MTZS_ContinuousAction
{
    static const int MTZS_PUSH_COMMAND = 47320;

    void ActionMTZS_Push()
    {
        m_CommandUID = MTZS_PUSH_COMMAND;
        m_Text = "Grip sled handles";
    }

    override ActionData CreateActionData()
    {
        return new MTZS_PushData();
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target)
            return false;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        return sled && sled.MTZS_CanPush(player);
    }

    override bool ActionConditionContinue(ActionData action_data)
    {
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        return MTZS_CanContinue(sled, action_data.m_Player) && (!GetGame().IsServer() || sled.MTZS_GetPusher() == action_data.m_Player);
    }

    override void OnStartServer(ActionData action_data)
    {
        super.OnStartServer(action_data);
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (!sled || !sled.MTZS_StartPush(action_data.m_Player))
            action_data.m_Player.GetActionManager().Interrupt();
    }

    override void OnStartClient(ActionData action_data)
    {
        super.OnStartClient(action_data);
        action_data.m_Player.MTZS_SetLocalHandleAction(MT_ZedSled.Cast(action_data.m_Target.GetObject()));
    }

    override void OnUpdate(ActionData action_data)
    {
        super.OnUpdate(action_data);
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        PlayerBase player = action_data.m_Player;
        if (!sled || !player)
            return;
        if (action_data.m_Callback && (action_data.m_State == UA_INITIALIZE || action_data.m_State == UA_PROCESSING))
        {
            if (sled.MTZS_GetPusher() == player)
                player.MTZS_AttachPush(sled);
            if (player.GetParent() == sled)
                action_data.m_Callback.ResetAligning();
            else
            {
                vector heading = sled.GetDirection();
                heading[1] = 0;
                action_data.m_Callback.SetAligning(sled.MTZS_GetPushOrigin(), heading.Normalized());
            }
        }
        if (GetGame().IsDedicatedServer() || player != PlayerBase.Cast(GetGame().GetPlayer()))
            return;
        MTZS_PushData push = MTZS_PushData.Cast(action_data);
        if (push && push.MTZS_ReadyToRelease(player, sled))
            player.GetActionManager().EndActionInput();
    }

    override void OnEndServer(ActionData action_data)
    {
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (sled && sled.MTZS_GetPusher() == action_data.m_Player)
            sled.MTZS_StopPush(action_data.m_Player);
        super.OnEndServer(action_data);
    }

    override void OnEndClient(ActionData action_data)
    {
        action_data.m_Player.MTZS_SetLocalHandleAction(null);
        super.OnEndClient(action_data);
    }
};

class ActionMTZS_Board : MTZS_ContinuousAction
{
    static const int MTZS_CHAIR_COMMAND = 47321;

    void ActionMTZS_Board()
    {
        m_CommandUID = MTZS_CHAIR_COMMAND;
        m_Text = "Sit in sled chair";
    }

    override ActionData CreateActionData()
    {
        return new MTZS_RideData();
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target)
            return false;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        return sled && sled.MTZS_CanBoard(player);
    }

    override bool ActionConditionContinue(ActionData action_data)
    {
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        return MTZS_CanContinue(sled, action_data.m_Player) && (!GetGame().IsServer() || sled.MTZS_GetRider() == action_data.m_Player);
    }

    override void OnStartServer(ActionData action_data)
    {
        super.OnStartServer(action_data);
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (!sled || !sled.MTZS_Board(action_data.m_Player))
            action_data.m_Player.GetActionManager().Interrupt();
    }

    override void OnUpdate(ActionData action_data)
    {
        super.OnUpdate(action_data);
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        PlayerBase rider = action_data.m_Player;
        if (!action_data.m_Callback || !sled || sled.MTZS_GetRider() != rider)
            return;
        if (action_data.m_State == UA_INITIALIZE || action_data.m_State == UA_PROCESSING)
        {
            rider.MTZS_Attach(sled);
            action_data.m_Callback.ResetAligning();
        }
        if (action_data.m_State != UA_PROCESSING || GetGame().IsDedicatedServer() || rider != PlayerBase.Cast(GetGame().GetPlayer()))
            return;

        MTZS_RideData ride = MTZS_RideData.Cast(action_data);
        bool down, held;
        rider.MT_ReadHandleInteract(down, held);
        if (!down)
            ride.m_MTZS_ReleasedInteract = true;
        else if (ride.m_MTZS_ReleasedInteract)
        {
            ride.m_MTZS_ReleasedInteract = false;
            ride.m_MTZS_ExitPending = true;
        }
        if (ride.m_MTZS_ExitPending && rider.MTZS_SendSeatExit(sled))
            ride.m_MTZS_ExitPending = false;
    }

    override void OnEndServer(ActionData action_data)
    {
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (sled && sled.MTZS_GetRider() == action_data.m_Player)
            sled.MTZS_Dismount(action_data.m_Player);
        super.OnEndServer(action_data);
    }
};

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(ActionMTZS_Push);
        actions.Insert(ActionMTZS_Board);
        actions.Insert(ActionMTZS_FireCapture);
        actions.Insert(ActionMTZS_ReleaseCapture);
    }
};
