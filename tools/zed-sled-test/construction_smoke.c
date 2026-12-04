void main()
{
    Hive hive = CreateHive();
    if (hive) hive.InitOffline();
    GetGame().GetWorld().SetDate(2026,12,2,20,45);
    Weather weather = GetGame().GetWeather();
    weather.MissionWeather(true);
    weather.GetRain().SetLimits(0,0);
    weather.GetOvercast().Set(0.18,0,86400);
    weather.GetFog().Set(0,0,86400);
}

class ZedSledConstructionSmoke : MissionServer
{
    protected vector m_Origin = "4291.4 0 10265.5";
    protected PlayerBase m_Operator;
    protected MT_ZedSledAssembly m_Sled;
    protected MT_ZedSledAssembly m_StoredCopy;
    protected vector m_StoredFootprint;
    protected ItemBase m_Sheets;
    protected ItemBase m_FirstStick, m_SecondStick, m_PoleRope, m_TiedStick, m_Pole, m_Steak;
    protected ZombieBase m_TowTarget;
    protected vector m_TowStart, m_TargetStart;
    protected int m_TowTicks;
    protected int m_PolePickupChecks;
    protected ComponentEnergyManager m_LampCharge;
    protected float m_InitialCharge;

    protected vector Floor(vector position)
    {
        position[1] = GetGame().SurfaceY(position[0],position[2]);
        return position;
    }

    override PlayerBase CreateCharacter(PlayerIdentity identity, vector pos, ParamsReadContext ctx, string characterName)
    {
        return super.CreateCharacter(identity,Floor(m_Origin + "0 0 -1.5"),ctx,characterName);
    }

    override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
    {
        super.InvokeOnConnect(player,identity);
        if (m_Operator || !player) return;
        m_Operator = player;
        player.SetAllowDamage(false);
        player.SetPosition(Floor(m_Origin + "0 0 -1.5"));
        player.SetDirection("0 0 1");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(StartBuild,2500,false);
    }

    protected MT_ZedSledAssembly FindAssembly()
    {
        array<Object> objects = new array<Object>;
        array<CargoBase> cargo = new array<CargoBase>;
        GetGame().GetObjectsAtPosition3D(m_Operator.GetPosition(),4,objects,cargo);
        foreach (Object object: objects)
        {
            MT_ZedSledAssembly sled = MT_ZedSledAssembly.Cast(object);
            if (sled) return sled;
        }
        return null;
    }

    protected EntityAI Fit(EntityAI host, string type, string slot)
    {
        return host.GetInventory().CreateAttachmentEx(type,InventorySlots.GetSlotIdFromString(slot));
    }

    protected bool SkiContacts(MT_ZedSledAssembly sled, string checkpoint)
    {
        vector runners[4] = {"-0.257 0 0.69","0.257 0 0.69","-0.257 0 -0.60","0.257 0 -0.60"};
        float gaps[4];
        bool supported = true;
        for (int i = 0; i < 4; i++)
        {
            vector point = sled.ModelToWorld(runners[i]);
            gaps[i] = point[1] - GetGame().SurfaceY(point[0],point[2]);
            if (Math.AbsFloat(gaps[i]) > 0.035) supported = false;
        }
        Print("[ConstructionSmoke] " + checkpoint + " runner gaps in metres (front L/R, rear L/R) " + gaps[0] + ", " + gaps[1] + ", " + gaps[2] + ", " + gaps[3]);
        return supported;
    }

    protected void StartBuild()
    {
        if (!m_Operator || m_Operator.GetInstanceType() != DayZPlayerInstanceType.INSTANCETYPE_SERVER)
        {
            Fail("construction requires the connected player's server instance");
            return;
        }

        ItemBase skis = ItemBase.Cast(m_Operator.GetHumanInventory().CreateInHands("MT_ZedSledSkis"));
        ItemBase planks = ItemBase.Cast(GetGame().CreateObjectEx("WoodenPlank",Floor(m_Origin + "-0.75 0 -1.5"),ECE_SETUP | ECE_PLACE_ON_SURFACE));
        PluginRecipesManager recipes = PluginRecipesManager.Cast(GetPlugin(PluginRecipesManager));
        if (!skis || !planks || !recipes)
        {
            Fail("native recipe manager or starting materials missing");
            return;
        }

        array<int> valid = new array<int>;
        planks.SetQuantity(3);
        recipes.GetValidRecipes(skis,planks,valid,m_Operator);
        if (valid.Count() != 0)
        {
            Fail("starting recipe allowed three planks");
            return;
        }
        planks.SetQuantity(6);
        recipes.GetValidRecipes(skis,planks,valid,m_Operator);
        if (valid.Count() != 1 || recipes.GetRecipeClassName(valid[0]) != "MTZS_AssembleSkiPair")
        {
            Fail("the regular combine inventory did not offer the sled recipe");
            return;
        }
        recipes.PerformRecipeServer(valid[0],skis,planks,m_Operator);
        m_Sled = FindAssembly();
        if (!m_Sled || m_Sled.MTZS_GetBuildStage() != 0 || planks.GetQuantity() != 2)
        {
            Fail("the registered recipe did not place stage 0 and consume exactly four planks");
            return;
        }
        vector relative = m_Operator.WorldToModel(m_Sled.GetPosition());
        Print("[ConstructionSmoke] Native result relative to operator=" + relative + " world=" + m_Sled.GetPosition());
        if (!SkiContacts(m_Sled,"Recipe output") || relative[2] < 0.50)
        {
            Fail("native recipe output was not ahead of the operator with four supported runners");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(BuildFrame,1800,false);
    }

    protected void Rear()
    {
        m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("0 0 -1.25")));
    }

    protected bool Weld(Blowtorch torch, EntityAI gas, int stage)
    {
        if (!torch || !gas || !gas.GetCompEM() || !m_Sled.MTZS_CanStartBuild(m_Operator,torch)) return false;
        float charge = gas.GetCompEM().GetEnergy();
        float health = torch.GetHealth("","Health");
        if (!m_Sled.MTZS_FinishBuild(m_Operator,torch,stage,gas,charge)) return false;
        bool torchSpent = gas.GetCompEM().GetEnergy() < charge && torch.GetHealth("","Health") < health;
        return m_Sled.MTZS_GetBuildStage() == stage + 1 && torchSpent && m_Operator.GetItemInHands() == torch;
    }

    protected bool RefusesIncompleteFrame(Blowtorch torch, EntityAI gas)
    {
        float charge = gas.GetCompEM().GetEnergy();
        float toolHealth = torch.GetHealth("","Health");
        if (m_Sled.MTZS_CanStartBuild(m_Operator,torch) || m_Sled.MTZS_FinishBuild(m_Operator,torch,0,gas,charge)) return false;
        return m_Sled.MTZS_GetBuildStage() == 0 && gas.GetCompEM().GetEnergy() == charge && torch.GetHealth("","Health") == toolHealth;
    }

    protected void BuildFrame()
    {
        Rear();
        if (!SkiContacts(m_Sled,"Settled recipe output"))
        {
            Fail("the new skids moved off the surface after recipe completion");
            return;
        }
        bool chairOffered = m_Sled.CanDisplayAttachmentSlot(InventorySlots.GetSlotIdFromString("MTZS_BuildChair"));
        if (m_Operator.GetItemInHands() || m_Sled.MTZS_CanPush(m_Operator) || m_Sled.MTZS_CanFireCapture(m_Operator) || chairOffered)
        {
            Fail("the assembly retained skis or offered actions before the correct stage");
            return;
        }
        Blowtorch torch = Blowtorch.Cast(m_Operator.GetHumanInventory().CreateInHands("Blowtorch"));
        EntityAI gas = null;
        if (torch) gas = Fit(torch,"LargeGasCanister","GasCanister");
        EntityAI firstTube = Fit(m_Sled,"Pipe","MTZS_BuildPipe");
        EntityAI secondTube = Fit(m_Sled,"Pipe","MTZS_BuildPipe2");
        if (!gas || !gas.GetCompEM() || !firstTube || !secondTube || firstTube == secondTube || !Fit(m_Sled,"Rope","Rope"))
        {
            Fail("two distinct native pipes, the frame rope or charged torch could not be staged");
            return;
        }
        gas.GetCompEM().SetEnergy(gas.GetCompEM().GetEnergyMax());
        if (!RefusesIncompleteFrame(torch,gas) || !m_Sled.GetInventory().DropEntity(InventoryMode.SERVER,m_Sled,secondTube))
        {
            Fail("two pipes without a sheet could weld, or the staged second pipe could not be removed");
            return;
        }
        m_Sheets = ItemBase.Cast(Fit(m_Sled,"MetalPlate","Material_MetalSheets"));
        if (!m_Sheets)
        {
            Fail("the stock metal sheet stack did not fit");
            return;
        }
        m_Sheets.SetQuantity(3);
        if (!RefusesIncompleteFrame(torch,gas) || m_Sheets.GetQuantity() != 3 || m_Sled.FindAttachmentBySlotName("MTZS_BuildPipe") != firstTube)
        {
            Fail("one pipe with sheets could weld or a rejected weld consumed materials");
            return;
        }
        if (!m_Sled.GetInventory().TakeEntityAsAttachmentEx(InventoryMode.SERVER,secondTube,InventorySlots.GetSlotIdFromString("MTZS_BuildPipe2")))
        {
            Fail("the removed pipe could not be refitted to the second slot");
            return;
        }
        gas.GetCompEM().SetEnergy(0);
        if (!RefusesIncompleteFrame(torch,gas))
        {
            Fail("the complete frame recipe accepted an empty torch");
            return;
        }
        gas.GetCompEM().SetEnergy(gas.GetCompEM().GetEnergyMax());
        bool welded = Weld(torch,gas,0);
        Print("[ConstructionSmoke] Stage 0 weld returned " + welded + " charge=" + gas.GetCompEM().GetEnergy() + " torch health=" + torch.GetHealth("","Health"));
        ReportFrameMaterials("immediate");
        if (!welded)
        {
            Fail("valid frame weld did not advance the stage and spend tool fuel and wear");
            return;
        }
        float afterWeld = gas.GetCompEM().GetEnergy();
        float afterWear = torch.GetHealth("","Health");
        float afterSheets = m_Sheets.GetQuantity();
        if (m_Sled.MTZS_FinishBuild(m_Operator,torch,0,gas,afterWeld) || m_Sheets.GetQuantity() != afterSheets || gas.GetCompEM().GetEnergy() != afterWeld || torch.GetHealth("","Health") != afterWear)
        {
            Fail("a duplicate frame weld accepted a stale stage or consumed surplus");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CheckFrameMaterials,300,false);
    }

    protected void ReportFrameMaterials(string timing)
    {
        EntityAI first = m_Sled.FindAttachmentBySlotName("MTZS_BuildPipe");
        EntityAI second = m_Sled.FindAttachmentBySlotName("MTZS_BuildPipe2");
        ItemBase rope = ItemBase.Cast(m_Sled.FindAttachmentBySlotName("Rope"));
        ItemBase sheets = ItemBase.Cast(m_Sled.FindAttachmentBySlotName("Material_MetalSheets"));
        float ropeQty = -1;
        float sheetQty = -1;
        if (rope) ropeQty = rope.GetQuantity();
        if (sheets) sheetQty = sheets.GetQuantity();
        Print("[ConstructionSmoke] Frame " + timing + " stage=" + m_Sled.MTZS_GetBuildStage() + " pipe1=" + first + " pipe2=" + second + " ropeQty=" + ropeQty + " sheetQty=" + sheetQty);
    }

    protected void CheckFrameMaterials()
    {
        ReportFrameMaterials("after native inventory update");
        if (m_Sled.MTZS_GetBuildStage() != 1 || m_Sled.FindAttachmentBySlotName("MTZS_BuildPipe") || m_Sled.FindAttachmentBySlotName("MTZS_BuildPipe2") || m_Sled.FindAttachmentBySlotName("Rope") || !m_Sheets || m_Sled.FindAttachmentBySlotName("Material_MetalSheets") != m_Sheets || m_Sheets.GetQuantity() != 2 || m_Sled.MTZS_CanPush(m_Operator))
        {
            Fail("frame material quantities or stage availability were incorrect after native inventory deletion");
            return;
        }
        Blowtorch torch = Blowtorch.Cast(m_Operator.GetItemInHands());
        if (!torch)
        {
            Fail("the torch did not remain in hand after welding");
            return;
        }
        GetGame().ObjectDelete(torch);
        Print("[ConstructionSmoke] Stage 1 consumed both pipes, one rope and one of three metal sheets. Missing either required material and replaying the weld consumed nothing.");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(LashChair,1800,false);
    }

    protected void LashChair()
    {
        Rear();
        if (!Fit(m_Sled,"MT_ZedSledPlasticChair","MTZS_BuildChair") || m_Sled.MTZS_CanStartBuild(m_Operator,null) || !Fit(m_Sled,"Rope","Rope"))
        {
            Fail("chair parts fit out of order or the chair did not require a separate rope");
            return;
        }
        if (!m_Sled.MTZS_CanStartBuild(m_Operator,null) || !m_Sled.MTZS_FinishBuild(m_Operator,null,1,null,0) || m_Sled.MTZS_GetBuildStage() != 2)
        {
            Fail("lashing the chair did not require a separate rope and empty hands");
            return;
        }
        bool gasOffered = m_Sled.CanDisplayAttachmentSlot(InventorySlots.GetSlotIdFromString("GasCanister"));
        bool canPush = m_Sled.MTZS_CanPush(m_Operator);
        bool canFire = m_Sled.MTZS_CanFireCapture(m_Operator);
        if (!canPush || canFire || gasOffered)
        {
            Print("[ConstructionSmoke] Stage 2 push=" + canPush + " fire=" + canFire + " gas slot=" + gasOffered);
            Print("[ConstructionSmoke] Stage 2 player at " + m_Sled.WorldToModel(m_Operator.GetPosition()));
            Fail("stage 2 did not enable only ordinary sled use");
            return;
        }
        Print("[ConstructionSmoke] Stage 2 lashed the seat and enabled ordinary pushing.");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(TiePoleStick,300,false);
    }

    protected ItemBase LoosePart(string type, vector offset)
    {
        return ItemBase.Cast(GetGame().CreateObjectEx(type,Floor(m_Operator.GetPosition() + offset),ECE_SETUP | ECE_PLACE_ON_SURFACE));
    }

    protected bool RunRecipe(string recipeName, ItemBase first, ItemBase second)
    {
        PluginRecipesManager recipes = PluginRecipesManager.Cast(GetPlugin(PluginRecipesManager));
        if (!recipes || !first || !second) return false;
        array<int> ids = new array<int>;
        recipes.GetValidRecipes(first,second,ids,m_Operator);
        foreach (int id: ids)
        {
            if (recipes.GetRecipeClassName(id) != recipeName) continue;
            Print("[ConstructionSmoke] Performing " + recipeName + " with " + first.GetType() + " at " + first.GetPosition() + " and " + second.GetType() + " at " + second.GetPosition());
            recipes.PerformRecipeServer(id,first,second,m_Operator);
            return true;
        }
        Print("[ConstructionSmoke] Missing " + recipeName + " among " + ids.Count() + " available recipes for " + first.GetType() + " and " + second.GetType());
        return false;
    }

    protected ItemBase FindOnlyProduct(string type)
    {
        set<ItemBase> matches = new set<ItemBase>;
        array<EntityAI> inventory = new array<EntityAI>;
        m_Operator.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER,inventory);
        foreach (EntityAI carried: inventory)
        {
            if (carried.IsKindOf(type)) matches.Insert(ItemBase.Cast(carried));
        }
        array<Object> nearby = new array<Object>;
        GetGame().GetObjectsAtPosition3D(m_Operator.GetPosition(),12,nearby,null);
        foreach (Object object: nearby)
        {
            if (object.IsKindOf(type)) matches.Insert(ItemBase.Cast(object));
        }
        Print("[ConstructionSmoke] Found " + matches.Count() + " matching " + type + " around " + m_Operator.GetPosition());
        if (matches.Count() != 1) return null;
        ItemBase product = matches.Get(0);
        Print("[ConstructionSmoke] " + product.GetType() + " at " + product.GetPosition() + " health=" + product.GetHealth("","Health"));
        return product;
    }

    protected float RemainingUnits(ItemBase item)
    {
        if (!item || item.IsSetForDeletion()) return 0;
        return item.GetQuantity();
    }

    protected void TiePoleStick()
    {
        m_FirstStick = ItemBase.Cast(m_Operator.GetHumanInventory().CreateInHands("LongWoodenStick"));
        m_SecondStick = LoosePart("LongWoodenStick","-0.9 0 0");
        m_PoleRope = LoosePart("Rope","-0.7 0 0.1");
        if (!m_FirstStick || !m_SecondStick || !m_PoleRope)
        {
            Fail("could not stage two separate long sticks and native rope");
            return;
        }
        m_FirstStick.SetQuantity(1);
        m_SecondStick.SetQuantity(1);
        m_PoleRope.SetQuantity(1);
        Print("[ConstructionSmoke] Starting pole inputs first=" + m_FirstStick.GetQuantity() + " second=" + m_SecondStick.GetQuantity() + " rope=" + m_PoleRope.GetQuantity());
        if (!RunRecipe("MTZS_TieBaitPoleStick",m_FirstStick,m_PoleRope))
        {
            Fail("stock rope and a long wooden stick did not offer the bait-pole lashing recipe");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(FinishPole,300,false);
    }

    protected void FinishPole()
    {
        m_TiedStick = FindOnlyProduct("MT_ZedSledTiedStick");
        Print("[ConstructionSmoke] First combine remaining units first=" + RemainingUnits(m_FirstStick) + " second=" + RemainingUnits(m_SecondStick) + " rope=" + RemainingUnits(m_PoleRope));
        if (RemainingUnits(m_FirstStick) != 0 || RemainingUnits(m_PoleRope) != 0 || RemainingUnits(m_SecondStick) != 1)
        {
            Fail("the first combine left incorrect ingredient quantities");
            return;
        }
        if (!m_TiedStick)
        {
            Fail("the first combine did not produce exactly one nearby tied stick");
            return;
        }
        m_Operator.ServerTakeEntityToHands(m_SecondStick);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CombineHeldStick,100,false);
    }

    protected void CombineHeldStick()
    {
        if (m_Operator.GetItemInHands() != m_SecondStick)
        {
            m_PolePickupChecks++;
            if (m_PolePickupChecks < 40)
                GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CombineHeldStick,100,false);
            else Fail("the second stock long stick did not reach the operator's hands");
            return;
        }
        if (!RunRecipe("MTZS_FinishBaitPole",m_SecondStick,m_TiedStick))
        {
            Fail("the second stick and actual tied stick did not offer the finishing recipe");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(FitCraftedPole,300,false);
    }

    protected void FitCraftedPole()
    {
        m_Pole = FindOnlyProduct("MT_ZedSledBaitPole");
        m_Steak = LoosePart("HumanSteakMeat","-0.6 0 0.25");
        int poleSlot = InventorySlots.GetSlotIdFromString("MT_ZedSledBaitPole");
        int baitSlot = InventorySlots.GetSlotIdFromString("MT_ZedSledBait");
        Print("[ConstructionSmoke] Second combine remaining stick units=" + RemainingUnits(m_SecondStick) + " tied stick=" + m_TiedStick + " result=" + m_Pole);
        if ((m_TiedStick && !m_TiedStick.IsSetForDeletion()) || RemainingUnits(m_SecondStick) != 0 || !m_Pole)
        {
            Fail("the second combine did not consume the intermediate and remaining stick to make one pole");
            return;
        }
        if (!m_Steak || m_Sled.MTZS_HasBaitPole() || m_Sled.MTZS_HasTowBait() || !m_Sled.CanDisplayAttachmentSlot(poleSlot) || m_Sled.CanReceiveAttachment(m_Steak,baitSlot))
        {
            Fail("the bare stage 2 chair had an incorrect pole or bait attachment gate");
            return;
        }
        if (!m_Sled.GetInventory().TakeEntityAsAttachmentEx(InventoryMode.SERVER,m_Pole,poleSlot) || !m_Sled.MTZS_HasBaitPole() || m_Sled.MTZS_HasTowBait())
        {
            Fail("the crafted pole did not fit the stage 2 chair or an empty pole enabled bait");
            return;
        }
        if (!m_Sled.GetInventory().TakeEntityAsAttachmentEx(InventoryMode.SERVER,m_Steak,baitSlot) || !m_Sled.MTZS_HasTowBait())
        {
            Fail("the newly fitted pole did not accept real human steak");
            return;
        }
        Print("[ConstructionSmoke] Two native inventory recipes consumed two stock long sticks and one rope. The single finished pole and steak fit at stage 2.");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(FitWinch,500,false);
    }

    protected void FitWinch()
    {
        Rear();
        Blowtorch torch = Blowtorch.Cast(m_Operator.GetHumanInventory().CreateInHands("Blowtorch"));
        EntityAI gas = null;
        if (torch) gas = Fit(torch,"LargeGasCanister","GasCanister");
        if (!gas || !gas.GetCompEM() || !Fit(m_Sled,"MT_ZedSledWinch","MTZS_BuildWinch"))
        {
            Fail("the winch did not fit");
            return;
        }
        gas.GetCompEM().SetEnergy(gas.GetCompEM().GetEnergyMax());
        if (!Weld(torch,gas,2) || m_Sled.MTZS_CanFireCapture(m_Operator) || m_Sled.MTZS_FinishBuild(m_Operator,torch,2,gas,gas.GetCompEM().GetEnergy()))
        {
            Fail("stage 3 allowed capture or accepted a duplicate weld");
            return;
        }
        if (!RoundTripStage())
        {
            Fail("the saved stage did not restore on a new assembly instance");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CheckRecoveredCopy,1000,false);
    }

    protected bool RoundTripStage()
    {
        m_StoredFootprint = Floor(m_Origin + "0 0 8");
        m_StoredCopy = MT_ZedSledAssembly.Cast(GetGame().CreateObjectEx("MT_ZedSledAssembly",m_StoredFootprint + "0 0.8 0",ECE_SETUP | ECE_KEEPHEIGHT));
        if (!m_StoredCopy) return false;
        vector before = m_StoredCopy.GetPosition();
        if (before[1] - m_StoredFootprint[1] < 0.65) return false;
        ScriptReadWriteContext context = new ScriptReadWriteContext;
        m_Sled.OnStoreSave(context.GetWriteContext());
        bool loaded = m_StoredCopy.OnStoreLoad(context.GetReadContext(),int.MAX - 1);
        if (loaded) m_StoredCopy.AfterStoreLoad();
        return loaded && m_StoredCopy.MTZS_GetBuildStage() == 3;
    }

    protected void CheckRecoveredCopy()
    {
        vector after = m_StoredCopy.GetPosition();
        vector horizontal = after - m_StoredFootprint;
        horizontal[1] = 0;
        bool supported = SkiContacts(m_StoredCopy,"Restored elevated stage 3");
        bool recovered = horizontal.LengthSq() < 0.0004 && supported && m_StoredCopy.MTZS_GetBuildStage() == 3;
        GetGame().ObjectDelete(m_StoredCopy);
        if (!recovered)
        {
            Fail("the elevated stage 3 save did not recover four-point contact at its original footprint");
            return;
        }
        Print("[ConstructionSmoke] Stage 3 survived a store round trip and recovered from 0.8m above the ground.");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(FitHarpoon,800,false);
    }

    protected void FitHarpoon()
    {
        Rear();
        Blowtorch torch = Blowtorch.Cast(m_Operator.GetItemInHands());
        if (!torch || !Fit(m_Sled,"MT_ZedSledHarpoon","MTZS_BuildHarpoon") || !Weld(torch,torch.FindAttachmentBySlotName("GasCanister"),3))
        {
            Fail("stage 4 could not weld the capture module with the same tool and fuel");
            return;
        }
        GetGame().ObjectDelete(torch);
        Print("[ConstructionSmoke] Stage 4 finished the capture build.");
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(TestMounts,1800,false);
    }

    protected void TestMounts()
    {
        Rear();
        int sheetSlot = InventorySlots.GetSlotIdFromString("Material_MetalSheets");
        if (!SkiContacts(m_Sled,"Completed assembly") || !m_Sheets || m_Sheets.GetQuantity() != 2 || m_Sled.FindAttachmentBySlotName("Material_MetalSheets") != m_Sheets || !m_Sled.CanDisplayAttachmentCategory("Construction") || !m_Sled.CanDisplayAttachmentSlot(sheetSlot) || !m_Sled.CanReleaseAttachment(m_Sheets))
        {
            Fail("completed sled lost four-point support or hid, consumed or locked the surplus sheets");
            return;
        }
        EntityAI propellant = Fit(m_Sled,"MediumGasCanister","GasCanister");
        EntityAI spare = Fit(m_Sled,"LargeGasCanister","MT_ZedSledSpareGas");
        Flashlight lamp = Flashlight.Cast(Fit(m_Sled,"Flashlight","MT_ZedSledFrontLight"));
        bool beamPoints = m_Sled.MemoryPointExists("sled_headlight_start") && m_Sled.MemoryPointExists("sled_headlight_end");
        bool storageFits = Fit(m_Sled,"DryBag_Blue","MT_ZedSledDrybag") && Fit(m_Sled,"SmallProtectorCase","MT_ZedSledToolCase");
        if (!m_Sled.MTZS_CanFireCapture(m_Operator) || !propellant || !spare || propellant == spare || !lamp || !storageFits || !beamPoints || m_Sled.MTZS_SwitchFrontFlashlight(m_Operator))
        {
            Fail("mounts were missing, capture stayed locked, or the flashlight worked without a battery");
            return;
        }
        EntityAI battery = Fit(lamp,"Battery9V","BatteryD");
        if (!battery || !battery.GetCompEM())
        {
            Fail("the mounted flashlight did not accept a vanilla 9V battery");
            return;
        }
        m_LampCharge = battery.GetCompEM();
        m_LampCharge.SetEnergy(m_LampCharge.GetEnergyMax());
        m_InitialCharge = m_LampCharge.GetEnergy();
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(SwitchOn,200,false);
    }

    protected void SwitchOn()
    {
        if (!m_Sled.MTZS_SwitchFrontFlashlight(m_Operator))
        {
            Fail("the charged mounted flashlight did not turn on");
            return;
        }
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(CheckDrain,17000,false);
    }

    protected void CheckDrain()
    {
        if (m_LampCharge.GetEnergy() >= m_InitialCharge || !m_Sled.MTZS_FrontFlashlightOn() || !m_Sled.MTZS_SwitchFrontFlashlight(m_Operator) || m_Sled.MTZS_FrontFlashlightOn())
        {
            Fail("the mounted flashlight did not drain its battery or turn off again");
            return;
        }
        MT_ZedSledCapture prebuilt = MT_ZedSledCapture.Cast(GetGame().CreateObjectEx("MT_ZedSledCapture",Floor(m_Origin + "-6 0 -3"),ECE_SETUP | ECE_PLACE_ON_SURFACE));
        if (!prebuilt || !prebuilt.MTZS_HasBaitPole() || prebuilt.CanDisplayAttachmentSlot(InventorySlots.GetSlotIdFromString("MT_ZedSledBaitPole")))
        {
            Fail("a directly spawned capture sled lost its original built-in pole");
            return;
        }
        GetGame().ObjectDelete(prebuilt);
        if (m_Sled.FindAttachmentBySlotName("MT_ZedSledBaitPole") != m_Pole || !m_Sled.MTZS_HasTowBait() || !m_Sled.GetInventory().DropEntity(InventoryMode.SERVER,m_Sled,m_Steak) || !m_Sled.GetInventory().DropEntity(InventoryMode.SERVER,m_Sled,m_Pole))
        {
            Fail("the completed assembly did not retain and release the same pole and bait");
            return;
        }
        m_Pole.SetPosition(Floor(m_Sled.ModelToWorld("-1.3 0 -0.7")));
        m_Steak.SetPosition(Floor(m_Sled.ModelToWorld("-1.3 0 -0.4")));
        m_TowTarget = ZombieBase.Cast(GetGame().CreateObjectEx("ZmbM_HermitSkinny_Red",Floor(m_Sled.ModelToWorld("0 0 2.20")),ECE_PLACE_ON_SURFACE | ECE_INITAI));
        if (!m_TowTarget || !m_TowTarget.GetAIAgent())
        {
            Fail("could not stage a live contact hitch target");
            return;
        }
        m_TowTarget.SetDirection(m_Sled.GetDirection());
        m_TowTarget.GetAIAgent().SetKeepInIdle(true);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(BoardBareSled,350,false);
    }

    protected void BoardBareSled()
    {
        Rear();
        if (m_Sled.MTZS_HasBaitPole() || m_Sled.MTZS_HasTowBait() || !m_Sled.MTZS_Push(m_Operator) || m_Sled.MTZS_GetInfected() != m_TowTarget)
        {
            Fail("a bare completed sled could not catch the live infected at the tow point");
            return;
        }
        m_Operator.SetPosition(Floor(m_Sled.ModelToWorld("-0.90 0 0.15")));
        if (!m_Sled.MTZS_Board(m_Operator))
        {
            Fail("could not board the bare sled to exercise the actual tow command");
            return;
        }
        m_TowStart = m_Sled.GetPosition();
        m_TargetStart = m_TowTarget.GetPosition();
        m_TowTicks = 0;
        DriveTow();
    }

    protected void DriveTow()
    {
        if (m_Sled.MTZS_GetRider() != m_Operator || m_Sled.MTZS_GetInfected() != m_TowTarget)
        {
            Fail("the tow control lost the current rider or infected");
            return;
        }
        m_Sled.MTZS_Steer(m_Operator,0,false,true);
        float travel = vector.Distance(m_TowStart,m_Sled.GetPosition());
        float targetTravel = vector.Distance(m_TargetStart,m_TowTarget.GetPosition());
        if (m_TowTicks == 6)
        {
            Print("[ConstructionSmoke] No pole, active seated sprint input: sled travel=" + travel + " infected travel=" + targetTravel);
            if (travel > 0.12 || targetTravel > 0.20 || m_Sled.MTZS_HasTowBait())
            {
                Fail("drive input moved the bare sled or started the stationary infected");
                return;
            }
            int poleSlot = InventorySlots.GetSlotIdFromString("MT_ZedSledBaitPole");
            int meatSlot = InventorySlots.GetSlotIdFromString("MT_ZedSledBait");
            if (!m_Sled.GetInventory().TakeEntityAsAttachmentEx(InventoryMode.SERVER,m_Pole,poleSlot) || !m_Sled.MTZS_HasBaitPole() || m_Sled.MTZS_HasTowBait() || !m_Sled.GetInventory().TakeEntityAsAttachmentEx(InventoryMode.SERVER,m_Steak,meatSlot) || !m_Sled.MTZS_HasTowBait())
            {
                Fail("stage 4 did not accept the original pole and steak after detaching them");
                return;
            }
        }
        if (m_TowTicks > 6 && travel > 0.8 && targetTravel > 0.8)
        {
            Print("[ConstructionSmoke] Same rider and infected after refitting pole and steak: sled travel=" + travel + " infected travel=" + targetTravel);
            m_Sled.MTZS_Dismount(m_Operator);
            GetGame().ObjectDelete(m_TowTarget);
            Print("[ConstructionSmoke] Smoke result=true native recipes, four stages, stage persistence, independent gear slots, 9V drain and bait-gated infected towing.");
            return;
        }
        if (m_TowTicks >= 30)
        {
            Fail("refitting the crafted pole and steak did not resume the occupied infected tow");
            return;
        }
        m_TowTicks++;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DriveTow,200,false);
    }

    protected void Fail(string reason)
    {
        Print("[ConstructionSmoke] Smoke result=false " + reason);
    }
}

Mission CreateCustomMission(string path)
{
    return new ZedSledConstructionSmoke();
}
