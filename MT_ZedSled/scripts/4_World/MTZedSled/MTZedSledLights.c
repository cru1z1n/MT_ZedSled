class ActionMTZS_ChristmasLights : ActionInteractBase
{
    void ActionMTZS_ChristmasLights()
    {
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
        m_Text = "Switch Christmas lights on";
    }

    override void OnActionInfoUpdate(PlayerBase player, ActionTarget target, ItemBase item)
    {
        m_Text = "Switch Christmas lights on";
        if (!target) return;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        if (sled && sled.MTZS_ChristmasLightsOn()) m_Text = "Switch Christmas lights off";
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target) return false;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        return sled && sled.MTZS_CanReachChristmasSwitch(player);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        if (!action_data.m_Target) return;
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (sled) sled.MTZS_SwitchChristmasLights(action_data.m_Player);
    }
};

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(ActionMTZS_ChristmasLights);
    }
};

modded class MT_ZedSled
{
    // EntityAI already persists the variable mask. Old sleds have this bit clear.
    protected static const int MTZS_CHAIR_LIGHT_SWITCH = 131072;
    protected bool m_MTZS_ChristmasLit;
    protected CarBattery m_MTZS_LightBattery;
    protected float m_MTZS_ChargeTime, m_MTZS_LightRate, m_MTZS_LightRestoreLimit;
    protected EntityAI m_MTZS_ChristmasVisual;
    protected ScriptedLightBase m_MTZS_ChristmasGlow;
    protected int m_MTZS_ChristmasMaterialState = -1;

    void MT_ZedSled()
    {
        RegisterNetSyncVariableBool("m_MTZS_ChristmasLit");
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_ChristmasLights);
    }

    bool MTZS_ChristmasLightsOn() { return m_MTZS_ChristmasLit; }
    EntityAI MTZS_GetChristmasStrandVisual() { return m_MTZS_ChristmasVisual; }
    ScriptedLightBase MTZS_GetChristmasGlow() { return m_MTZS_ChristmasGlow; }

    bool MTZS_CanReachChristmasSwitch(PlayerBase player)
    {
        if (!player || !player.IsAlive() || player.IsUnconscious() || player.GetParent()) return false;
        if (IsRuined() || IsSetForDeletion() || GetHierarchyParent() || m_MTZS_Pushing || m_MTZS_Occupied || Math.AbsFloat(m_MTZS_Speed) > 0.06) return false;
        EntityAI strand = FindAttachmentBySlotName("Lights");
        return strand && !strand.IsRuined() && vector.DistanceSq(player.GetPosition(),GetPosition()) <= 3.24;
    }

    bool MTZS_SwitchChristmasLights(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanReachChristmasSwitch(player)) return false;
        bool requested = !m_MTZS_ChristmasLit;
        MTZS_SetChairLights(requested);
        if (requested && !m_MTZS_ChristmasLit) player.MessageImportant("The chair lights need a charged, working car battery.");
        return requested == m_MTZS_ChristmasLit;
    }

    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        if (slotId == InventorySlots.GetSlotIdFromString("Lights"))
        {
            XmasLights strand = XmasLights.Cast(attachment);
            if (!strand || !strand.GetCompEM() || strand.GetCompEM().IsPlugged()) return false;
        }
        if (slotId == InventorySlots.GetSlotIdFromString("CarBattery") && !CarBattery.Cast(attachment)) return false;
        return super.CanReceiveAttachment(attachment,slotId);
    }

    protected void MTZS_ChairLightTick()
    {
        MTZS_SetChairLights(m_MTZS_ChristmasLit);
    }

    protected void MTZS_SetChairLights(bool requested, EntityAI removing = null)
    {
        // Debit the previous battery up to the switch, detach, save or power tick.
        float now = GetGame().GetTickTime();
        if (m_MTZS_ChristmasLit && m_MTZS_LightBattery)
        {
            ComponentEnergyManager previous = m_MTZS_LightBattery.GetCompEM();
            if (previous)
            {
                float owed = Math.Max(0,now - m_MTZS_ChargeTime) * m_MTZS_LightRate;
                float debit = Math.Min(previous.GetEnergy(),owed);
                if (debit > 0) previous.ConsumeEnergy(debit);
            }
        }
        m_MTZS_ChargeTime = now;
        CarBattery battery = CarBattery.Cast(FindAttachmentBySlotName("CarBattery"));
        XmasLights strand = XmasLights.Cast(FindAttachmentBySlotName("Lights"));
        bool powered = requested && !IsRuined() && !IsSetForDeletion() && battery && battery != removing && !battery.IsRuined() && battery.GetCompEM() && battery.GetCompEM().GetEnergy() > 0;
        powered = powered && strand && strand != removing && !strand.IsRuined() && strand.GetCompEM() && !strand.GetCompEM().IsPlugged();
        if (powered)
        {
            m_MTZS_LightBattery = battery;
            m_MTZS_LightRate = strand.GetCompEM().GetEnergyUsage();
            if (!IsVariableSet(MTZS_CHAIR_LIGHT_SWITCH)) SetVariableMask(MTZS_CHAIR_LIGHT_SWITCH);
        }
        else
        {
            m_MTZS_LightBattery = null;
            if (IsVariableSet(MTZS_CHAIR_LIGHT_SWITCH)) RemoveItemVariable(MTZS_CHAIR_LIGHT_SWITCH);
        }
        if (m_MTZS_ChristmasLit == powered) return;
        m_MTZS_ChristmasLit = powered;
        if (powered) GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_ChairLightTick,1000,true);
        else GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_ChairLightTick);
        SetSynchDirty();
        MTZS_RenderChairLights();
    }

    override void OnStoreSave(ParamsWriteContext ctx)
    {
        if (GetGame().IsServer() && m_MTZS_ChristmasLit) MTZS_ChairLightTick();
        super.OnStoreSave(ctx);
    }

    override void AfterStoreLoad()
    {
        super.AfterStoreLoad();
        if (GetGame().IsServer() && IsVariableSet(MTZS_CHAIR_LIGHT_SWITCH))
        {
            m_MTZS_LightRestoreLimit = GetGame().GetTickTime() + 2;
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_RestoreChairLights,1,false);
        }
    }

    protected void MTZS_RestoreChairLights()
    {
        if (!IsVariableSet(MTZS_CHAIR_LIGHT_SWITCH) || m_MTZS_ChristmasLit || IsSetForDeletion()) return;
        // A restored parent can appear before either inventory attachment.
        if (GetGame().GetTickTime() < m_MTZS_LightRestoreLimit && (!FindAttachmentBySlotName("CarBattery") || !FindAttachmentBySlotName("Lights")))
        {
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(MTZS_RestoreChairLights,100,false);
            return;
        }
        MTZS_SetChairLights(true);
    }

    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item,slot_name);
        if (slot_name != "Lights" && slot_name != "CarBattery") return;
        if (GetGame().IsServer() && m_MTZS_ChristmasLit) MTZS_ChairLightTick();
        if (slot_name == "Lights") MTZS_RenderChairLights(1);
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item,slot_name);
        if (slot_name != "Lights" && slot_name != "CarBattery") return;
        if (GetGame().IsServer() && (m_MTZS_ChristmasLit || IsVariableSet(MTZS_CHAIR_LIGHT_SWITCH))) MTZS_SetChairLights(false,item);
        if (slot_name == "Lights") MTZS_RenderChairLights(0);
    }

    override void OnAttachmentRuined(EntityAI attachment)
    {
        super.OnAttachmentRuined(attachment);
        if (GetGame().IsServer() && m_MTZS_ChristmasLit) MTZS_ChairLightTick();
    }

    override void EEHealthLevelChanged(int oldLevel, int newLevel, string zone)
    {
        super.EEHealthLevelChanged(oldLevel,newLevel,zone);
        if (GetGame().IsServer() && IsRuined() && m_MTZS_ChristmasLit) MTZS_SetChairLights(false);
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        MTZS_RenderChairLights();
    }

    protected void MTZS_RenderChairLights(int fitted = -1)
    {
        if (GetGame().IsDedicatedServer() || IsSetForDeletion()) return;
        if (fitted < 0)
        {
            fitted = 0;
            if (FindAttachmentBySlotName("Lights")) fitted = 1;
        }
        if (!fitted)
        {
            MTZS_ClearChairLights();
            return;
        }
        if (!m_MTZS_ChristmasVisual)
        {
            EntityAI visual = EntityAI.Cast(GetGame().CreateObjectEx("MT_ZedSledChristmasStrandVisual",GetPosition(),ECE_LOCAL | ECE_NOSURFACEALIGN | ECE_NOLIFETIME));
            if (!visual) return;
            // The stock ScriptedLightBase attachment path takes a local transform
            // before AddChild. Use the mesh's corrected mount as its local origin.
            vector mount = MTZS_GetVisualMount(visual);
            visual.SetOrientation(vector.Zero);
            visual.SetPosition(vector.Zero - mount);
            if (!AddChild(visual,-1))
            {
                GetGame().ObjectDelete(visual);
                return;
            }
            Update();
            m_MTZS_ChristmasVisual = visual;
            m_MTZS_ChristmasMaterialState = -1;
        }
        int state = 0;
        if (m_MTZS_ChristmasLit) state = 1;
        if (m_MTZS_ChristmasMaterialState != state)
        {
            string suffix = "_off.rvmat";
            if (state) suffix = "_on.rvmat";
            MTZS_SetChairBulbMaterial("xlights_glass_r","red",suffix);
            MTZS_SetChairBulbMaterial("xlights_glass_g","green",suffix);
            MTZS_SetChairBulbMaterial("xlights_glass_b","blue",suffix);
            MTZS_SetChairBulbMaterial("xlights_glass_y","yellow",suffix);
            m_MTZS_ChristmasMaterialState = state;
        }
        if (state && !m_MTZS_ChristmasGlow)
        {
            m_MTZS_ChristmasGlow = ScriptedLightBase.CreateLight(MT_TrolleyChristmasGlow,GetPosition());
            if (m_MTZS_ChristmasGlow) m_MTZS_ChristmasGlow.AttachOnObject(this,"0 0.78 -0.40");
        }
        else if (!state && m_MTZS_ChristmasGlow)
        {
            m_MTZS_ChristmasGlow.Destroy();
            m_MTZS_ChristmasGlow = null;
        }
    }

    protected void MTZS_SetChairBulbMaterial(string selection, string color, string suffix)
    {
        int index = m_MTZS_ChristmasVisual.GetHiddenSelectionIndex(selection);
        if (index >= 0) m_MTZS_ChristmasVisual.SetObjectMaterial(index,"AMTMods\\MT_ShoppingTrolley\\data\\holiday_" + color + suffix);
    }

    protected void MTZS_ClearChairLights()
    {
        if (m_MTZS_ChristmasGlow)
        {
            m_MTZS_ChristmasGlow.Destroy();
            m_MTZS_ChristmasGlow = null;
        }
        if (m_MTZS_ChristmasVisual)
        {
            if (m_MTZS_ChristmasVisual.GetParent() == this) RemoveChild(m_MTZS_ChristmasVisual,false);
            GetGame().ObjectDelete(m_MTZS_ChristmasVisual);
            m_MTZS_ChristmasVisual = null;
        }
        m_MTZS_ChristmasMaterialState = -1;
    }

    override void EEDelete(EntityAI parent)
    {
        if (GetGame())
        {
            if (GetGame().IsServer())
            {
                GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(MTZS_RestoreChairLights);
                if (m_MTZS_ChristmasLit) MTZS_SetChairLights(false);
            }
            MTZS_ClearChairLights();
        }
        super.EEDelete(parent);
    }
};
