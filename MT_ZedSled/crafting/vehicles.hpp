class Pipe : Inventory_Base
{
    inventorySlot[] += {"MTZS_BuildPipe", "MTZS_BuildPipe2"};
};
class MT_ZedSledPart : Inventory_Base
{
    scope = 0;
    reversed = 0;
    rotationFlags = 17;
    itemBehaviour = 1;
    class DamageSystem
    {
        class GlobalHealth
        {
            class Health
            {
                hitpoints = 100;
                healthLevels[] = {{1, {}}, {0.7, {}}, {0.5, {}}, {0.3, {}}, {0, {}}};
            };
        };
    };
};
class MT_ZedSledSkis : MT_ZedSledPart
{
    scope = 2;
    displayName = "Pair of sled skis";
    descriptionShort = "Matched runners for a Zed Sled. Combine with four wooden planks to start a sled on the ground.";
    model = "\AMTMods\MT_ZedSled\data\sled_skis.p3d";
    weight = 2600;
    itemSize[] = {2, 10};
};
class MT_ZedSledPlasticChair : MT_ZedSledPart
{
    scope = 2;
    displayName = "Plastic chair";
    descriptionShort = "The molded seat for a Zed Sled. Fit it to the welded frame and lash it down with one rope.";
    model = "\AMTMods\MT_ZedSled\data\sled_plastic_chair.p3d";
    weight = 3200;
    itemSize[] = {6, 6};
    inventorySlot[] = {"MTZS_BuildChair"};
};
class MT_ZedSledWinch : MT_ZedSledPart
{
    scope = 2;
    displayName = "Sled winch";
    descriptionShort = "A winch for the rear of a Zed Sled. Fit it to a seated sled, then use a fueled blowtorch.";
    model = "\AMTMods\MT_ZedSled\data\sled_winch_kit.p3d";
    weight = 3400;
    itemSize[] = {4, 4};
    inventorySlot[] = {"MTZS_BuildWinch"};
};
class MT_ZedSledHarpoon : MT_ZedSledPart
{
    scope = 2;
    displayName = "Sled capture harpoon";
    descriptionShort = "The capture fitting for a Zed Sled. Mount it after the winch and finish the installation with a fueled blowtorch.";
    model = "\AMTMods\MT_ZedSled\data\sled_harpoon_kit.p3d";
    weight = 2400;
    itemSize[] = {3, 6};
    inventorySlot[] = {"MTZS_BuildHarpoon"};
};
class MT_ZedSledAssembly : MT_ZedSledCapture
{
    scope = 2;
    displayName = "Zed Sled under construction";
    descriptionShort = "Fit two pipes, one metal sheet and one rope, then weld the frame with a fueled blowtorch. Lash on the chair with another rope, then weld the winch and capture harpoon in order.";
    simpleHiddenSelections[] = {"build_frame", "build_chair", "build_winch", "build_harpoon"};
    attachments[] += {"MTZS_BuildPipe", "Rope", "MTZS_BuildChair", "MTZS_BuildWinch", "MTZS_BuildHarpoon", "MTZS_BuildPipe2", "Material_MetalSheets", "MT_ZedSledBaitPole"};
    class GUIInventoryAttachmentsProps : GUIInventoryAttachmentsProps
    {
        class Kit : Kit
        {
            attachmentSlots[] += {"MT_ZedSledBaitPole"};
        };
        class Construction
        {
            name = "Construction";
            attachmentSlots[] = {"MTZS_BuildPipe", "MTZS_BuildPipe2", "Material_MetalSheets", "Rope", "MTZS_BuildChair", "MTZS_BuildWinch", "MTZS_BuildHarpoon"};
            icon = "set:dayz_inventory image:cat_common_cargo";
        };
    };
};
