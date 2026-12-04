class ActionMTZS_FrontFlashlight : ActionInteractBase
{
    void ActionMTZS_FrontFlashlight()
    {
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
        m_Text = "Switch front flashlight on";
    }

    override void OnActionInfoUpdate(PlayerBase player, ActionTarget target, ItemBase item)
    {
        m_Text = "Switch front flashlight on";
        if (!target) return;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        if (sled && sled.MTZS_FrontFlashlightOn()) m_Text = "Switch front flashlight off";
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target) return false;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        return sled && sled.MTZS_CanSwitchFrontFlashlight(player);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        if (!action_data.m_Target) return;
        MT_ZedSled sled = MT_ZedSled.Cast(action_data.m_Target.GetObject());
        if (sled) sled.MTZS_SwitchFrontFlashlight(action_data.m_Player);
    }
};

class ActionMTZS_FitCarBattery : ActionAttach
{
    void ActionMTZS_FitCarBattery()
    {
        m_Text = "Fit car battery to sled";
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target || !CarBattery.Cast(item) || player.GetItemInHands() != item) return false;
        MT_ZedSled sled = MT_ZedSled.Cast(target.GetObject());
        if (target.IsProxy()) sled = MT_ZedSled.Cast(target.GetParent());
        return sled && sled.GetInventory().CanAddAttachmentEx(item,CarBattery.SLOT_ID);
    }
};

modded class CarBattery
{
    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_FitCarBattery);
    }
};

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(ActionMTZS_FrontFlashlight);
        actions.Insert(ActionMTZS_FitCarBattery);
    }
};

modded class MT_ZedSled
{
    static const string FRONT_FLASHLIGHT_SLOT = "MT_ZedSledFrontLight";

    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_FrontFlashlight);
    }

    protected int MTZS_MinimumGearStage(int slotId)
    {
        switch (InventorySlots.GetSlotName(slotId))
        {
            case "GasCanister": return 4;
            case FRONT_FLASHLIGHT_SLOT:
            case "MT_ZedSledDrybag":
            case "MT_ZedSledToolCase":
            case "MT_ZedSledSpareGas":
            case "MT_ZedSledBait":
            case "MT_ZedSledBaitPole":
            case "CarBattery":
            case "Lights": return 2;
        }
        return 0;
    }

    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        string slot = InventorySlots.GetSlotName(slotId);
        if (slot == "MT_ZedSledBait" && !MTZS_HasBaitPole()) return false;
        if (slot == "MT_ZedSledBaitPole" && MTZS_HasBuiltInPole()) return false;
        return MTZS_GetBuildStage() >= MTZS_MinimumGearStage(slotId) && super.CanReceiveAttachment(attachment,slotId);
    }

    override bool CanDisplayAttachmentSlot(int slot_id)
    {
        string slot = InventorySlots.GetSlotName(slot_id);
        if (slot == "MT_ZedSledBait" && !MTZS_HasBaitPole() && !GetInventory().FindAttachment(slot_id)) return false;
        if (slot == "MT_ZedSledBaitPole" && MTZS_HasBuiltInPole()) return false;
        return MTZS_GetBuildStage() >= MTZS_MinimumGearStage(slot_id) && super.CanDisplayAttachmentSlot(slot_id);
    }

    Flashlight MTZS_GetFrontFlashlight()
    {
        return Flashlight.Cast(FindAttachmentBySlotName(FRONT_FLASHLIGHT_SLOT));
    }

    bool MTZS_FrontFlashlightOn()
    {
        Flashlight lamp = MTZS_GetFrontFlashlight();
        return lamp && lamp.GetCompEM() && lamp.GetCompEM().IsSwitchedOn();
    }

    bool MTZS_CanSwitchFrontFlashlight(PlayerBase player)
    {
        if (!MTZS_CanInteract(player) || Math.AbsFloat(m_MTZS_Speed) > 0.06 || vector.DistanceSq(player.GetPosition(),GetPosition()) > 3.24)
            return false;
        Flashlight lamp = MTZS_GetFrontFlashlight();
        return lamp && !lamp.IsRuined() && lamp.GetCompEM();
    }

    bool MTZS_SwitchFrontFlashlight(PlayerBase player)
    {
        if (!GetGame().IsServer() || !MTZS_CanSwitchFrontFlashlight(player)) return false;
        ComponentEnergyManager power = MTZS_GetFrontFlashlight().GetCompEM();
        if (power.IsSwitchedOn())
        {
            power.SwitchOff();
            return true;
        }
        if (!power.CanWork())
        {
            player.MessageImportant("The front flashlight needs a working 9V battery.");
            return false;
        }
        power.SwitchOn();
        return power.IsSwitchedOn();
    }

    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item,slot_name);
        if (slot_name != FRONT_FLASHLIGHT_SLOT) return;
        Flashlight lamp = Flashlight.Cast(item);
        if (lamp) lamp.MTZS_MountFlashlightBeam(this);
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item,slot_name);
        if (slot_name != FRONT_FLASHLIGHT_SLOT) return;
        Flashlight lamp = Flashlight.Cast(item);
        if (!lamp) return;
        lamp.MTZS_MountFlashlightBeam(null);
        if (GetGame().IsServer() && lamp.GetCompEM()) lamp.GetCompEM().SwitchOff();
    }
};

modded class Flashlight
{
    override void OnWorkStart()
    {
        super.OnWorkStart();
        MT_ZedSled sled = MT_ZedSled.Cast(GetHierarchyParent());
        if (sled && sled.MTZS_GetFrontFlashlight() == this) MTZS_MountFlashlightBeam(sled);
    }

    void MTZS_MountFlashlightBeam(MT_ZedSled sled)
    {
        if (!m_Light) return;
        if (!sled)
        {
            if (m_Light.GetAttachmentParent() != this) m_Light.AttachOnMemoryPoint(this,"beamStart","beamEnd");
            return;
        }
        if (m_Light.GetAttachmentParent() == sled) return;
        if (!sled.MemoryPointExists("sled_headlight_start") || !sled.MemoryPointExists("sled_headlight_end")) return;
        m_Light.AttachOnMemoryPoint(sled,"sled_headlight_start","sled_headlight_end");
    }
};
