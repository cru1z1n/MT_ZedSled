class MTZS_AssembleSkiPair : RecipeBase
{
    override void Init()
    {
        m_Name = "Lay out sled skis and four planks";
        m_AnimationLength = 2;
        InsertIngredient(0,"MT_ZedSledSkis");
        InsertIngredient(1,"WoodenPlank");
        for (int i = 0; i < 2; i++)
        {
            m_MinDamageIngredient[i] = -1;
            m_MaxDamageIngredient[i] = 3;
            m_MinQuantityIngredient[i] = -1;
            m_MaxQuantityIngredient[i] = -1;
            m_IngredientSetHealth[i] = -1;
        }
        m_MinQuantityIngredient[1] = 4;
        AddResult("MT_ZedSledAssembly");
        m_ResultSetQuantity[0] = -1;
        m_ResultSetHealth[0] = -1;
        m_ResultInheritsHealth[0] = -2;
        m_ResultInheritsColor[0] = -1;
        m_ResultReplacesIngredient[0] = -1;
    }

    override bool CanDo(ItemBase ingredients[], PlayerBase player)
    {
        if (!player || !player.IsAlive() || player.IsUnconscious()) return false;
        if (ingredients[0].GetInventory().IsAttachment() || ingredients[1].GetInventory().IsAttachment()) return false;
        return !ingredients[0].IsSetForDeletion() && !ingredients[1].IsSetForDeletion();
    }

    override void SpawnItems(ItemBase ingredients[], PlayerBase player, array<ItemBase> spawned_objects)
    {
        spawned_objects.Clear();
        // RecipeBase expects one result entry even when placement fails.
        spawned_objects.Insert(null);
        if (!GetGame().IsServer()) return;

        // Native recipe drops compensate for an item's bounds. The shared
        // capture model has tall collision even when most of it is hidden.
        vector start = player.GetPosition() + player.GetDirection() * 2.15;
        MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(GetGame().CreateObjectEx(m_ItemsToCreate[0],start,ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_SETUP));
        if (!sled) return;
        if (!sled.MTZS_PlaceNewAssembly(player))
        {
            GetGame().ObjectDelete(sled);
            player.MessageImportant("There is no room to lay out the sled here.");
            return;
        }
        spawned_objects[0] = sled;
    }

    override void Do(ItemBase ingredients[], PlayerBase player, array<ItemBase> results, float specialty_weight)
    {
        // Only consume the skis and planks after validating the ground pose.
        if (!GetGame().IsServer() || results.Count() == 0 || !MT_ZedSledAssembly.Cast(results[0])) return;
        ingredients[1].AddQuantity(-4,true);
        GetGame().ObjectDelete(ingredients[0]);
    }
};

modded class PluginRecipesManagerBase
{
    override void RegisterRecipies()
    {
        super.RegisterRecipies();
        RegisterRecipe(new MTZS_AssembleSkiPair);
    }
};

class MTZS_BuildActionData : ActionData
{
    int m_BuildStage = -1;
    EntityAI m_BuildGas;
    float m_BuildEnergy;
    bool m_TorchStarted;
};

class ActionMTZS_BuildCB : ActionContinuousBaseCB
{
    override void CreateActionComponent()
    {
        m_ActionData.m_ActionComponent = new CAContinuousTime(MT_ZedSledAssembly.MTZS_WELD_SECONDS);
    }
};

class ActionMTZS_Build : ActionContinuousBase
{
    void ActionMTZS_Build()
    {
        m_CallbackClass = ActionMTZS_BuildCB;
        m_FullBody = true;
        m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
    }

    override ActionData CreateActionData()
    {
        return new MTZS_BuildActionData();
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(target.GetObject());
        return sled && sled.MTZS_CanStartBuild(player,item);
    }

    override void OnStartServer(ActionData action_data)
    {
        super.OnStartServer(action_data);
        MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(action_data.m_Target.GetObject());
        MTZS_BuildActionData build = MTZS_BuildActionData.Cast(action_data);
        if (!sled || !sled.MTZS_CanStartBuild(action_data.m_Player,action_data.m_MainItem)) return;
        build.m_BuildStage = sled.MTZS_GetBuildStage();
        if (action_data.m_MainItem)
        {
            build.m_BuildGas = action_data.m_MainItem.FindAttachmentBySlotName("GasCanister");
            build.m_BuildEnergy = build.m_BuildGas.GetCompEM().GetEnergy();
        }
    }

    override bool ActionConditionContinue(ActionData action_data)
    {
        MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(action_data.m_Target.GetObject());
        if (!sled || !sled.MTZS_CanWorkOnBuild(action_data.m_Player,action_data.m_MainItem)) return false;
        if (!GetGame().IsServer()) return true;
        MTZS_BuildActionData build = MTZS_BuildActionData.Cast(action_data);
        if (sled.MTZS_GetBuildStage() != build.m_BuildStage) return false;
        if (!action_data.m_MainItem) return true;
        return build.m_BuildGas && !build.m_BuildGas.IsRuined() && build.m_BuildGas == action_data.m_MainItem.FindAttachmentBySlotName("GasCanister");
    }

    override void OnStartAnimationLoopServer(ActionData action_data)
    {
        super.OnStartAnimationLoopServer(action_data);
        if (!action_data.m_MainItem || !ActionConditionContinue(action_data)) return;
        MTZS_BuildActionData build = MTZS_BuildActionData.Cast(action_data);
        action_data.m_MainItem.GetCompEM().SwitchOn();
        build.m_TorchStarted = true;
    }

    override void OnFinishProgressServer(ActionData action_data)
    {
        super.OnFinishProgressServer(action_data);
        MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(action_data.m_Target.GetObject());
        MTZS_BuildActionData build = MTZS_BuildActionData.Cast(action_data);
        if (build && build.m_TorchStarted && action_data.m_MainItem && action_data.m_MainItem.GetCompEM())
        {
            action_data.m_MainItem.GetCompEM().SwitchOff();
            build.m_TorchStarted = false;
        }
        if (sled && build) sled.MTZS_FinishBuild(action_data.m_Player,action_data.m_MainItem,build.m_BuildStage,build.m_BuildGas,build.m_BuildEnergy);
    }

    override void OnEndServer(ActionData action_data)
    {
        super.OnEndServer(action_data);
        MTZS_BuildActionData build = MTZS_BuildActionData.Cast(action_data);
        if (build && build.m_TorchStarted && action_data.m_MainItem && action_data.m_MainItem.GetCompEM())
            action_data.m_MainItem.GetCompEM().SwitchOff();
    }
};

class ActionMTZS_WeldSled : ActionMTZS_Build
{
    void ActionMTZS_WeldSled()
    {
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_FLAME_REPAIR;
        m_Text = "Weld sled frame";
    }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINonRuined();
        m_ConditionTarget = new CCTObject(2.5);
    }

    override void OnActionInfoUpdate(PlayerBase player, ActionTarget target, ItemBase item)
    {
        MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(target.GetObject());
        if (!sled) return;
        switch (sled.MTZS_GetBuildStage())
        {
            case 2: m_Text = "Weld sled winch"; break;
            case 3: m_Text = "Weld capture harpoon"; break;
            default: m_Text = "Weld sled frame"; break;
        }
    }
};

class ActionMTZS_LashChair : ActionMTZS_Build
{
    void ActionMTZS_LashChair()
    {
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_CRAFTING;
        m_Text = "Lash chair to sled";
    }

    override typename GetInputType()
    {
        return ContinuousInteractActionInput;
    }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINotPresent();
        m_ConditionTarget = new CCTObject(2.5);
    }
};

modded class Blowtorch
{
    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionMTZS_WeldSled);
    }
};

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(ActionMTZS_WeldSled);
        actions.Insert(ActionMTZS_LashChair);
    }
};
