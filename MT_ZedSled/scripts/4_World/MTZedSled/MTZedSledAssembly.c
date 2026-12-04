class MT_ZedSledPart : ItemBase {}
class MT_ZedSledSkis : MT_ZedSledPart {}
class MT_ZedSledPlasticChair : MT_ZedSledPart {}
class MT_ZedSledWinch : MT_ZedSledPart {}
class MT_ZedSledHarpoon : MT_ZedSledPart {}

class MT_ZedSledAssembly : MT_ZedSledCapture
{
    static const float MTZS_WELD_SECONDS = 5;
    static const int MTZS_STAGE_WITH_DETACHABLE_POLE = 5;
    protected int m_MTZS_BuildStage;
    protected bool m_MTZS_LegacyPole;

    void MT_ZedSledAssembly()
    {
        RegisterNetSyncVariableInt("m_MTZS_BuildStage",0,4);
        RegisterNetSyncVariableBool("m_MTZS_LegacyPole");
    }

    override int MTZS_GetBuildStage() { return m_MTZS_BuildStage; }
    override bool MTZS_HasBuiltInPole() { return m_MTZS_LegacyPole; }

    override bool NameOverride(out string output)
    {
        switch (m_MTZS_BuildStage)
        {
            case 0: output = "Zed Sled skis and planks"; break;
            case 1: output = "Welded Zed Sled frame"; break;
            case 2: output = "Zed Sled with lashed chair"; break;
            case 3: output = "Zed Sled with fitted winch"; break;
            default: output = "Zed Sled (Capture)"; break;
        }
        return true;
    }

    protected string MTZS_ComponentSlot()
    {
        switch (m_MTZS_BuildStage)
        {
            case 0: return "MTZS_BuildPipe";
            case 1: return "MTZS_BuildChair";
            case 2: return "MTZS_BuildWinch";
            case 3: return "MTZS_BuildHarpoon";
        }
        return "";
    }

    protected bool MTZS_ConstructionSlot(string slot)
    {
        return slot == "Rope" || slot == "Material_MetalSheets" || slot.IndexOf("MTZS_Build") == 0;
    }

    protected bool MTZS_WantsSlot(string slot)
    {
        if (slot == "Rope") return m_MTZS_BuildStage < 2;
        if (slot == "MTZS_BuildPipe2" || slot == "Material_MetalSheets") return m_MTZS_BuildStage == 0;
        return slot == MTZS_ComponentSlot();
    }

    protected bool MTZS_CanUseEquipmentSlot(string slot)
    {
        if (slot == "GasCanister") return m_MTZS_BuildStage >= 4;
        return m_MTZS_BuildStage >= 2;
    }

    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        string slot = InventorySlots.GetSlotName(slotId);
        if (MTZS_ConstructionSlot(slot))
        {
            if (!attachment || attachment.IsRuined() || !MTZS_WantsSlot(slot)) return false;
        }
        else if (!MTZS_CanUseEquipmentSlot(slot)) return false;
        return super.CanReceiveAttachment(attachment,slotId);
    }

    override bool CanDisplayAttachmentSlot(int slot_id)
    {
        string slot = InventorySlots.GetSlotName(slot_id);
        if (MTZS_ConstructionSlot(slot))
            return MTZS_WantsSlot(slot) || GetInventory().FindAttachment(slot_id) != null;
        return MTZS_CanUseEquipmentSlot(slot) && super.CanDisplayAttachmentSlot(slot_id);
    }

    override bool CanDisplayAttachmentCategory(string category_name)
    {
        if (category_name == "Construction")
            return m_MTZS_BuildStage < 4 || FindAttachmentBySlotName("Rope") != null || FindAttachmentBySlotName("Material_MetalSheets") != null;
        return m_MTZS_BuildStage >= 2 && super.CanDisplayAttachmentCategory(category_name);
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_LashChair);
    }

    protected void MTZS_RefreshAssembly()
    {
        // Indices follow this subtype's simpleHiddenSelections in vehicles.hpp.
        for (int i = 0; i < 4; i++)
            SetSimpleHiddenSelectionState(i,m_MTZS_BuildStage > i);
        MTZS_UpdateVisuals();
    }

    override void EEInit()
    {
        super.EEInit();
        MTZS_RefreshAssembly();
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        MTZS_RefreshAssembly();
    }

    override void OnStoreSave(ParamsWriteContext ctx)
    {
        super.OnStoreSave(ctx);
        // Legacy saves have only stages 0–4. Keep their mounted pole when the
        // chair was already fitted, and mark newer assemblies with the offset.
        int storedStage = m_MTZS_BuildStage;
        if (!m_MTZS_LegacyPole) storedStage += MTZS_STAGE_WITH_DETACHABLE_POLE;
        ctx.Write(storedStage);
    }

    override bool OnStoreLoad(ParamsReadContext ctx, int version)
    {
        if (!super.OnStoreLoad(ctx,version)) return false;
        int storedStage;
        if (!ctx.Read(storedStage)) return false;
        bool legacyStage = storedStage < MTZS_STAGE_WITH_DETACHABLE_POLE;
        m_MTZS_BuildStage = storedStage;
        if (!legacyStage) m_MTZS_BuildStage -= MTZS_STAGE_WITH_DETACHABLE_POLE;
        m_MTZS_LegacyPole = legacyStage && m_MTZS_BuildStage >= 2;
        return m_MTZS_BuildStage >= 0 && m_MTZS_BuildStage <= 4;
    }

    override void AfterStoreLoad()
    {
        super.AfterStoreLoad();
        MTZS_RefreshAssembly();
        SetSynchDirty();
    }

    protected bool MTZS_HasBuildMaterials()
    {
        string slot = MTZS_ComponentSlot();
        if (slot == "") return false;
        EntityAI component = FindAttachmentBySlotName(slot);
        if (!component || component.IsRuined() || component.IsSetForDeletion()) return false;
        if (m_MTZS_BuildStage >= 2) return true;
        if (m_MTZS_BuildStage == 0)
        {
            Pipe secondPipe = Pipe.Cast(FindAttachmentBySlotName("MTZS_BuildPipe2"));
            MetalPlate sheets = MetalPlate.Cast(FindAttachmentBySlotName("Material_MetalSheets"));
            if (!Pipe.Cast(component) || !secondPipe || secondPipe == component || secondPipe.IsRuined() || secondPipe.IsSetForDeletion()) return false;
            if (!sheets || sheets.IsRuined() || sheets.IsSetForDeletion() || sheets.GetQuantity() < 1) return false;
        }
        ItemBase rope = ItemBase.Cast(FindAttachmentBySlotName("Rope"));
        return rope && rope.IsKindOf("Rope") && !rope.IsRuined() && !rope.IsSetForDeletion() && rope.GetQuantity() >= 1;
    }

    bool MTZS_CanWorkOnBuild(PlayerBase player, ItemBase tool)
    {
        if (!player || !player.IsAlive() || player.IsUnconscious() || player.GetParent() || player.GetItemInHands() != tool) return false;
        if (IsRuined() || IsSetForDeletion() || GetHierarchyParent() || m_MTZS_Pushing || m_MTZS_Occupied || m_MTZS_Hitched || MTZS_HasCaptureLine() || Math.AbsFloat(MTZS_GetSpeed()) > 0.06) return false;
        if (vector.DistanceSq(player.GetPosition(),GetPosition()) > 6.25 || !MTZS_HasBuildMaterials()) return false;
        if (m_MTZS_BuildStage == 1 && tool) return false;
        if (m_MTZS_BuildStage != 1 && (!Blowtorch.Cast(tool) || tool.IsRuined())) return false;
        return MTZS_CaptureRayClear(player.GetPosition() + "0 0.95 0",GetPosition() + "0 0.35 0",player);
    }

    bool MTZS_CanStartBuild(PlayerBase player, ItemBase tool)
    {
        if (!MTZS_CanWorkOnBuild(player,tool)) return false;
        if (!tool) return true;
        EntityAI gas = tool.FindAttachmentBySlotName("GasCanister");
        return gas && !gas.IsRuined() && gas.GetCompEM() && tool.GetCompEM() && gas.GetCompEM().GetEnergy() >= tool.GetCompEM().GetEnergyUsage() * MTZS_WELD_SECONDS;
    }

    bool MTZS_FinishBuild(PlayerBase player, ItemBase tool, int expectedStage, EntityAI gas, float startingEnergy)
    {
        if (!GetGame().IsServer() || m_MTZS_BuildStage != expectedStage || !MTZS_CanWorkOnBuild(player,tool)) return false;
        if (tool)
        {
            if (!gas || gas.IsRuined() || gas != tool.FindAttachmentBySlotName("GasCanister") || !gas.GetCompEM() || !tool.GetCompEM()) return false;
            float cost = tool.GetCompEM().GetEnergyUsage() * MTZS_WELD_SECONDS;
            if (startingEnergy < cost) return false;
            // The live flame may have consumed part of the charge already.
            float unpaid = cost - Math.Max(0,startingEnergy - gas.GetCompEM().GetEnergy());
            if (unpaid > gas.GetCompEM().GetEnergy() + 0.001) return false;
            if (unpaid > 0) gas.GetCompEM().AddEnergy(-unpaid);
            tool.AddHealth("","Health",-2);
        }
        EntityAI fitted = FindAttachmentBySlotName(MTZS_ComponentSlot());
        if (m_MTZS_BuildStage == 0)
        {
            MetalPlate sheets = MetalPlate.Cast(FindAttachmentBySlotName("Material_MetalSheets"));
            sheets.AddQuantity(-1,true);
            GetGame().ObjectDelete(FindAttachmentBySlotName("MTZS_BuildPipe2"));
        }
        if (m_MTZS_BuildStage < 2)
        {
            ItemBase rope = ItemBase.Cast(FindAttachmentBySlotName("Rope"));
            rope.AddQuantity(-1,true);
        }
        GetGame().ObjectDelete(fitted);
        m_MTZS_BuildStage++;
        MTZS_RefreshAssembly();
        SetSynchDirty();
        vector fitSocket = "0 0.24 0";
        if (m_MTZS_BuildStage == 2) fitSocket = "0 0.45 -0.16";
        if (m_MTZS_BuildStage == 3) fitSocket = "0.24 0.74 -0.68";
        if (m_MTZS_BuildStage == 4) fitSocket = "0 0.61 0.925";
        MTZS_SendFitClick(fitSocket);
        return true;
    }
};
