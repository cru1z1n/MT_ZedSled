class MT_ZedSledTiedStick : MT_ZedSledPart {}
class MT_ZedSledBaitPole : MT_ZedSledPart {}

class MTZS_BaitPoleRecipe : RecipeBase
{
    protected void MTZS_Configure(string title, string secondIngredient, string resultType)
    {
        m_Name = title;
        m_AnimationLength = 2;
        InsertIngredient(0,"LongWoodenStick");
        InsertIngredient(1,secondIngredient);
        for (int i = 0; i < 2; i++)
        {
            m_MinDamageIngredient[i] = -1;
            m_MaxDamageIngredient[i] = 3;
            m_MinQuantityIngredient[i] = -1;
            m_MaxQuantityIngredient[i] = -1;
            m_IngredientSetHealth[i] = -1;
        }
        m_MinQuantityIngredient[0] = 1;
        if (secondIngredient == "Rope") m_MinQuantityIngredient[1] = 1;
        AddResult(resultType);
        m_ResultToInventory[0] = -2;
        m_ResultSetQuantity[0] = -1;
        m_ResultSetHealth[0] = -1;
        m_ResultInheritsHealth[0] = -2;
        m_ResultInheritsColor[0] = -1;
        m_ResultReplacesIngredient[0] = -1;
    }

    override bool CanDo(ItemBase ingredients[], PlayerBase player)
    {
        if (!player || !player.IsAlive() || player.IsUnconscious()) return false;
        if (ingredients[0].GetType() != "LongWoodenStick" || !ingredients[0].IsEmpty()) return false;
        for (int i = 0; i < 2; i++)
        {
            if (ingredients[i].IsSetForDeletion() || ingredients[i].GetInventory().IsAttachment()) return false;
        }
        return true;
    }

    override void Do(ItemBase ingredients[], PlayerBase player, array<ItemBase> results, float specialty_weight)
    {
        // Stock RecipeBase may hand Do a null result when ground placement fails.
        // Both inputs are still intact until a physical result exists.
        if (!GetGame().IsServer() || results.Count() == 0 || !results[0]) return;
        ingredients[0].AddQuantity(-1,true);
        if (Rope.Cast(ingredients[1])) ingredients[1].AddQuantity(-1,true);
        else GetGame().ObjectDelete(ingredients[1]);
    }
};

class MTZS_TieBaitPoleStick : MTZS_BaitPoleRecipe
{
    override void Init()
    {
        MTZS_Configure("Tie rope to long stick for a sled bait pole","Rope","MT_ZedSledTiedStick");
    }
};

class MTZS_FinishBaitPole : MTZS_BaitPoleRecipe
{
    override void Init()
    {
        MTZS_Configure("Bind second long stick to finish sled bait pole","MT_ZedSledTiedStick","MT_ZedSledBaitPole");
    }
};

modded class PluginRecipesManagerBase
{
    override void RegisterRecipies()
    {
        super.RegisterRecipies();
        RegisterRecipe(new MTZS_TieBaitPoleStick);
        RegisterRecipe(new MTZS_FinishBaitPole);
    }
};
